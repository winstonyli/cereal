/* server.c - protocol loop, documents, units and the builder.
 *
 * A *unit* is a translation unit the server keeps built: a source file,
 * or a header opened on its own until some unit is seen to include it
 * (then the header's features come from the includer, with the includer's
 * flags, as the header is really compiled).  Each unit owns its latest
 * complete snapshot.  Edits bump the unit's wanted generation and cancel
 * its running build; the builder thread builds the newest wanted state
 * from a frozen copy of the editor buffers (an Overlay). */
#include "lsp.h"

#include "../analysis/analysis.h"
#include "../analysis/pc.h"
#include "../c/frontend.h"
#include "../mgraph.h"
#include "../cell.h"
#include "../par.h"
#include "project.h"
#include "projq.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct Overlay {
    uint32_t refs;            /* atomic */
    size_t n;
    char **paths;
    char **texts;
    size_t *lens;
    long long *versions;      /* -1: the client sent none */
} Overlay;

/* The views the server can ask the client to refresh (CP_VIEW) */
enum { VIEW_TOKENS = 1, VIEW_HINTS = 2 };

typedef struct Unit {
    char *main;
    bool standalone_header;   /* no compile command: may be adopted */
    Snapshot *snap;           /* latest complete, owned reference */
    Interner *in;             /* shared by its builds: ids stay stable */
    CellCache cells;          /* phase-B results of its last build */
    uint32_t in_fresh;        /* identifiers after the interner's first build */
    long long want, built;
    uint32_t cancel;          /* atomic */
    bool queued, building;
    bool recheck;             /* a file it read changed on disk while it built
                               * (lsp_file_changed): build once more after */
    /* VIEW_* bits: a semantic token or inlay hint answer lacked the unit's own
     * index: tell the client to ask again when a check publishes one (S.m) */
    unsigned views_stale;
} Unit;

typedef struct Doc {
    char *path, *uri;
    char *text;
    size_t len;
    long long version;        /* -1: the last didOpen/didChange had none */
    Unit *unit;
} Doc;

/* A request the builder thread answers because it needs work only the builder
 * can do (a code action that needs the fix-all, a C rename's checks;
 * handle_request).  It owns what the protocol thread had: the message (the id
 * and params point into body) and the request's state. */
typedef struct DeferredReq {
    int kind;                 /* the ReqKind: R_CODE_ACTION or R_RENAME */
    const JsonValue *id;
    Arena msg;
    char *body;
    Arena a;                  /* r's scratch */
    Req r;
    CIndex *cx;               /* the reference r.cidx holds */
    uint32_t cancel;          /* atomic: $/cancelRequest arrived (r.cancel points here) */
} DeferredReq;

typedef struct Server {
    Mutex m;
    Mutex cfg_m;              /* the configuration slot and its reference counts; a leaf
                               * lock: taken under S.m too */
    Cond work, done;
    VEC(DeferredReq *) deferred; /* requests for the builder to answer */
    VEC(DeferredReq *) active;   /* the renames running on their threads (S.m) */
    bool code_actions;        /* client: codeAction literals (advertised) */
    bool doc_changes;         /* client: workspaceEdit.documentChanges */
    bool hold_builds;         /* test only: cereal/holdChecks "builds" */
    bool hold_gate;           /* test only: cereal/holdChecks "gate" */
    VEC(Doc *) docs;
    VEC(Unit *) units;
    VEC(Unit *) queue;
    bool stop, initialized, shutdown;
    uint32_t stopping;        /* atomic: stop, for the pool threads */
    unsigned workers;         /* project renames' threads (S.m) */
    PosEncoding enc;
    bool inactive_regions;    /* client takes clangd's inactiveRegions */
    bool refresh;             /* client: workspace.semanticTokens.refreshSupport */
    bool hints;               /* inlay hints are offered (advertised) */
    bool hint_refresh;        /* client: workspace.inlayHint.refreshSupport */
    unsigned refresh_n;       /* ids of the refresh requests sent */
    bool hold;                /* test only: cereal/holdChecks (B3_DESIGN.md 12.11) */
    LspConfig *cfg;           /* a reload swaps it (7.4); referenced (S.m) */
    ThreadPool pool;
    long long gen;
    pthread_t builder;
} Server;

static Server S;

/* The current configuration, referenced; release it with lsp_config_unref. */
static LspConfig *cfg_acquire(void)
{
    LspConfig *c;
    mutex_lock(&S.cfg_m);
    c = S.cfg;
    c->refs++;
    mutex_unlock(&S.cfg_m);
    return c;
}

void lsp_config_ref(LspConfig *c)
{
    mutex_lock(&S.cfg_m);
    c->refs++;
    mutex_unlock(&S.cfg_m);
}

void lsp_config_unref(LspConfig *c)
{
    bool last;
    mutex_lock(&S.cfg_m);
    last = --c->refs == 0;
    mutex_unlock(&S.cfg_m);
    if (last) {
        config_free(c);
        free(c);
    }
}

void lsp_config_swap(LspConfig *n)
{
    LspConfig *old;
    n->refs = 1;
    mutex_lock(&S.cfg_m);
    old = S.cfg;
    S.cfg = n;
    mutex_unlock(&S.cfg_m);
    lsp_config_unref(old);
}

/* Options for a file under the current configuration. */
static Options *options_for(const char *path)
{
    LspConfig *c = cfg_acquire();
    Options *o = config_options_for(c, path);
    lsp_config_unref(c);
    return o;
}

/* The builder has nothing queued or running (the index scheduler's gate). */
bool lsp_builder_idle(void)
{
    size_t i;
    bool idle;
    mutex_lock(&S.m);
    idle = !S.queue.len && !S.deferred.len;
    for (i = 0; i < S.units.len && idle; i++)
        idle = !S.units.data[i]->building;
    mutex_unlock(&S.m);
    return idle;
}

static Doc *doc_find(const char *path);
static void deferred_run(DeferredReq *d);
static void *rename_worker(void *arg);
static void deferred_free(DeferredReq *d);

static bool stats_on(void)
{
    static int on = -1;
    if (on < 0)
        on = getenv("CEREAL_LSP_STATS") != NULL;
    return on;
}

/* ---- overlays --------------------------------------------------------- */

static Overlay *overlay_capture(void) /* S.m held */
{
    Overlay *o = xcalloc(1, sizeof *o);
    size_t i;
    o->refs = 1;
    o->n = S.docs.len;
    o->paths = xcalloc(o->n + 1, sizeof(char *));
    o->texts = xcalloc(o->n + 1, sizeof(char *));
    o->lens = xcalloc(o->n + 1, sizeof(size_t));
    o->versions = xcalloc(o->n + 1, sizeof(long long));
    for (i = 0; i < o->n; i++) {
        Doc *d = S.docs.data[i];
        o->paths[i] = xstrdup(d->path);
        o->texts[i] = xmalloc(d->len + 1);
        memcpy(o->texts[i], d->text, d->len);
        o->texts[i][d->len] = 0;
        o->lens[i] = d->len;
        o->versions[i] = d->version;
    }
    return o;
}

bool lsp_overlay_version(const Overlay *o, const char *path,
                         long long *version)
{
    size_t i;
    for (i = 0; o && i < o->n; i++)
        if (!strcmp(o->paths[i], path)) {
            *version = o->versions[i];
            return o->versions[i] >= 0;
        }
    return false;
}

static void overlay_release(Overlay *o)
{
    size_t i;
    if (!o || atomic_add_u32(&o->refs, (uint32_t)-1) != 1)
        return;
    for (i = 0; i < o->n; i++) {
        free(o->paths[i]);
        free(o->texts[i]);
    }
    free(o->paths);
    free(o->texts);
    free(o->lens);
    free(o->versions);
    free(o);
}

static bool overlay_lookup(void *ctx, const char *path, const char **buf,
                           size_t *len)
{
    Overlay *o = ctx;
    size_t i;
    for (i = 0; i < o->n; i++)
        if (!strcmp(o->paths[i], path)) {
            *buf = o->texts[i];
            *len = o->lens[i];
            return true;
        }
    return false;
}

/* ---- snapshots ---------------------------------------------------------- */

static void snapshot_release(Snapshot *s)
{
    size_t i;
    if (!s || atomic_add_u32(&s->refs, (uint32_t)-1) != 1)
        return;
    mgraph_free(&s->graph);
    pc_unit_destroy(s->pc);
    cindex_free(s->cidx);
    index_free(&s->ix);
    tu_free(&s->tu);
    config_options_free(s->opt);
    overlay_release(s->overlay);
    cdiags_free(s);
    for (i = 0; i < s->fixall.len; i++) {
        free(s->fixall.data[i]->path);
        fix_edits_free(&s->fixall.data[i]->edits);
        free(s->fixall.data[i]);
    }
    vec_free(&s->fixall);
    free(s->notice);
    free((char *)s->main);
    free(s);
}

static Snapshot *snapshot_ref(Snapshot *s)
{
    if (s)
        atomic_add_u32(&s->refs, 1);
    return s;
}

static void start_tu(Snapshot *s, Analysis *an, Interner *in, uint32_t *cancel)
{
    tu_init_shared(&s->tu, s->opt, in);
    s->tu.sm.overlay = overlay_lookup;
    s->tu.sm.overlay_ctx = s->overlay;
    s->tu.pp.cancel = cancel;
    memset(an, 0, sizeof *an);
    analysis_attach(an, &s->tu.pp);
    analysis_keep_pc(an);   /* hover and configExplain read the conditions */
    index_init(&s->ix, &s->tu.pp);
    s->ix.want_cells = true; /* large files: queries walk the cells */
}

/* Build a unit: preprocess, analyze and index, in parallel when the file
 * is large.  NULL if cancelled. */
static Snapshot *build(const char *main, Overlay *ov, Options *opt,
                       Interner *in, CellCache *cells, uint32_t *cancel)
{
    Snapshot *s = xcalloc(1, sizeof *s);
    Analysis an;
    ParOptions po;
    ParClient cs[2];
    ParResult r;
    s->refs = 1;
    s->main = xstrdup(main);
    s->opt = opt;
    s->overlay = ov;
    start_tu(s, &an, in, cancel);
    memset(&po, 0, sizeof po);
    po.pool = &S.pool;
    po.cells = cells;
    po.cell_config = opt->fingerprint;
    /* -fparallel=on (e.g. in .cereal) forces the parallel path, cells
     * included, for files of any size */
    po.force = opt->parallel == 'y';
    po.threads = opt->par_threads;
    po.chunk = opt->par_chunk;
    po.window = opt->par_window;
    {
        const char *buf;
        size_t len;
        if (overlay_lookup(ov, main, &buf, &len))
            po.size_hint = len ? len : 1;
    }
    cs[0] = analysis_par_client(&an);
    cs[1] = index_par_client(&s->ix);
    {
        double t0 = now_sec(), t1;
        r = par_run(&s->tu, main, NULL, false, &po, cs, 2);
        t1 = now_sec();
        if (r == PAR_DONE)
            analysis_finish(&an);
        if (stats_on())
            fprintf(stderr, "lsp: par_run %.3fs, analyses %.3fs\n", t1 - t0,
                    now_sec() - t1);
    }
    if (r == PAR_DONE) {
        /* finished above */
    } else if (r == PAR_FALLBACK) {
        analysis_discard(&an);
        index_free(&s->ix);
        tu_free(&s->tu);
        start_tu(s, &an, in, cancel);
        if (tu_begin(&s->tu, main)) {
            index_run(&s->ix);
            analysis_finish(&an);
        } else {
            analysis_discard(&an);
        }
    } else {
        analysis_discard(&an); /* could not be opened */
    }
    /* complete: the listeners' state (analysis) was on this stack */
    s->tu.pp.listeners.len = 0;
    s->pc = analysis_take_pc(&an);
    if (atomic_load_u32(cancel)) {
        s->overlay = NULL; /* the caller still owns it on failure */
        s->opt = NULL;
        pc_unit_destroy(s->pc);
        index_free(&s->ix);
        tu_free(&s->tu);
        free((char *)s->main);
        free(s);
        return NULL;
    }
    {
        double t = now_sec();
        mgraph_build(&s->graph, &s->tu.pp);
        if (stats_on())
            fprintf(stderr, "lsp: macro graph %.3fs\n", now_sec() - t);
    }
    return s;
}

/* ---- compiler diagnostics: the second phase -------------------------------- */

/* Parse and check run after the macro snapshot has published, over a fresh
 * TU of their own that is dropped when the phase ends (nothing but its
 * diagnostics is kept until the symbol index exists).  Units whose
 * sources total more than this are skipped, which bounds the memory: the
 * phase holds the file texts, the parser's tokens of one declaration and
 * the checker's file scope (docs/LSP.md has the measurements).
 * CEREAL_LSP_CHECK_MAX overrides it, in bytes. */
#define CHECK_MAX_BYTES (4u << 20)

typedef struct Check {
    TU tu;
    Options *opt;
    CIndex *cidx;            /* until published to the snapshot */
} Check;

size_t lsp_check_limit(void)
{
    const char *e = getenv("CEREAL_LSP_CHECK_MAX");
    return e ? (size_t)strtoull(e, NULL, 10) : (size_t)CHECK_MAX_BYTES;
}

static void put_size(StrBuf *sb, size_t n)
{
    if (n >= (1u << 20))
        sb_printf(sb, "%.1f MiB", (double)n / (1u << 20));
    else if (n >= (1u << 10))
        sb_printf(sb, "%.1f KiB", (double)n / (1u << 10));
    else
        sb_printf(sb, "%zu bytes", n);
}

/* A unit over the size limit gets s->notice, which its publication shows
 * as an Information line at the top of the main file. */
static bool check_eligible(const Unit *u, Snapshot *s)
{
    uint32_t i, n = srcmgr_nfiles(&s->tu.sm);
    size_t total = 0, limit = lsp_check_limit();
    if (u->standalone_header) /* a header alone is not a translation unit */
        return false;
    for (i = 0; i < n; i++) {
        SrcFile *f = srcmgr_file(&s->tu.sm, i);
        if (f->kind != SF_VIRTUAL)
            total += f->size;
    }
    if (total > limit) {
        StrBuf sb = {0};
        if (stats_on())
            fprintf(stderr, "lsp: no check: %zu source bytes\n", total);
        sb_puts(&sb, "not checked for compiler errors: its sources total ");
        put_size(&sb, total);
        sb_puts(&sb, ", over the limit of ");
        put_size(&sb, limit);
        sb_puts(&sb, " (CEREAL_LSP_CHECK_MAX)");
        s->notice = xstrdup(sb_cstr(&sb));
        sb_free(&sb);
    }
    return total && total <= limit;
}

static void check_free(Check *c)
{
    if (!c)
        return;
    cindex_free(c->cidx);
    tu_free(&c->tu);
    config_options_free(c->opt);
    free(c);
}

/* gcc stops at a missing include; the check goes on so that the symbol
 * index covers the whole file (B2 decision D2), and its diagnostics after
 * the first missing include are dropped, as gcc never reports them. */
static void drop_after_missing_include(DiagEngine *d)
{
    static const char tail[] = ": No such file or directory";
    size_t i, k, n = sizeof tail - 1;
    for (i = 0; i < d->all.len; i++) {
        const Diagnostic *dg = d->all.data[i];
        size_t m = strlen(dg->msg);
        if (dg->level >= DL_ERROR && !*dg->id && m > n &&
            !strcmp(dg->msg + m - n, tail)) {
            for (k = i + 1; k < d->all.len; k++) {
                vec_free(&d->all.data[k]->notes);
                vec_free(&d->all.data[k]->fixits);
            }
            d->all.len = i + 1;
            return;
        }
    }
}

/* NULL if the unit changed meanwhile (cancelled) or could not be opened. */
static Check *check_run(Unit *u, Snapshot *s)
{
    Check *c = xcalloc(1, sizeof *c);
    FrontendOpts fo;
    bool ok;
    if (fault_hit("lsp-check"))
        fatal("injected fault (lsp-check)");
    c->opt = options_for(s->main);
    c->opt->pp.fatal_missing_include = false; /* D2 */
    tu_init(&c->tu, c->opt);
    c->tu.sm.overlay = overlay_lookup;
    c->tu.sm.overlay_ctx = s->overlay;
    c->tu.pp.cancel = &u->cancel;
    memset(&fo, 0, sizeof fo);
    fo.check = true;
    fo.cidx = &c->cidx;
    ok = frontend_run(&c->tu, s->main, &fo);
    if (!ok || atomic_load_u32(&u->cancel)) {
        check_free(c);
        return NULL;
    }
    drop_after_missing_include(&c->tu.diag);
    return c;
}

/* ---- units --------------------------------------------------------------- */

static bool has_command(const char *path)
{
    LspConfig *c = cfg_acquire();
    size_t i;
    bool has = false;
    for (i = 0; i < c->cmds.len && !has; i++)
        has = !strcmp(c->cmds.data[i].file, path);
    lsp_config_unref(c);
    return has;
}

static bool is_header(const char *path)
{
    const char *dot = strrchr(path, '.');
    return dot && (!strcmp(dot, ".h") || !strcmp(dot, ".inc") ||
                   !strcmp(dot, ".def"));
}

static bool snapshot_has(Snapshot *s, const char *path)
{
    uint32_t i, n;
    if (!s)
        return false;
    n = srcmgr_nfiles(&s->tu.sm);
    for (i = 0; i < n; i++) {
        SrcFile *f = srcmgr_file(&s->tu.sm, i);
        if (f->kind == SF_USER && !strcmp(f->path, path))
            return true;
    }
    return false;
}

static Unit *unit_named(const char *main) /* S.m held */
{
    size_t i;
    Unit *u;
    for (i = 0; i < S.units.len; i++)
        if (!strcmp(S.units.data[i]->main, main))
            return S.units.data[i];
    u = xcalloc(1, sizeof *u);
    u->main = xstrdup(main);
    u->standalone_header = !has_command(main) && is_header(main);
    vec_push(&S.units, u);
    return u;
}

/* The unit giving a document its features: its own, or for a header
 * without a compile command, a unit that includes it. */
static Unit *unit_for(const char *path) /* S.m held */
{
    size_t i;
    if (!has_command(path) && is_header(path))
        for (i = 0; i < S.units.len; i++)
            if (!S.units.data[i]->standalone_header &&
                snapshot_has(S.units.data[i]->snap, path))
                return S.units.data[i];
    return unit_named(path);
}

static void schedule(Unit *u) /* S.m held */
{
    u->want = ++S.gen;
    atomic_store_u32(&u->cancel, 1); /* a running build is stale now */
    if (!u->queued) {
        u->queued = true;
        vec_push(&S.queue, u);
    }
    cond_broadcast(&S.work);
}

/* Whether some document has u's features (it is worth building). */
static bool unit_open(const Unit *u) /* S.m held */
{
    size_t i;
    for (i = 0; i < S.docs.len; i++)
        if (S.docs.data[i]->unit == u)
            return true;
    return false;
}

/* Whether u's current snapshot read a text of path other than the one hashing
 * to hash: by the hash its check recorded (no snapshot text is hashed under
 * S.m), else, with no index of that
 * text, by whether it read path at all. */
static bool snapshot_differs(const Unit *u, const char *path, uint64_t hash) /* S.m held */
{
    const Snapshot *s = u->snap;
    int fi;
    if (s->gen != u->want)          /* its last build failed: an edit retries it */
        return false;
    if (s->cidx && !s->cidx_carried && (fi = cindex_file(s->cidx, path)) >= 0 &&
        !s->cidx->files[fi].stale)
        return s->cidx->files[fi].hash != hash;
    return snapshot_has((Snapshot *)s, path);
}

/* A file's disk text now hashes to hash (lsp.h).  An open document is the
 * client's text, not the disk's: its edits schedule.  Of the units with a
 * document: a queued build reads the disk when it starts; a running one may
 * have read the old text, and is followed by one more (u->recheck, not a
 * cancel: a query during the build would cancel it again); an idle unit whose
 * snapshot read another text builds again. */
void lsp_file_changed(const char *path, uint64_t hash)
{
    size_t i;
    mutex_lock(&S.m);
    for (i = 0; !doc_find(path) && i < S.units.len; i++) {
        Unit *u = S.units.data[i];
        if (!u->snap || u->queued || !unit_open(u))
            continue;
        if (u->building)
            u->recheck = true;
        else if (snapshot_differs(u, path, hash))
            schedule(u);
    }
    mutex_unlock(&S.m);
}

/* The builder is done with u (its build, and its check if it had one). */
static void build_done(Unit *u) /* S.m held */
{
    u->building = false;
    if (u->recheck) {
        u->recheck = false;
        schedule(u);
    }
}

/* After a snapshot of u: headers opened on their own that u includes move
 * to u. */
static void adopt_headers(Unit *u) /* S.m held */
{
    size_t i;
    if (u->standalone_header)
        return;
    for (i = 0; i < S.docs.len; i++) {
        Doc *d = S.docs.data[i];
        if (d->unit != u && d->unit->standalone_header &&
            snapshot_has(u->snap, d->path))
            d->unit = u;
    }
}

static bool doc_open_in(void *ctx, const char *path)
{
    Unit *u = ctx;
    size_t i;
    for (i = 0; i < S.docs.len; i++)
        if (S.docs.data[i]->unit == u && !strcmp(S.docs.data[i]->path, path))
            return true;
    return false;
}

/* fatal() inside a build or a check drops that phase, not the server: the
 * phase's partial state is leaked (it may be inconsistent), after a build
 * the unit starts over with a new interner and cell cache (the check has
 * its own), and the message goes to stderr and to the client's log
 * (window/logMessage, an error). */
static void phase_failed(Unit *u, const char *phase, const char *msg)
{
    StrBuf text = {0};
    fprintf(stderr, "cereal: fatal: %s (the %s of %s is dropped)\n", msg,
            phase, u->main);
    if (!strcmp(phase, "build")) {
        interner_release(u->in);
        u->in = NULL;
        cell_cache_free(&u->cells);
    }
    sb_printf(&text, "cereal: the %s of %s failed: %s", phase, u->main, msg);
    rpc_log(1, sb_cstr(&text));
    sb_free(&text);
}

/* Whether the client takes a refresh of this view. */
static bool view_refreshes(unsigned view)
{
    return view == VIEW_TOKENS ? S.refresh : S.hint_refresh;
}

/* workspace/semanticTokens/refresh and/or workspace/inlayHint/refresh, the
 * requests of the server for the views in bits that the client refreshes: its
 * responses have no method and are skipped by the main loop.  S.m held. */
static void send_refresh(unsigned bits)
{
    static const struct {
        unsigned view;
        const char *method;
    } V[] = {{VIEW_TOKENS, "workspace/semanticTokens/refresh"},
             {VIEW_HINTS, "workspace/inlayHint/refresh"}};
    size_t i;
    for (i = 0; i < sizeof V / sizeof *V; i++) {
        StrBuf sb = {0};
        JsonWriter w;
        char id[40];
        if (!(bits & V[i].view) || !view_refreshes(V[i].view))
            continue;
        snprintf(id, sizeof id, "cereal-refresh-%u", ++S.refresh_n);
        json_init_buf(&w, &sb);
        json_begin_object(&w);
        json_key(&w, "jsonrpc");
        json_str(&w, "2.0");
        json_key(&w, "id");
        json_str(&w, id);
        json_key(&w, "method");
        json_str(&w, V[i].method);
        json_end_object(&w);
        rpc_write(sb.data, sb.len);
        sb_free(&sb);
    }
}

/* The macro phase of a unit under a fatal() trap; NULL if it was
 * cancelled, could not be opened or failed (*failed). */
static Snapshot *build_unit(Unit *u, Overlay *ov, bool *failed)
{
    FatalTrap tr;
    Options *opt;
    Snapshot *snap;
    *failed = false;
    fatal_trap_push(&tr);
    if (setjmp(tr.jb)) {
        phase_failed(u, "build", tr.msg);
        *failed = true;
        return NULL;
    }
    opt = options_for(u->main);
    snap = build(u->main, ov, opt, u->in, &u->cells, &u->cancel);
    fatal_trap_pop(&tr);
    if (!snap)
        config_options_free(opt);
    return snap;
}

/* The check phase under a fatal() trap (see check_run). */
static Check *check_unit(Unit *u, Snapshot *s)
{
    FatalTrap tr;
    Check *c;
    fatal_trap_push(&tr);
    if (setjmp(tr.jb)) {
        phase_failed(u, "check", tr.msg);
        return NULL;
    }
    c = check_run(u, s);
    if (c && c->cidx) /* files changed on disk between the phases: stale */
        cindex_validate(c->cidx, &s->tu.sm);
    fatal_trap_pop(&tr);
    return c;
}

/* ---- rename across units (B5d, 11.5) ------------------------------------------- */

typedef struct OpenDoc {
    char *path, *text;
    size_t len;
} OpenDoc;

struct DocSet {
    VEC(OpenDoc) v;
};

DocSet *lsp_docs_copy(void)
{
    DocSet *d = xcalloc(1, sizeof *d);
    size_t i;
    mutex_lock(&S.m);
    for (i = 0; i < S.docs.len; i++) {
        const Doc *s = S.docs.data[i];
        OpenDoc o;
        o.path = xstrdup(s->path);
        o.text = xmalloc(s->len + 1);
        memcpy(o.text, s->text, s->len);
        o.text[s->len] = 0;
        o.len = s->len;
        vec_push(&d->v, o);
    }
    mutex_unlock(&S.m);
    return d;
}

void lsp_docs_free(DocSet *d)
{
    size_t i;
    for (i = 0; d && i < d->v.len; i++) {
        free(d->v.data[i].path);
        free(d->v.data[i].text);
    }
    if (d)
        vec_free(&d->v);
    free(d);
}

static bool lsp_docs_lookup(void *ctx, const char *path, const char **buf, size_t *len)
{
    const DocSet *d = ctx;
    size_t i;
    for (i = 0; d && i < d->v.len; i++)
        if (!strcmp(d->v.data[i].path, path)) {
            *buf = d->v.data[i].text;
            *len = d->v.data[i].len;
            return true;
        }
    return false;
}

bool lsp_doc_state(const char *path, long long *version, uint64_t *hash)
{
    const Doc *d;
    bool open;
    mutex_lock(&S.m);
    d = doc_find(path);
    open = d != NULL;
    if (open) {
        *version = d->version;
        *hash = cindex_hash(d->text, d->len);
    }
    mutex_unlock(&S.m);
    return open;
}

/* A $/progress notification for the client's own workDoneToken. */
static void rename_progress(const JsonValue *token, const char *kind, const char *msg,
                            int pct)
{
    rpc_progress(token ? token->text : NULL, token ? token->text_len : 0, kind,
                 strcmp(kind, "begin") ? NULL : "Renaming", msg, pct);
}

typedef struct GateCtx {
    const CRename *tmpl;
    char *const *mains;
    const size_t *entries;
    char *const *overlays;    /* per unit: the words of a virtual unit, else NULL */
    CRenInactive *inact;      /* per unit */
    size_t n;
    DocSet *docs;
    LspConfig *cfg;
    const JsonValue *token;
    const uint32_t *cancel;   /* atomic, or NULL: the request is cancelled */
    char **err;               /* per unit */
    const CRenHit **hit;      /* per unit: the inactive use that no unit covers */
    uint32_t done, failed;    /* atomic */
} GateCtx;

/* Unit i's rename request: the options of its compile database entry (as the index
 * job's), the open documents' texts.  false: the database changed (err[i] says so). */
static bool gate_unit(GateCtx *g, size_t i, Options *o, CRename *q)
{
    if (g->entries[i] != (size_t)-1 &&
        (g->entries[i] >= g->cfg->cmds.len ||
         strcmp(g->cfg->cmds.data[g->entries[i]].abs_file, g->mains[i]))) {
        g->err[i] = xstrdup("the compile database changed during the rename");
        return false;
    }
    options_init(o);
    if (g->entries[i] == (size_t)-1)         /* the open unit, not in the project */
        config_options_in(g->cfg, g->mains[i], &o->rsp, o, NULL);
    else if (g->overlays && g->overlays[i])
        config_options_overlay(g->cfg, g->entries[i], g->overlays[i], &o->rsp, o, NULL);
    else
        config_options_entry(g->cfg, g->entries[i], &o->rsp, o, NULL);
    o->pp.fatal_missing_include = false;     /* as the check's (D2) */
    *q = *g->tmpl;
    q->o = o;
    q->main = g->mains[i];
    q->overlay = lsp_docs_lookup;
    q->overlay_ctx = g->docs;
    return true;
}

/* One unit's check, on a pool thread. */
static void gate_job(void *arg, size_t i)
{
    GateCtx *g = arg;
    CRename q;
    Options o;
    FatalTrap tr;
    char msg[160];
    uint32_t d;
    if (atomic_load_u32(&g->failed) || atomic_load_u32(&S.stopping) ||
        (g->cancel && atomic_load_u32(g->cancel)))
        return;
    if (!gate_unit(g, i, &o, &q)) {
        atomic_store_u32(&g->failed, 1);
        return;
    }
    q.inact = &g->inact[i];
    fatal_trap_push(&tr);
    if (setjmp(tr.jb)) {
        StrBuf sb = {0};
        sb_printf(&sb, "the rename check failed: %s", tr.msg);
        g->err[i] = (char *)sb_cstr(&sb);
    } else {
        g->err[i] = c_rename(&q);
        fatal_trap_pop(&tr);
    }
    options_free(&o);
    if (g->err[i] && !(g->overlays && g->overlays[i]))    /* a virtual unit only covers */
        atomic_store_u32(&g->failed, 1);
    d = atomic_add_u32(&g->done, 1) + 1;
    snprintf(msg, sizeof msg, "checked %u of %zu translation units", d, g->n);
    rename_progress(g->token, "report", msg, (int)(100 * d / g->n));
}

/* The inactive uses of each real unit that no other unit compiles (CONFIG_DESIGN 6): the
 * units that passed, virtual ones too, cover each other's. */
static void resolve_inactive(GateCtx *g)
{
    size_t i, j, m;
    const CRenInactive **ok = xmalloc((g->n + 1) * sizeof *ok);
    for (j = m = 0; j < g->n; j++) {
        if (g->overlays && g->overlays[j] && g->err[j]) {   /* a failed virtual unit covers nothing */
            free(g->err[j]);
            g->err[j] = NULL;
            continue;
        }
        if (!g->err[j])
            ok[m++] = &g->inact[j];
    }
    for (i = 0; i < g->n; i++) {
        const CRenInactive *self = &g->inact[i];
        const CRenInactive **others = xmalloc((m + 1) * sizeof *others);
        size_t k = 0;
        if (g->err[i] || !self->nhits || (g->overlays && g->overlays[i])) {
            free(others);
            continue;
        }
        for (j = 0; j < m; j++)
            if (ok[j] != self)
                others[k++] = ok[j];
        g->err[i] = c_rename_uncovered(self, others, k, &g->hit[i]);
        free(others);
    }
    free(ok);
}

char *lsp_rename_gate(const CRename *tmpl, char *const *mains, const size_t *entries,
                      char *const *overlays, size_t n, DocSet *docs, const JsonValue *token,
                      const uint32_t *cancel)
{
    GateCtx g;
    char *out = NULL;
    size_t i;
    memset(&g, 0, sizeof g);
    g.tmpl = tmpl;
    g.mains = mains;
    g.entries = entries;
    g.overlays = overlays;
    g.inact = xcalloc(n + 1, sizeof *g.inact);
    g.n = n;
    g.docs = docs;
    g.token = token;
    g.cancel = cancel;
    g.cfg = cfg_acquire();
    g.err = xcalloc(n + 1, sizeof *g.err);
    g.hit = xcalloc(n + 1, sizeof *g.hit);
    rename_progress(token, "begin", "checking the translation units", 0);
    project_gate(gate_job, &g, n);
    rename_progress(token, "end", NULL, -1);
    resolve_inactive(&g);
    /* test only (cereal/holdChecks "gate"): wait here, so that a test can change a file
     * after the checks */
    mutex_lock(&S.m);
    while (S.hold_gate && !S.stop)
        cond_wait(&S.work, &S.m);
    mutex_unlock(&S.m);
    for (i = 0; i < n; i++) {
        if (g.err[i] && !out) {
            StrBuf sb = {0};
            const char *base = strrchr(mains[i], '/');
            if (n > 1)                     /* which unit, when it could be any */
                sb_printf(&sb, "checking %s: ", base ? base + 1 : mains[i]);
            sb_printf(&sb, "%s", g.err[i]);
            if (g.hit[i]) {                /* an inactive group: what would turn it on (S4) */
                Options o;
                CRename q;
                char *why = NULL;
                if (gate_unit(&g, i, &o, &q)) {
                    why = c_rename_explain(&q, g.hit[i]);
                    options_free(&o);
                }
                if (why)
                    sb_printf(&sb, " (%s)", why);
                free(why);
            }
            out = (char *)sb_cstr(&sb);
        }
        free(g.err[i]);
    }
    if (!out && atomic_load_u32(&S.stopping))
        out = xstrdup("the server is shutting down");
    for (i = 0; i < n; i++)
        c_rename_inactive_free(&g.inact[i]);
    free(g.inact);
    free(g.hit);
    free(g.err);
    lsp_config_unref(g.cfg);
    return out;
}

/* A document's fix-all (lsp_fix_all) on the builder. */
typedef struct FixAllJob {
    Snapshot *snap;
    const char *path;
    FixTextEdits edits;
    bool ok;
} FixAllJob;

/* The edits `cereal fix` makes to the document in one pass, over the buffers
 * the snapshot was built from, under a fatal() trap.  The check's options
 * (D2): a missing include is not fatal. */
static void fixall_run(void *ctx)
{
    FixAllJob *j = ctx;
    FatalTrap tr;
    Options *opt = options_for(j->snap->main);
    opt->pp.fatal_missing_include = false;
    fatal_trap_push(&tr);
    if (setjmp(tr.jb)) {
        fix_edits_free(&j->edits);
        j->ok = false;
        config_options_free(opt);
        return;
    }
    j->ok = fix_unit_edits(opt, j->snap->main, j->path, overlay_lookup,
                           j->snap->overlay, &j->edits);
    fatal_trap_pop(&tr);
    config_options_free(opt);
}

const FixTextEdits *lsp_fix_all(Req *r)
{
    Snapshot *s = r->snap;
    FixAllJob j;
    FixAllEntry *e = NULL;
    Doc *d;
    size_t i;
    bool same;
    const char *buf;
    size_t len;
    mutex_lock(&S.m);
    for (i = 0; i < s->fixall.len; i++)
        if (!strcmp(s->fixall.data[i]->path, r->path))
            e = s->fixall.data[i];
    mutex_unlock(&S.m);
    if (e)
        return &e->edits;
    if (!r->on_builder) {     /* the protocol thread: not to wait for it */
        r->need_builder = true;
        return NULL;
    }
    memset(&j, 0, sizeof j);
    j.snap = s;
    j.path = r->path;
    fixall_run(&j);
    if (!j.ok) {
        fix_edits_free(&j.edits);
        return NULL;
    }
    /* the document must still be the text the edits are for */
    mutex_lock(&S.m);
    d = doc_find(r->path);
    same = d && overlay_lookup(s->overlay, r->path, &buf, &len) &&
           d->len == len && !memcmp(d->text, buf, len);
    if (same) {
        e = xcalloc(1, sizeof *e);
        e->path = xstrdup(r->path);
        e->edits = j.edits;
        vec_push(&s->fixall, e);
    }
    mutex_unlock(&S.m);
    if (!same) {
        fix_edits_free(&j.edits);
        return NULL;
    }
    return &e->edits;
}

static void *builder_main(void *arg)
{
    (void)arg;
    mutex_lock(&S.m);
    while (!S.stop) {
        Unit *u;
        Overlay *ov;
        Snapshot *snap, *old = NULL, *checking = NULL;
        CIndex *carried = NULL;
        bool failed, eligible = false;
        long long want;
        double t0, t1, t2;
        if (S.deferred.len) {
            DeferredReq *d = S.deferred.data[0];
            memmove(S.deferred.data, S.deferred.data + 1,
                    sizeof(DeferredReq *) * --S.deferred.len);
            mutex_unlock(&S.m);
            deferred_run(d);
            mutex_lock(&S.m);
            continue;
        }
        if (!S.queue.len || S.hold_builds) {
            cond_wait(&S.work, &S.m);
            continue;
        }
        u = S.queue.data[0];
        memmove(S.queue.data, S.queue.data + 1,
                sizeof(Unit *) * --S.queue.len);
        u->queued = false;
        u->building = true;
        want = u->want;
        atomic_store_u32(&u->cancel, 0);
        t0 = now_sec();
        ov = overlay_capture();
        mutex_unlock(&S.m);
        t1 = now_sec();

        /* names typed and deleted pile up in a shared interner: start a
         * new one when it has grown well past what a build needs */
        if (u->in && interner_count(u->in) > 2 * u->in_fresh + 65536) {
            interner_release(u->in);
            u->in = NULL;
        }
        if (!u->in) {
            u->in = interner_new();
            u->in_fresh = 0;
            cell_cache_free(&u->cells); /* cells hold identifiers */
        }
        snap = build_unit(u, ov, &failed);
        if (snap && !u->in_fresh)
            u->in_fresh = interner_count(u->in);
        if (!snap)
            overlay_release(ov);
        if (snap && want > u->built) {
            /* the builder is the only writer of u->snap, u->built and every
             * Snapshot.cidx: it reads them without the lock.  A snapshot
             * that will be checked carries the previous index over the edit
             * (B3_DESIGN.md 12.5) until its own check publishes. */
            eligible = check_eligible(u, snap);
            if (eligible && u->snap && u->snap->cidx) {
                double tc = now_sec();
                carried = cindex_carry(u->snap->cidx, &u->snap->tu.sm,
                                       &snap->tu.sm);
                if (stats_on())
                    fprintf(stderr, "lsp: carry %.3fs, kept %u of %u events\n",
                            now_sec() - tc, carried->nev,
                            u->snap->cidx->nev);
            }
        }

        mutex_lock(&S.m);
        if (snap && want > u->built) {
            snap->gen = want;
            old = u->snap;
            u->snap = snap;
            u->built = want;
            adopt_headers(u);
            if (eligible) {
                snap->check_state = CHECK_PENDING;
                snap->cidx = carried;
                snap->cidx_carried = carried != NULL;
                checking = snapshot_ref(snap);
                if (old) /* shown until the check ends: no flicker */
                    cdiags_carry(snap, old);
            }
            t2 = now_sec();
            lsp_publish_diagnostics(snap, NULL, S.enc, doc_open_in, u);
            if (stats_on())
                fprintf(stderr, "lsp: overlay %.3fs, build %.3fs, publish "
                        "%.3fs\n", t1 - t0, t2 - t1, now_sec() - t2);
            if (S.inactive_regions) {
                size_t i;
                for (i = 0; i < S.docs.len; i++)
                    if (S.docs.data[i]->unit == u)
                        lsp_publish_inactive(snap, S.enc,
                                             S.docs.data[i]->path);
            }
        } else if (snap) {
            snapshot_release(snap);
        }
        if (!checking) /* a barrier (waitIdle) also waits for the check */
            build_done(u);
        cond_broadcast(&S.done);
        mutex_unlock(&S.m);
        snapshot_release(old);
        if (checking) {
            /* Phase 2, outside the lock; an edit sets u->cancel, which
             * the preprocessor sees at the next token.  What it finds is
             * published only if no edit came in since (u->want is bumped
             * under the lock), so it always matches the buffers it read. */
            Check *c;
            CIndex *prev = NULL;
            double t3;
            mutex_lock(&S.m);
            /* test only (cereal/holdChecks): wait until released, edited
             * again, or stopping */
            while (S.hold && !S.stop && u->want == want)
                cond_wait(&S.work, &S.m);
            mutex_unlock(&S.m);
            t3 = now_sec();
            c = check_unit(u, checking);
            mutex_lock(&S.m);
            if (stats_on())
                fprintf(stderr, "lsp: check %.3fs%s, symbols %zu bytes\n",
                        now_sec() - t3, c ? "" : " (cancelled)",
                        c ? cindex_bytes(c->cidx) : 0);
            if (u->want == want && !atomic_load_u32(&u->cancel)) {
                if (c) {
                    lsp_publish_diagnostics(checking, &c->tu, S.enc,
                                            doc_open_in, u);
                    prev = checking->cidx; /* the carried one, if any */
                    checking->cidx = c->cidx;
                    checking->cidx_carried = false;
                    c->cidx = NULL;
                    if (checking->cidx && u->views_stale) {
                        unsigned bits = u->views_stale;
                        u->views_stale = 0;
                        send_refresh(bits);
                    }
                } else {
                    /* failed, not superseded: the carried index and
                     * diagnostics go, or stale entities would stay */
                    prev = checking->cidx;
                    checking->cidx = NULL;
                    checking->cidx_carried = false;
                    if (checking->cdiags.len) {
                        cdiags_free(checking);
                        lsp_publish_diagnostics(checking, NULL, S.enc,
                                                doc_open_in, u);
                    }
                }
            }
            checking->check_state = CHECK_DONE;
            build_done(u);
            cond_broadcast(&S.done);
            mutex_unlock(&S.m);
            cindex_free(prev); /* a request may still hold it */
            check_free(c);
            snapshot_release(checking);
        }
        mutex_lock(&S.m);
    }
    mutex_unlock(&S.m);
    return NULL;
}

/* ---- documents ------------------------------------------------------------ */

static Doc *doc_find(const char *path) /* S.m held */
{
    size_t i;
    for (i = 0; i < S.docs.len; i++)
        if (!strcmp(S.docs.data[i]->path, path))
            return S.docs.data[i];
    return NULL;
}

static void doc_free(Doc *d)
{
    free(d->path);
    free(d->uri);
    free(d->text);
    free(d);
}

/* Apply one contentChanges entry: a range edit, or the whole text. */
static void apply_change(Doc *d, const JsonValue *ch)
{
    const JsonValue *range = json_get(ch, "range");
    const char *text = json_str_of(json_get(ch, "text"), "");
    size_t tl = strlen(text);
    if (!range) {
        free(d->text);
        d->text = xstrdup(text);
        d->len = tl;
        return;
    }
    {
        const JsonValue *st = json_get(range, "start"),
                        *en = json_get(range, "end");
        size_t a = pos_to_offset(d->text, d->len,
                                 (uint32_t)json_int_of(json_get(st, "line"), 0),
                                 (uint32_t)json_int_of(json_get(st, "character"), 0),
                                 S.enc);
        size_t b = pos_to_offset(d->text, d->len,
                                 (uint32_t)json_int_of(json_get(en, "line"), 0),
                                 (uint32_t)json_int_of(json_get(en, "character"), 0),
                                 S.enc);
        char *nt;
        if (b < a)
            b = a;
        nt = xmalloc(d->len - (b - a) + tl + 1);
        memcpy(nt, d->text, a);
        memcpy(nt + a, text, tl);
        memcpy(nt + a + tl, d->text + b, d->len - b);
        d->len = d->len - (b - a) + tl;
        nt[d->len] = 0;
        free(d->text);
        d->text = nt;
    }
}

/* ---- responses ---------------------------------------------------------- */

static void send_json(StrBuf *sb)
{
    rpc_write(sb->data, sb->len);
}

static void begin_response(JsonWriter *w, StrBuf *sb, const JsonValue *id)
{
    json_init_buf(w, sb);
    json_begin_object(w);
    json_key(w, "jsonrpc");
    json_str(w, "2.0");
    json_key(w, "id");
    if (id)
        json_raw(w, id->text, id->text_len);
    else
        json_null(w);
}

static void respond_error(const JsonValue *id, int code, const char *msg)
{
    StrBuf sb = {0};
    JsonWriter w;
    begin_response(&w, &sb, id);
    json_key(&w, "error");
    json_begin_object(&w);
    json_key(&w, "code");
    json_int(&w, code);
    json_key(&w, "message");
    json_str(&w, msg);
    json_end_object(&w);
    json_end_object(&w);
    send_json(&sb);
    sb_free(&sb);
}

static void respond_null(const JsonValue *id)
{
    StrBuf sb = {0};
    JsonWriter w;
    begin_response(&w, &sb, id);
    json_key(&w, "result");
    json_null(&w);
    json_end_object(&w);
    send_json(&sb);
    sb_free(&sb);
}

static void initialize(const JsonValue *id, const JsonValue *params)
{
    StrBuf sb = {0};
    JsonWriter w;
    const JsonValue *encs =
        json_path(params, "capabilities.general.positionEncodings");
    const char *root_uri = json_str_of(json_get(params, "rootUri"), NULL);
    const char *root = NULL;
    Arena a;
    size_t i;
    arena_init(&a);
    S.enc = ENC_UTF16;
    for (i = 0; encs && encs->kind == JV_ARR && i < encs->len; i++)
        if (!strcmp(json_str_of(encs->items[i], ""), "utf-8"))
            S.enc = ENC_UTF8;
    S.inactive_regions = json_bool_of(
        json_path(params, "capabilities.textDocument.inactiveRegionsCapabilities"
                          ".inactiveRegions"), false);
    S.refresh = json_bool_of(
        json_path(params, "capabilities.workspace.semanticTokens.refreshSupport"),
        false);
    S.hint_refresh = json_bool_of(
        json_path(params, "capabilities.workspace.inlayHint.refreshSupport"),
        false);
    S.hints = json_path(params, "capabilities.textDocument.inlayHint") &&
              json_bool_of(json_path(params, "initializationOptions.inlayHints"),
                           true);
    S.code_actions = json_path(params, "capabilities.textDocument.codeAction."
                                       "codeActionLiteralSupport") != NULL;
    S.doc_changes = json_bool_of(
        json_path(params, "capabilities.workspace.workspaceEdit.documentChanges"),
        false);
    if (root_uri)
        root = uri_to_path(&a, root_uri);
    if (!root)
        root = json_str_of(json_get(params, "rootPath"), NULL);
    S.cfg = xcalloc(1, sizeof *S.cfg);
    config_init(S.cfg, root, NULL);
    S.cfg->refs = 1;
    arena_free(&a);
    project_start(params, S.cfg);

    begin_response(&w, &sb, id);
    json_key(&w, "result");
    json_begin_object(&w);
    json_key(&w, "capabilities");
    json_begin_object(&w);
    json_key(&w, "positionEncoding");
    json_str(&w, S.enc == ENC_UTF8 ? "utf-8" : "utf-16");
    json_key(&w, "textDocumentSync");
    json_begin_object(&w);
    json_key(&w, "openClose");
    json_bool(&w, true);
    json_key(&w, "change");
    json_int(&w, 2); /* incremental */
    json_end_object(&w);
    json_key(&w, "definitionProvider");
    json_bool(&w, true);
    json_key(&w, "declarationProvider");
    json_bool(&w, true);
    json_key(&w, "typeDefinitionProvider");
    json_bool(&w, true);
    json_key(&w, "referencesProvider");
    json_bool(&w, true);
    json_key(&w, "documentHighlightProvider");
    json_bool(&w, true);
    json_key(&w, "hoverProvider");
    json_bool(&w, true);
    json_key(&w, "completionProvider");
    json_begin_object(&w);
    json_key(&w, "resolveProvider");
    json_bool(&w, false);
    json_end_object(&w);
    json_key(&w, "documentSymbolProvider");
    json_bool(&w, true);
    json_key(&w, "semanticTokensProvider");
    json_begin_object(&w);
    json_key(&w, "legend");
    json_begin_object(&w);
    json_key(&w, "tokenTypes");
    json_begin_array(&w);
    for (i = 0; lsp_token_types[i]; i++)
        json_str(&w, lsp_token_types[i]);
    json_end_array(&w);
    json_key(&w, "tokenModifiers");
    json_begin_array(&w);
    for (i = 0; lsp_token_modifiers[i]; i++)
        json_str(&w, lsp_token_modifiers[i]);
    json_end_array(&w);
    json_end_object(&w);
    json_key(&w, "range");
    json_bool(&w, true);
    json_key(&w, "full");
    json_begin_object(&w);
    json_key(&w, "delta");
    json_bool(&w, true);
    json_end_object(&w);
    json_end_object(&w);
    json_key(&w, "foldingRangeProvider");
    json_bool(&w, true);
    json_key(&w, "renameProvider");
    json_begin_object(&w);
    json_key(&w, "prepareProvider");
    json_bool(&w, true);
    json_end_object(&w);
    if (S.code_actions) {
        json_key(&w, "codeActionProvider");
        json_begin_object(&w);
        json_key(&w, "codeActionKinds");
        json_begin_array(&w);
        json_str(&w, "quickfix");
        json_str(&w, "source.fixAll.cereal");
        json_end_array(&w);
        json_key(&w, "resolveProvider");
        json_bool(&w, false);
        json_end_object(&w);
    }
    json_key(&w, "callHierarchyProvider");
    json_bool(&w, true);
    json_key(&w, "workspaceSymbolProvider");
    json_bool(&w, true);
    if (S.hints) {
        json_key(&w, "inlayHintProvider");
        json_bool(&w, true);
    }
    json_key(&w, "signatureHelpProvider");
    json_begin_object(&w);
    json_key(&w, "triggerCharacters");
    json_begin_array(&w);
    json_str(&w, "(");
    json_str(&w, ",");
    json_end_array(&w);
    json_end_object(&w);
    json_key(&w, "inactiveRegionsProvider"); /* clangd extension */
    json_bool(&w, true);
    json_key(&w, "experimental");
    json_begin_object(&w);
    json_key(&w, "cereal/configExplain");
    json_bool(&w, true);
    json_end_object(&w);
    json_end_object(&w);
    json_key(&w, "serverInfo");
    json_begin_object(&w);
    json_key(&w, "name");
    json_str(&w, "cereal");
    json_end_object(&w);
    json_end_object(&w);
    json_end_object(&w);
    send_json(&sb);
    sb_free(&sb);
    S.initialized = true;
}

/* ---- requests ------------------------------------------------------------ */

typedef enum {
    R_DEF, R_DECL, R_TYPEDEF, R_REFS, R_HIGHLIGHT, R_HOVER, R_COMPLETION,
    R_SYMBOLS, R_SEMTOK, R_SEMTOK_DELTA, R_SEMTOK_RANGE, R_FOLDING,
    R_PREP_RENAME, R_RENAME, R_PREP_CALLS, R_IN_CALLS, R_OUT_CALLS,
    R_SIGHELP, R_EXPAND, R_CODE_ACTION, R_HINTS, R_CONFIG_EXPLAIN
} ReqKind;

/* What a request waits for before it reads the C index (B3_DESIGN.md 12.6).
 * Every policy but CP_NONE first waits (D1, up to 1.5 s) for the snapshot of
 * the newest edit, so that positions match; the policies differ in when they
 * also wait for its check. */
typedef enum {
    CP_NONE,    /* waits for nothing: reads neither the C index nor a
                   position (foldingRange) */
    CP_ANY,     /* only if the snapshot has no index at all; else answers from
                   its own or the carried index */
    CP_POS,     /* CP_ANY, and when the position is in a carried index's damage */
    CP_WAIT,    /* always: lists the user acts on (references, rename) */
    CP_VIEW,    /* semantic tokens and inlay hints: CP_ANY if the client takes
                   a refresh of the view (the server asks again after the
                   check), else CP_WAIT */
    CP_SNAP     /* the newest edit's snapshot only, never its check (code
                   actions: carried fix-its are valid; a macro expansion) */
} CPolicy;

static const struct {
    const char *method;
    ReqKind kind;
    CPolicy policy;
} REQS[] = {
    {"textDocument/definition", R_DEF, CP_POS},
    {"textDocument/declaration", R_DECL, CP_POS},
    {"textDocument/typeDefinition", R_TYPEDEF, CP_POS},
    {"textDocument/references", R_REFS, CP_WAIT},
    {"textDocument/documentHighlight", R_HIGHLIGHT, CP_ANY},
    {"textDocument/hover", R_HOVER, CP_POS},
    {"textDocument/completion", R_COMPLETION, CP_ANY},
    {"textDocument/documentSymbol", R_SYMBOLS, CP_ANY},
    {"textDocument/semanticTokens/full", R_SEMTOK, CP_VIEW},
    {"textDocument/semanticTokens/full/delta", R_SEMTOK_DELTA, CP_VIEW},
    {"textDocument/semanticTokens/range", R_SEMTOK_RANGE, CP_VIEW},
    {"textDocument/inlayHint", R_HINTS, CP_VIEW},
    {"textDocument/foldingRange", R_FOLDING, CP_NONE},
    {"textDocument/prepareRename", R_PREP_RENAME, CP_WAIT},
    {"textDocument/rename", R_RENAME, CP_WAIT},
    {"textDocument/prepareCallHierarchy", R_PREP_CALLS, CP_POS},
    {"callHierarchy/incomingCalls", R_IN_CALLS, CP_WAIT},
    {"callHierarchy/outgoingCalls", R_OUT_CALLS, CP_WAIT},
    {"textDocument/signatureHelp", R_SIGHELP, CP_ANY},
    {"cereal/expandMacro", R_EXPAND, CP_SNAP},
    {"cereal/configExplain", R_CONFIG_EXPLAIN, CP_POS},
    {"textDocument/codeAction", R_CODE_ACTION, CP_SNAP},
    {NULL, R_DEF, CP_NONE}};

/* The request's position lies in the damage of the carried index (S.m held). */
static bool pos_damaged(Snapshot *s, const char *path,
                        const JsonValue *params)
{
    const SrcFile *file = index_find_file(&s->ix, path);
    const JsonValue *pos = json_get(params, "position");
    int fi = s->cidx ? cindex_file(s->cidx, path) : -1;
    if (!file || fi < 0 || !pos)
        return false;
    return cindex_damaged(s->cidx, fi,
                          (uint32_t)pos_to_offset(file->buf, file->size,
                                                  (uint32_t)json_int_of(json_get(pos, "line"), 0),
                                                  (uint32_t)json_int_of(json_get(pos, "character"), 0),
                                                  S.enc));
}

/* Whether a request of this policy must still wait (S.m held). */
static bool must_wait(Unit *u, CPolicy p, const char *path,
                      const JsonValue *params)
{
    Snapshot *s = u->snap;
    if (s->gen < u->want)
        return true;
    if (p == CP_SNAP || s->check_state != CHECK_PENDING)
        return false;
    if (p == CP_WAIT || !s->cidx)
        return true;
    return p == CP_POS && pos_damaged(s, path, params);
}

/* The document a request is about: textDocument.uri; for a call hierarchy
 * follow-up the document that answered prepare (item.data.doc), so that an
 * item in an unopened header runs in its unit, else item.uri. */
static const char *request_uri(const JsonValue *params)
{
    const char *u = json_str_of(json_path(params, "textDocument.uri"), NULL);
    if (!u)
        u = json_str_of(json_path(params, "item.data.doc"), NULL);
    return u ? u : json_str_of(json_path(params, "item.uri"), NULL);
}

/* A copy of an open document's text, for placing the project's names. */
static char *ws_doc_text(const char *path, size_t *len)
{
    char *t = NULL;
    Doc *d;
    mutex_lock(&S.m);
    if ((d = doc_find(path)) != NULL) {
        t = xmalloc(d->len + 1);
        memcpy(t, d->text, d->len);
        t[d->len] = 0;
        *len = d->len;
    }
    mutex_unlock(&S.m);
    return t;
}

/* workspace/symbol (B4_DESIGN.md 7, B5_DESIGN.md 11.1): the symbols of the
 * units that have an open document, from what each has now, and the project's
 * other names from the index.  It has no document and never waits for a
 * build or a check, nor starts one (E6). */
static void workspace_symbol(const JsonValue *id, const JsonValue *params)
{
    VEC(WsUnit) us = {0};
    VEC(char *) docs = {0};
    StrBuf sb = {0};
    JsonWriter w;
    size_t i, j;
    mutex_lock(&S.m);
    for (i = 0; i < S.docs.len; i++) {
        Snapshot *s = S.docs.data[i]->unit->snap;
        vec_push(&docs, xstrdup(S.docs.data[i]->path));
        for (j = 0; s && j < us.len; j++)
            if (us.data[j].snap == s)
                s = NULL;                /* the unit is in already */
        if (s)
            vec_push(&us, ((WsUnit){snapshot_ref(s), cindex_ref(s->cidx)}));
    }
    mutex_unlock(&S.m);
    begin_response(&w, &sb, id);
    json_key(&w, "result");
    lsp_workspace_symbols(us.data, us.len, (const char *const *)docs.data,
                          docs.len, project_index(), ws_doc_text,
                          json_str_of(json_get(params, "query"), ""), S.enc, &w);
    json_end_object(&w);
    send_json(&sb);
    sb_free(&sb);
    for (i = 0; i < us.len; i++) {
        snapshot_release(us.data[i].snap);
        cindex_free((CIndex *)us.data[i].cx);
    }
    vec_free(&us);
    for (i = 0; i < docs.len; i++)
        free(docs.data[i]);
    vec_free(&docs);
}

/* Answers a request.  True: the builder thread has taken it over (it owns
 * body and msg, the message's arena, now); else they are the caller's. */
static bool handle_request(const JsonValue *id, ReqKind k, CPolicy pol,
                           const JsonValue *params, char *body, Arena *msg)
{
    /* CP_VIEW requests: the view whose refresh the client may take */
    unsigned view = pol != CP_VIEW ? 0 : k == R_HINTS ? VIEW_HINTS : VIEW_TOKENS;
    Arena a;
    Req r;
    CIndex *cx = NULL;       /* the reference r.cidx holds */
    const char *uri = request_uri(params);
    char *path;
    Doc *d;
    Unit *u;
    StrBuf sb = {0};
    JsonWriter w;
    PqFiles fs;              /* the run's files (r.pq), from the snapshot on */
    const char *err = NULL, *refuse_msg;
    int refuse_code;
    bool failed = false;     /* a rename or prepareRename refused (err says why) */
    double t0 = now_sec(), t1;
    arena_init(&a);
    path = uri ? uri_to_path(&a, uri) : NULL;
    memset(&r, 0, sizeof r);
    mutex_lock(&S.m);
    d = path ? doc_find(path) : NULL;
    if (!d) {
        mutex_unlock(&S.m);
        arena_free(&a);
        respond_null(id);
        return false;
    }
    u = d->unit;
    while (!u->snap && !S.stop) /* first build of this unit */
        cond_wait(&S.done, &S.m);
    if (pol == CP_VIEW)
        pol = view_refreshes(view) ? CP_ANY : CP_WAIT;
    if (pol != CP_NONE) {
        /* wait a little (B2 decision D1, B3_DESIGN.md 12.6) for the newest
         * edit's snapshot, and for its check where the policy says so; then
         * answer from what is there (the carried index, or the macros
         * alone if there is none) */
        struct timespec dl = cond_deadline(1.5);
        while (!S.stop && must_wait(u, pol, path, params))
            if (!cond_timedwait(&S.done, &S.m, &dl))
                break;
    }
    r.snap = snapshot_ref(u->snap);
    if (r.snap) {
        cx = cindex_ref(r.snap->cidx);
        r.cidx = cx;
        r.c_carried = cx && r.snap->cidx_carried;
        r.c_fresh = cx && !r.c_carried && r.snap->gen == u->want &&
                    r.snap->check_state == CHECK_DONE;
        r.doc_changes = S.doc_changes;
        if (k == R_CODE_ACTION)
            lsp_cdiags_copy(r.snap, &r);
        if (view && !(cx && !r.c_carried && r.snap->gen == u->want) &&
            (r.snap->check_state == CHECK_PENDING || r.snap->gen < u->want))
            u->views_stale |= view;  /* a check will publish: refresh then */
    }
    r.text = arena_strndup(&a, d->text, d->len);
    r.text_len = d->len;
    mutex_unlock(&S.m);
    if (!r.snap) {
        arena_free(&a);
        respond_null(id);
        return false;
    }
    r.path = path;
    r.enc = S.enc;
    r.arena = &a;
    r.params = params;
    r.pi = project_index();
    r.doc_text = ws_doc_text;
    r.file = index_find_file(&r.snap->ix, path);
    pq_init(&fs, r.doc_text, r.enc, r.file ? r.file->path : r.path, r.text, r.text_len);
    r.pq = &fs;

    begin_response(&w, &sb, id);
    json_key(&w, "result");
    if (!r.file) {
        json_null(&w);
    } else {
        switch (k) {
        case R_DEF: lsp_definition(&r, &w); break;
        case R_DECL: lsp_declaration(&r, &w); break;
        case R_TYPEDEF: lsp_type_definition(&r, &w); break;
        case R_REFS: lsp_references(&r, &w); break;
        case R_HIGHLIGHT: lsp_document_highlight(&r, &w); break;
        case R_HOVER: lsp_hover(&r, &w); break;
        case R_COMPLETION: lsp_completion(&r, &w); break;
        case R_SYMBOLS: lsp_document_symbols(&r, &w); break;
        case R_SEMTOK: lsp_semantic_tokens(&r, &w, NULL); break;
        case R_SEMTOK_DELTA:
            lsp_semantic_tokens(&r, &w, json_str_of(json_get(params,
                                                             "previousResultId"),
                                                    ""));
            break;
        case R_SEMTOK_RANGE: lsp_semantic_tokens_range(&r, &w); break;
        case R_FOLDING: lsp_folding(&r, &w); break;
        case R_PREP_RENAME:
        case R_RENAME:
            failed = !(k == R_RENAME ? lsp_rename : lsp_prepare_rename)(&r, &w, &err);
            break;
        case R_PREP_CALLS: lsp_prepare_call_hierarchy(&r, &w); break;
        case R_IN_CALLS: lsp_calls(&r, &w, true); break;
        case R_OUT_CALLS: lsp_calls(&r, &w, false); break;
        case R_SIGHELP: lsp_signature_help(&r, &w); break;
        case R_EXPAND: lsp_expand_macro(&r, &w); break;
        case R_CONFIG_EXPLAIN: lsp_config_explain(&r, &w); break;
        case R_CODE_ACTION: lsp_code_action(&r, &w); break;
        case R_HINTS: lsp_inlay_hints(&r, &w); break;
        }
    }
    /* a position the client's edit touches, or a text that moved under a rename: the
     * answer is for another text (docs/LSP.md "Waiting"); a rename or prepareRename
     * that fails says why */
    if (failed || r.modified) {
        refuse_code = r.modified ? -32801 /* ContentModified */ : -32803 /* RequestFailed */;
        refuse_msg = err ? err : "the document changed at the position; its edit is not built yet";
        goto refuse;
    }
    if (r.need_builder || r.need_worker) {
        /* the fix-all or the rename's checks are for the builder to compute,
         * which may be busy for a build: it answers the request, the
         * protocol thread goes on.  A rename across units checks on the index
         * pool and keeps the builder free: a thread of its own answers it. */
        DeferredReq *q = xcalloc(1, sizeof *q);
        pq_free(&fs);                      /* the run makes its own */
        r.pq = NULL;
        q->kind = k;
        q->id = id;
        q->msg = *msg;
        q->body = body;
        q->a = a;
        q->r = r;
        q->r.arena = &q->a;
        q->r.cancel = &q->cancel;
        q->cx = cx;
        sb_free(&sb);
        mutex_lock(&S.m);
        if (r.need_worker) {
            pthread_t th;
            S.workers++;
            vec_push(&S.active, q);
            if (pthread_create(&th, NULL, rename_worker, q) != 0)
                fatal("cannot start the rename thread");
            pthread_detach(th);
        } else {
            vec_push(&S.deferred, q);
            cond_broadcast(&S.work);
        }
        mutex_unlock(&S.m);
        return true;
    }
    json_end_object(&w);
    pq_free(&fs);                          /* before the reply (projq.h, pq_free) */
    t1 = now_sec();
    send_json(&sb);
    if (stats_on())
        fprintf(stderr, "lsp: request %d: %.3fs, sent %zu bytes in %.3fs, "
                "carried %d\n", (int)k, t1 - t0, sb.len, now_sec() - t1,
                (int)r.c_carried);
    sb_free(&sb);
    lsp_cdiags_release(&r);
    snapshot_release(r.snap);
    cindex_free(cx);
    arena_free(&a);
    return false;
refuse:
    sb.len = 0;
    sb_free(&sb);
    pq_free(&fs);
    lsp_cdiags_release(&r);
    snapshot_release(r.snap);
    cindex_free(cx);
    respond_error(id, refuse_code, refuse_msg);
    arena_free(&a);
    return false;
}

/* Whether the document still has the text the request was made for. */
static bool doc_unchanged(const Req *r)
{
    Doc *doc;
    bool same;
    mutex_lock(&S.m);
    doc = doc_find(r->path);
    same = doc && doc->len == r->text_len &&
           !memcmp(doc->text, r->text, r->text_len);
    mutex_unlock(&S.m);
    return same;
}

/* A deferred request, answered on the builder thread (r.on_builder): the
 * request again, now with the fix-all computed or the rename checked.  If
 * the document has changed since the request, both fail with ContentModified:
 * their edits are for the old text. */
static void deferred_run(DeferredReq *d)
{
    Req *r = &d->r;
    StrBuf sb = {0};
    JsonWriter w;
    PqFiles fs;
    const char *err = NULL;
    int code = 0;
    /* test only (cereal/holdChecks): wait until released or stopping */
    mutex_lock(&S.m);
    while (S.hold && !S.stop)
        cond_wait(&S.work, &S.m);
    mutex_unlock(&S.m);
    if (atomic_load_u32(&d->cancel)) {     /* cancelled before it began */
        respond_error(d->id, -32800 /* RequestCancelled */, "cancelled");
        goto done;
    }
    r->on_builder = true;
    r->need_builder = false;
    r->need_worker = false;
    pq_init(&fs, r->doc_text, r->enc, r->file ? r->file->path : r->path, r->text, r->text_len);
    r->pq = &fs;
    begin_response(&w, &sb, d->id);
    json_key(&w, "result");
    if (d->kind == R_RENAME) {
        if (!lsp_rename(r, &w, &err))      /* (the rename itself finds a changed text) */
            code = r->cancelled ? -32800 /* RequestCancelled */
                 : r->modified ? -32801 /* ContentModified */
                               : -32803 /* RequestFailed */;
        else
            json_end_object(&w);
    } else if (!doc_unchanged(r)) {
        code = -32801 /* ContentModified */;
        err = "the document changed while the fix-all was computed";
    } else {
        lsp_code_action(r, &w);
        json_end_object(&w);
    }
    pq_free(&fs);                          /* before the reply (projq.h, pq_free) */
    r->pq = NULL;
    if (code)
        respond_error(d->id, code, err);
    else
        send_json(&sb);
    sb_free(&sb);
done:
    mutex_lock(&S.m);                      /* no cancel finds it from here on */
    {
        size_t i;
        for (i = 0; i < S.active.len; i++)
            if (S.active.data[i] == d) {
                S.active.data[i] = S.active.data[--S.active.len];
                break;
            }
    }
    mutex_unlock(&S.m);
    deferred_free(d);
}

/* A rename across units on its own thread (S.workers is counted for the
 * shutdown to wait on). */
static void *rename_worker(void *arg)
{
    deferred_run(arg);
    mutex_lock(&S.m);
    S.workers--;
    cond_broadcast(&S.done);
    mutex_unlock(&S.m);
    return NULL;
}

static void deferred_free(DeferredReq *d)
{
    lsp_cdiags_release(&d->r);
    snapshot_release(d->r.snap);
    cindex_free(d->cx);
    arena_free(&d->a);
    arena_free(&d->msg);
    free(d->body);
    free(d);
}

/* $/cancelRequest: a deferred request (a rename on its thread, or a code action
 * the builder has not begun) answers RequestCancelled; any other request is
 * answered before the next message is read, so there is nothing to cancel. */
static void cancel_request(const JsonValue *params)
{
    const JsonValue *id = json_get(params, "id");
    DeferredReq *const *v[2];
    size_t len[2], k, i;
    if (!id)
        return;
    mutex_lock(&S.m);
    v[0] = S.deferred.data; len[0] = S.deferred.len;
    v[1] = S.active.data;   len[1] = S.active.len;
    for (k = 0; k < 2; k++)
        for (i = 0; i < len[k]; i++) {
            const JsonValue *x = v[k][i]->id;
            if (x->text_len == id->text_len && !memcmp(x->text, id->text, x->text_len))
                atomic_store_u32(&v[k][i]->cancel, 1);
        }
    mutex_unlock(&S.m);
}

static void did_open(const JsonValue *params)
{
    const JsonValue *td = json_get(params, "textDocument");
    const char *uri = json_str_of(json_get(td, "uri"), NULL);
    const char *text = json_str_of(json_get(td, "text"), "");
    Arena a;
    char *path;
    Doc *d;
    if (!uri)
        return;
    arena_init(&a);
    path = uri_to_path(&a, uri);
    if (path) {
        mutex_lock(&S.m);
        if (!(d = doc_find(path))) {
            d = xcalloc(1, sizeof *d);
            d->path = xstrdup(path);
            d->uri = xstrdup(uri);
            vec_push(&S.docs, d);
        }
        free(d->text);
        d->text = xstrdup(text);
        d->len = strlen(text);
        d->version = json_int_of(json_get(td, "version"), -1);
        d->unit = unit_for(path);
        schedule(d->unit);
        mutex_unlock(&S.m);
        project_doc(path, true);
    }
    arena_free(&a);
}

static void did_save(const JsonValue *params)
{
    const char *uri = json_str_of(json_path(params, "textDocument.uri"), NULL);
    Arena a;
    char *path;
    if (!uri)
        return;
    arena_init(&a);
    path = uri_to_path(&a, uri);
    if (path)
        project_save(path);
    arena_free(&a);
}

static void did_change(const JsonValue *params)
{
    const char *uri = json_str_of(json_path(params, "textDocument.uri"), NULL);
    const JsonValue *changes = json_get(params, "contentChanges");
    Arena a;
    char *path;
    Doc *d;
    size_t i;
    if (!uri)
        return;
    arena_init(&a);
    path = uri_to_path(&a, uri);
    mutex_lock(&S.m);
    if (path && (d = doc_find(path)) != NULL) {
        for (i = 0; changes && changes->kind == JV_ARR && i < changes->len; i++)
            apply_change(d, changes->items[i]);
        d->version = json_int_of(json_path(params, "textDocument.version"),
                                 -1);
        schedule(d->unit);
    }
    mutex_unlock(&S.m);
    project_edit();
    arena_free(&a);
}

static void did_close(const JsonValue *params)
{
    const char *uri = json_str_of(json_path(params, "textDocument.uri"), NULL);
    Arena a;
    char *path;
    size_t i;
    if (!uri)
        return;
    arena_init(&a);
    path = uri_to_path(&a, uri);
    mutex_lock(&S.m);
    for (i = 0; path && i < S.docs.len; i++)
        if (!strcmp(S.docs.data[i]->path, path)) {
            Doc *d = S.docs.data[i];
            Unit *u = d->unit;
            S.docs.data[i] = S.docs.data[--S.docs.len];
            doc_free(d);
            schedule(u); /* back to the file on disk */
            break;
        }
    mutex_unlock(&S.m);
    if (path) {
        project_doc(path, false);
        lsp_forget_tokens(path);
    }
    if (uri) { /* clear its diagnostics */
        StrBuf sb = {0};
        JsonWriter w;
        json_init_buf(&w, &sb);
        json_begin_object(&w);
        json_key(&w, "jsonrpc");
        json_str(&w, "2.0");
        json_key(&w, "method");
        json_str(&w, "textDocument/publishDiagnostics");
        json_key(&w, "params");
        json_begin_object(&w);
        json_key(&w, "uri");
        json_str(&w, uri);
        json_key(&w, "diagnostics");
        json_begin_array(&w);
        json_end_array(&w);
        json_end_object(&w);
        json_end_object(&w);
        send_json(&sb);
        sb_free(&sb);
    }
    arena_free(&a);
}

/* ---- main loop ------------------------------------------------------------ */

int lsp_main(FILE *in, FILE *out)
{
    char *body;
    size_t len;
    int rc = 1;
    memset(&S, 0, sizeof S);
    mutex_init(&S.m);
    mutex_init(&S.cfg_m);
    cond_init(&S.work);
    cond_init(&S.done);
    pool_init(&S.pool, 0, 0);
    S.pool.trap_fatal = true; /* a build's fatal() ends at its builder */
    rpc_set_output(out);
    if (pthread_create(&S.builder, NULL, builder_main, NULL) != 0)
        fatal("cannot start the builder thread");
    for (;;) {
        Arena a;
        JsonValue *msg, *id, *params;
        const char *method;
        double t0 = now_sec(), t1;
        bool taken = false;         /* body and a are the builder's now */
        if (!(body = rpc_read(in, &len)))
            break;
        t1 = now_sec();
        arena_init(&a);
        msg = json_parse(&a, body, len); /* values point into body */
        if (stats_on() && len > (1u << 20))
            fprintf(stderr, "lsp: %zu-byte message: read %.3fs, parse %.3fs\n",
                    len, t1 - t0, now_sec() - t1);
        if (!msg || msg->kind != JV_OBJ) {
            respond_error(NULL, -32700, "parse error");
            free(body);
            arena_free(&a);
            continue;
        }
        method = json_str_of(json_get(msg, "method"), NULL);
        id = json_get(msg, "id");
        params = json_get(msg, "params");
        if (!method) { /* a response: to the project's progress request, or
                        * to a refresh, which needs nothing */
            if (id)
                (void)project_response(id);
            free(body);
            arena_free(&a);
            continue;
        }
        if (!strcmp(method, "exit")) {
            rc = S.shutdown ? 0 : 1;
            free(body);
            arena_free(&a);
            break;
        }
        if (!strcmp(method, "initialize")) {
            initialize(id, params);
        } else if (!S.initialized) {
            if (id)
                respond_error(id, -32002, "server not initialized");
        } else if (!strcmp(method, "shutdown")) {
            S.shutdown = true;
            respond_null(id);
        } else if (!strcmp(method, "initialized")) {
            project_go();
        } else if (!strcmp(method, "textDocument/didSave")) {
            did_save(params);
        } else if (!strcmp(method, "textDocument/didOpen")) {
            did_open(params);
        } else if (!strcmp(method, "textDocument/didChange")) {
            did_change(params);
        } else if (!strcmp(method, "textDocument/didClose")) {
            did_close(params);
        } else if (!strcmp(method, "cereal/waitIdle") && id) {
            /* answers once no build is queued or running: everything
             * published so far is current (a barrier for tests) */
            size_t i;
            bool busy;
            mutex_lock(&S.m);
            do {
                busy = S.queue.len > 0;
                for (i = 0; i < S.units.len && !busy; i++)
                    busy = S.units.data[i]->building;
                if (busy)
                    cond_wait(&S.done, &S.m);
            } while (busy && !S.stop);
            mutex_unlock(&S.m);
            respond_null(id);
        } else if (!strcmp(method, "cereal/indexStats") && id) {
            /* test only: the project index's counters */
            StrBuf sb = {0};
            JsonWriter w;
            begin_response(&w, &sb, id);
            json_key(&w, "result");
            project_stats(&w);
            json_end_object(&w);
            send_json(&sb);
            sb_free(&sb);
        } else if (!strcmp(method, "cereal/indexWait") && id) {
            /* test only: a barrier for the scheduler (project.h) */
            project_wait(json_bool_of(json_get(params, "idle"), true));
            respond_null(id);
        } else if (!strcmp(method, "cereal/indexHold") && id) {
            project_hold(json_bool_of(json_get(params, "hold"), false));
            respond_null(id);
        } else if (!strcmp(method, "cereal/holdChecks") && id) {
            /* test only: while held, a check waits at its start (an edit,
             * the release or shutdown ends the wait).  Do not combine with
             * cereal/waitIdle, which waits for the check. */
            mutex_lock(&S.m);
            S.hold = json_bool_of(json_get(params, "hold"), false);
            /* "builds": the builder also waits before each build, so that
             * a snapshot goes stale (code action tests) */
            S.hold_builds = S.hold && json_bool_of(json_get(params, "builds"),
                                                   false);
            /* "gate": a rename waits after its units' checks (not the same
             * hold: it applies on its own) */
            S.hold_gate = json_bool_of(json_get(params, "gate"), false);
            cond_broadcast(&S.work);
            mutex_unlock(&S.m);
            respond_null(id);
        } else if (!id && !strcmp(method, "$/cancelRequest")) {
            cancel_request(params);
        } else if (id && !strcmp(method, "workspace/symbol")) {
            workspace_symbol(id, params);
        } else if (id) {
            int i;
            for (i = 0; REQS[i].method; i++)
                if (!strcmp(method, REQS[i].method))
                    break;
            if (REQS[i].method)
                taken = handle_request(id, REQS[i].kind, REQS[i].policy,
                                       params, body, &a);
            else
                respond_error(id, -32601, "method not found");
        }
        /* other notifications (didSave, initialized, ...)
         * need nothing: requests are answered synchronously, a code action
         * that needs the fix-all by the builder thread (handle_request) */
        if (!taken) {
            free(body);
            arena_free(&a);
        }
    }
    mutex_lock(&S.m);
    S.stop = true;
    atomic_store_u32(&S.stopping, 1);
    {
        size_t i; /* a running build or check need not finish */
        for (i = 0; i < S.units.len; i++)
            atomic_store_u32(&S.units.data[i]->cancel, 1);
    }
    cond_broadcast(&S.work);
    cond_broadcast(&S.done);
    while (S.workers)                   /* the renames' checks end first */
        cond_wait(&S.done, &S.m);
    mutex_unlock(&S.m);
    pthread_join(S.builder, NULL);
    project_stop();             /* before the units: it reads them only under S.m
                                 * (lsp_file_changed), and ends first (4.4) */
    {
        size_t i;
        for (i = 0; i < S.units.len; i++) {
            snapshot_release(S.units.data[i]->snap);
            cell_cache_free(&S.units.data[i]->cells);
            interner_release(S.units.data[i]->in);
            free(S.units.data[i]->main);
            free(S.units.data[i]);
        }
        for (i = 0; i < S.docs.len; i++)
            doc_free(S.docs.data[i]);
        for (i = 0; i < S.deferred.len; i++) /* unanswered at exit */
            deferred_free(S.deferred.data[i]);
        vec_free(&S.deferred);
        vec_free(&S.active);
        vec_free(&S.units);
        vec_free(&S.docs);
        vec_free(&S.queue);
    }
    lsp_forget_tokens(NULL);
    if (S.cfg)                          /* the jobs are gone: only its own reference is left */
        lsp_config_unref(S.cfg);
    pool_free(&S.pool);
    return rc;
}
