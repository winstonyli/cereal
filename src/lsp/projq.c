/* projq.c - answering from the project index (projq.h). */
#include "projq.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "project.h"

static uint64_t cur_hash(PqFile *f);

void pq_init(PqFiles *fs, WsDocText doc_text, PosEncoding enc, const char *path,
             const char *text, size_t len)
{
    memset(fs, 0, sizeof *fs);
    fs->path = path;
    fs->text = text;
    fs->len = len;
    fs->doc_text = doc_text;
    fs->enc = enc;
    fs->budget = PQ_MAX_ENTRIES;
    arena_init(&fs->a);
}

void pq_free(PqFiles *fs)
{
    size_t i;
    if (fs->hint)
        project_hint_sweep();
    if (fs->truncated) {
        char msg[160];
        snprintf(msg, sizeof msg, "cereal: the project index's answer was cut at %u entries",
                 PQ_MAX_ENTRIES);
        rpc_log(2, msg);
    }
    for (i = 0; i < fs->v.len; i++) {
        PqFile *f = fs->v.data[i];
        if (f->moved)
            lsp_file_changed(f->path, cur_hash(f));
        free(f->path);
        free(f->own);
        free(f->disk.own);
        vec_free(&f->lines);
        free(f);
    }
    vec_free(&fs->v);
    free(fs->tab);
    arena_free(&fs->a);
}

static size_t path_hash(const char *s)
{
    size_t h = 14695981039346656037u;
    for (; *s; s++)
        h = (h ^ (unsigned char)*s) * 1099511628211u;
    return h;
}

/* The slot of path in fs->tab: its file's, else the empty one it would take. */
static size_t tab_slot(const PqFiles *fs, const char *path)
{
    size_t i = path_hash(path) & (fs->tabcap - 1);
    while (fs->tab[i] && strcmp(fs->tab[i]->path, path))
        i = (i + 1) & (fs->tabcap - 1);
    return i;
}

PqFile *pq_file(PqFiles *fs, const char *path)
{
    PqFile *f;
    size_t i;
    if (fs->last && !strcmp(fs->last->path, path))
        return fs->last;
    if (fs->tabcap && (f = fs->tab[tab_slot(fs, path)]) != NULL)
        return fs->last = f;
    if (2 * (fs->v.len + 1) > fs->tabcap) {       /* grow at half full, and rehash */
        free(fs->tab);
        fs->tabcap = fs->tabcap ? 2 * fs->tabcap : 16;
        fs->tab = xcalloc(fs->tabcap, sizeof *fs->tab);
        for (i = 0; i < fs->v.len; i++)
            fs->tab[tab_slot(fs, fs->v.data[i]->path)] = fs->v.data[i];
    }
    f = xcalloc(1, sizeof *f);
    f->path = xstrdup(path);
    f->uri = path_to_uri(&fs->a, path);
    vec_push(&fs->v, f);
    fs->tab[tab_slot(fs, path)] = f;
    return fs->last = f;
}

/* The text the client has: the request's, an open document's, else the disk's.
 * The first two may differ from the disk's (open). */
static bool load(PqFiles *fs, PqFile *f)
{
    size_t n;
    if (f->loaded)
        return f->cur != NULL;
    f->loaded = true;
    if (fs->path && !strcmp(fs->path, f->path)) {
        f->cur = fs->text;
        f->curlen = fs->len;
        f->open = true;
    } else if (fs->doc_text && (f->own = fs->doc_text(f->path, &n)) != NULL) {
        f->cur = f->own;
        f->curlen = n;
        f->open = true;
    } else if ((f->own = read_file_nobom(f->path, &n, NULL)) != NULL) {
        f->cur = f->own;
        f->curlen = n;
    }
    return f->cur != NULL;
}

static uint64_t cur_hash(PqFile *f)
{
    if (!f->hashed) {
        f->curhash = cindex_hash(f->cur, f->curlen);
        f->hashed = true;
    }
    return f->curhash;
}

/* The disk's text (f loaded): for a file that is not open, cur itself; true if
 * it is there. */
static bool load_disk(PqFile *f)
{
    if (!f->disk.tried) {
        f->disk.tried = true;
        if (!f->open) {
            f->disk.text = f->cur;
            f->disk.len = f->curlen;
            f->disk.hash = cur_hash(f);
            f->disk.edit = (CIdxEdit){(uint32_t)f->curlen, (uint32_t)f->curlen,
                                      (uint32_t)f->curlen, true};
            f->disk.edit_done = true;
        } else if ((f->disk.own = read_file_nobom(f->path, &f->disk.len, NULL)) != NULL) {
            f->disk.text = f->disk.own;
            f->disk.hash = cindex_hash(f->disk.text, f->disk.len);
        }
    }
    return f->disk.text != NULL;
}

/* The edit from the source (a snapshot's buffer, else the disk) to f's client
 * text (loaded); NULL: the disk has no text of f. */
static const CIdxEdit *source_edit(PqFile *f, const SrcFile *src)
{
    if (src) {
        if (f->snap.sf != src) {
            f->snap.sf = src;
            cindex_text_edit(src->buf, src->size, f->cur, f->curlen, &f->snap.edit);
            /* a file not open is the disk's: a snapshot that read another text
             * of it is told at pq_free */
            f->moved |= !f->open && !f->snap.edit.same;
        }
        return &f->snap.edit;
    }
    if (!load_disk(f))
        return NULL;
    if (!f->disk.edit_done) {
        f->disk.edit_done = true;
        cindex_text_edit(f->disk.text, f->disk.len, f->cur, f->curlen, &f->disk.edit);
    }
    return &f->disk.edit;
}

bool pq_place(PqFiles *fs, PqFile *f, const SrcFile *from, uint32_t off, uint32_t len,
              bool end, uint32_t *out)
{
    const CIdxEdit *e;
    if (!load(fs, f) || (e = source_edit(f, from)) == NULL)
        return false;
    return cindex_edit_place(e, off, len, end, out);
}

bool pq_unplace(PqFiles *fs, PqFile *f, const SrcFile *to, uint32_t off, uint32_t len,
                bool end, uint32_t *out, bool *touch)
{
    const CIdxEdit *e;
    CIdxEdit back;
    if (touch)
        *touch = false;
    if (!load(fs, f))
        return false;
    if ((e = source_edit(f, to)) == NULL) {      /* no disk text: no records to meet */
        *out = off;
        return true;
    }
    /* cindex_text_edit treats its texts alike: the back edit is the forward one
     * turned round (the selftest's there-and-back pins it) */
    back = (CIdxEdit){e->pre, e->new_end, e->old_end, e->same};
    if (touch)
        *touch = !e->same && off >= e->pre && off <= e->new_end;
    return cindex_edit_place(&back, off, len, end, out);
}

bool pq_disk_is(PqFiles *fs, PqFile *f, uint64_t fhash)
{
    if (load(fs, f) && load_disk(f) && f->disk.hash == fhash)
        return true;
    fs->hint = true;
    return false;
}

bool pq_is_snapshot(PqFiles *fs, PqFile *f, const SrcFile *sf)
{
    return load(fs, f) && source_edit(f, sf)->same;
}

bool pq_hash(PqFiles *fs, PqFile *f, uint64_t *out)
{
    if (!load(fs, f))
        return false;
    *out = cur_hash(f);
    return true;
}

/* A record's place in f's client text: its text must be the disk's (10.3). */
static bool place_rec(PqFiles *fs, PqFile *f, uint64_t fhash, uint32_t off, uint32_t len,
                      bool end, uint32_t *out)
{
    return pq_disk_is(fs, f, fhash) && pq_place(fs, f, NULL, off, len, end, out);
}

void pq_linecol(PqFiles *fs, PqFile *f, size_t off, uint32_t *line, uint32_t *ch)
{
    *line = *ch = 0;
    if (!load(fs, f))
        return;
    if (!f->lines_built) {
        line_table_build(&f->lines, f->cur, f->curlen);
        f->lines_built = true;
    }
    line_table_pos(&f->lines, f->cur, f->curlen, off, fs->enc, line, ch);
}

bool pq_offset(PqFiles *fs, PqFile *f, uint32_t line, uint32_t ch, uint32_t *off)
{
    if (!load(fs, f))
        return false;
    *off = (uint32_t)pos_to_offset(f->cur, f->curlen, line, ch, fs->enc);
    return true;
}

void pq_pos(JsonWriter *w, PqFiles *fs, PqFile *f, size_t off)
{
    uint32_t line, ch;
    pq_linecol(fs, f, off, &line, &ch);
    json_begin_object(w);
    json_key(w, "line");
    json_int(w, line);
    json_key(w, "character");
    json_int(w, ch);
    json_end_object(w);
}

void pq_range(JsonWriter *w, PqFiles *fs, PqFile *f, size_t off, size_t len)
{
    json_begin_object(w);
    json_key(w, "start");
    pq_pos(w, fs, f, off);
    json_key(w, "end");
    pq_pos(w, fs, f, off + len);
    json_end_object(w);
}

void pq_location(JsonWriter *w, PqFiles *fs, PqFile *f, size_t off, size_t len)
{
    json_begin_object(w);
    json_key(w, "uri");
    json_str(w, f->uri);
    json_key(w, "range");
    pq_range(w, fs, f, off, len);
    json_end_object(w);
}

/* ---- locations ---------------------------------------------------------------- */

int pq_loc_cmp(const PqLoc *a, const PqLoc *b)
{
    int c = a->f == b->f ? 0 : strcmp(a->f->path, b->f->path);
    if (c)
        return c;
    if (a->off != b->off)
        return a->off < b->off ? -1 : 1;
    return a->len < b->len ? -1 : a->len > b->len;
}

int pq_loc_order(const PqLoc *a, const PqLoc *b)
{
    int c = pq_loc_cmp(a, b);
    return c ? c : a->seq < b->seq ? -1 : a->seq > b->seq;
}

static int loc_qsort(const void *a, const void *b)
{
    return pq_loc_order(a, b);
}

void pq_locs_sort(PqLocs *v)
{
    size_t i, k = 0;
    if (v->len > 1)
        sort_n(v->data, v->len, sizeof *v->data, loc_qsort);
    for (i = 0; i < v->len; i++)
        if (!k || pq_loc_cmp(&v->data[k - 1], &v->data[i]))
            v->data[k++] = v->data[i];
    v->len = k;
}

void pq_locs_write(JsonWriter *w, PqFiles *fs, const PqLocs *v)
{
    size_t i;
    for (i = 0; i < v->len; i++)
        pq_location(w, fs, v->data[i].f, v->data[i].off, v->data[i].len);
}

/* ---- keys ---------------------------------------------------------------------- */

int pq_key_cmp(const CIdxKey *a, const CIdxKey *b)
{
    int c = strcmp(a->name, b->name);
    if (c)
        return c;
    if (a->kind != b->kind)
        return a->kind < b->kind ? -1 : 1;
    if (a->linkage != b->linkage)
        return a->linkage < b->linkage ? -1 : 1;
    if ((c = strcmp(a->path, b->path)) != 0)
        return c;
    return a->off < b->off ? -1 : a->off > b->off;
}

static void key_copy(PqFiles *fs, CIdxKey *out, const char *name, uint8_t kind,
                     uint8_t linkage, const char *path, uint32_t off)
{
    out->name = arena_strdup(&fs->a, name);
    out->path = arena_strdup(&fs->a, path);
    out->kind = kind;
    out->linkage = linkage;
    out->off = off;
}

bool pq_key(PqFiles *fs, const CIndex *ix, uint32_t d, SrcMgr *snap, CIdxKey *out)
{
    CIdxKey k;
    PqFile *f;
    const SrcFile *sf;
    uint32_t len, cl, off;
    cindex_key(ix, d, &k);
    key_copy(fs, out, k.name, k.kind, k.linkage, k.path, k.off);
    if (!*k.path)
        return true;
    len = (uint32_t)strlen(k.name);
    f = pq_file(fs, k.path);
    sf = cindex_srcfile(snap, k.path);
    /* the unit's anchor, in the client's text, then in the disk's */
    if (!sf || !pq_place(fs, f, sf, k.off, len, false, &cl) ||
        !pq_unplace(fs, f, NULL, cl, len, false, &off, NULL))
        return false;
    out->off = off;
    return true;
}

/* kind, linkage, off (4 bytes, little-endian), name NUL, path NUL, in hex. */
const char *pq_key_hex(PqFiles *fs, const CIdxKey *k)
{
    static const char hex[] = "0123456789abcdef";
    size_t nn = strlen(k->name) + 1, np = strlen(k->path) + 1, n = 6 + nn + np, i;
    unsigned char *b = xmalloc(n);
    char *s = arena_alloc(&fs->a, 2 * n + 1);
    b[0] = k->kind;
    b[1] = k->linkage;
    for (i = 0; i < 4; i++)
        b[2 + i] = (unsigned char)(k->off >> (8 * i));
    memcpy(b + 6, k->name, nn);
    memcpy(b + 6 + nn, k->path, np);
    for (i = 0; i < n; i++) {
        s[2 * i] = hex[b[i] >> 4];
        s[2 * i + 1] = hex[b[i] & 15];
    }
    free(b);
    return s;
}

static int unhex(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

bool pq_key_parse(PqFiles *fs, const char *hex, CIdxKey *out)
{
    size_t n = strlen(hex) / 2, i, nn;
    unsigned char *b;
    uint32_t off = 0;
    bool ok = n > 7 && !(strlen(hex) & 1);
    if (!ok)
        return false;
    b = xmalloc(n + 1);
    for (i = 0; i < n && ok; i++) {
        int h = unhex(hex[2 * i]), l = unhex(hex[2 * i + 1]);
        ok = h >= 0 && l >= 0;
        b[i] = (unsigned char)(h * 16 + l);
    }
    b[n] = 0;
    ok = ok && !b[n - 1] && memchr(b + 6, 0, n - 6) != NULL;
    if (ok) {
        for (i = 0; i < 4; i++)
            off |= (uint32_t)b[2 + i] << (8 * i);
        nn = strlen((char *)b + 6);
        key_copy(fs, out, (char *)b + 6, b[0], b[1], (char *)b + 7 + nn, off);
        ok = n == 6 + nn + 1 + strlen(out->path) + 1;
    }
    free(b);
    return ok;
}

/* ---- the records' entries ------------------------------------------------------ */

/* What a query takes from the records is copied out under the index's read lock
 * (memory only: the lock is held for the scan and nothing else), and placed in the
 * client's text after it (pq_place reads files and may take the server's lock). */
typedef struct Raw {
    PqFile *f;
    uint64_t fhash;              /* of the text the record was built from */
    uint32_t off, len;
    uint8_t what;                /* PQ_REF, PQ_DECL or PQ_DEF */
    const char *why;             /* a use that cannot be renamed (cindex_rename_blocker) */
} Raw;
typedef VEC(Raw) Raws;

static uint32_t ref_len(const CRecRef *r, const CIdxKey *k)
{
    return r->len == 255 ? (uint32_t)strlen(k->name) : r->len;
}

/* Takes one entry of the budget; false (and the answer is cut) when it is spent. */
static bool take(PqFiles *fs)
{
    if (fs->budget) {
        fs->budget--;
        return true;
    }
    fs->truncated = true;
    return false;
}

static void block_note(PqFiles *fs, PqBlock *blk, const Raw *e, bool dropped)
{
    uint32_t at = e->off;
    if (dropped) {
        if (!blk->ndropped++) {
            blk->df = e->f;
            blk->doff = e->off;
        }
        return;
    }
    if (blk->why)
        return;
    place_rec(fs, e->f, e->fhash, e->off, e->len, false, &at);
    blk->f = e->f;
    blk->off = at;
    blk->why = e->why;
}

void pq_entries(PqFiles *fs, ProjIndex *pi, const CIdxKey *k, unsigned what, PqLocs *out,
                PqBlock *blk)
{
    PiHit *h;
    Raws raw = {0};
    size_t n, i;
    pi_rdlock(pi);
    n = pi_find(pi, k, &h);
    for (i = 0; i < n; i++) {
        const PiRec *rec = h[i].rec;
        const CRecView *v = &rec->map.v;
        PqFile *f = pq_file(fs, rec->path);
        uint32_t j;
        for (j = 0; (what & PQ_REF) && j < v->nrefs; j++) {
            const CRecRef *r = &v->refs[j];
            const char *why = blk ? cindex_rename_blocker(r->flags) : NULL;
            if (r->key != h[i].ki || (!why && (r->flags & CIX_MACRO_BODY)) || !take(fs))
                continue;
            vec_push(&raw, ((Raw){f, rec->fhash, r->off, ref_len(r, k), PQ_REF, why}));
        }
        for (j = 0; (what & (PQ_DECL | PQ_DEF)) && j < v->ndecls; j++) {
            const CRecDecl *d = &v->decls[j];
            unsigned w = d->role == CIX_DEF ? PQ_DEF : PQ_DECL;
            if (d->key != h[i].ki || !(what & w) || !take(fs))
                continue;
            vec_push(&raw, ((Raw){f, rec->fhash, d->off, d->len, (uint8_t)w, NULL}));
        }
    }
    pi_unlock(pi);
    free(h);
    for (i = 0; i < raw.len; i++) {
        const Raw *e = &raw.data[i];
        uint32_t off;
        if (e->why)
            block_note(fs, blk, e, false);
        else if (place_rec(fs, e->f, e->fhash, e->off, e->len, false, &off))
            vec_push(out, ((PqLoc){e->f, off, e->len, 1}));
        else if (blk)
            block_note(fs, blk, e, true);
    }
    vec_free(&raw);
}

/* A declaration of a key, as the records have it. */
typedef struct RawDecl {
    PqFile *f;
    uint64_t fhash;
    uint32_t off, len, ext_b, ext_e;
    bool def;
} RawDecl;
typedef VEC(RawDecl) RawDecls;

static void decls_raw(PqFiles *fs, const PiRec *rec, uint32_t ki, RawDecls *out)
{
    const CRecView *v = &rec->map.v;
    PqFile *f = pq_file(fs, rec->path);
    uint32_t j;
    for (j = 0; j < v->ndecls; j++) {
        const CRecDecl *d = &v->decls[j];
        if (d->key == ki)
            vec_push(out, ((RawDecl){f, rec->fhash, d->off, d->len, d->ext_begin, d->ext_end,
                                     d->role == CIX_DEF}));
    }
}

/* Sets sym's place from the declarations (its definition if there is one), unless
 * it has a definition already. */
static void sym_apply(PqFiles *fs, const RawDecl *d, size_t n, PqSym *sym)
{
    size_t i;
    for (i = 0; i < n; i++, d++) {
        uint32_t off, eb, ee;
        if (sym->f && (sym->def || !d->def))
            continue;
        if (!place_rec(fs, d->f, d->fhash, d->off, d->len, false, &off) ||
            !place_rec(fs, d->f, d->fhash, d->ext_b, 0, false, &eb) ||
            !place_rec(fs, d->f, d->fhash, d->ext_e, 0, true, &ee))
            continue;
        sym->f = d->f;
        sym->off = off;
        sym->len = d->len;
        sym->ext_b = eb < off ? eb : off;
        sym->ext_e = ee > off + d->len ? ee : off + d->len;
        sym->def = d->def;
    }
}

/* A call found in a record: the site, the other function, and where the records
 * declare it (decls[first, first + ndecl)). */
typedef struct RawCall {
    Raw site;
    PqSym other;
    size_t first, ndecl;
} RawCall;

void pq_calls(PqFiles *fs, ProjIndex *pi, const CIdxKey *k, bool incoming, PqCalls *out)
{
    PiHit *h;
    VEC(RawCall) calls = {0};
    RawDecls decls = {0};
    size_t n, i;
    pi_rdlock(pi);
    n = pi_find(pi, k, &h);
    for (i = 0; i < n; i++) {
        const PiRec *rec = h[i].rec;
        const CRecView *v = &rec->map.v;
        PqFile *f = pq_file(fs, rec->path);
        size_t *seen = xcalloc(v->nkeys + 1, sizeof *seen);   /* key: its decls' start + 1 */
        size_t *cnt = xcalloc(v->nkeys + 1, sizeof *cnt);
        uint32_t j;
        for (j = 0; j < v->ncalls; j++) {
            const CRecCall *c = &v->calls[j];
            uint32_t mine = incoming ? c->callee : c->caller;
            uint32_t oi = incoming ? c->caller : c->callee;
            const CRecKey *ok = &v->keys[oi];
            uint32_t len = c->len == 255 ? (uint32_t)strlen(incoming ? k->name
                                                             : v->strs + ok->name)
                                         : c->len;
            RawCall rc;
            if (mine != h[i].ki || !take(fs))
                continue;
            memset(&rc, 0, sizeof rc);
            rc.other.d = -1;
            key_copy(fs, &rc.other.key, v->strs + ok->name, ok->kind, ok->linkage,
                     v->strs + ok->path, ok->off);
            rc.site = (Raw){f, rec->fhash, c->off, len, 0, NULL};
            if (!seen[oi]) {                       /* the other's declarations: once a record */
                seen[oi] = decls.len + 1;
                decls_raw(fs, rec, oi, &decls);
                cnt[oi] = decls.len + 1 - seen[oi];
            }
            rc.first = seen[oi] - 1;
            rc.ndecl = cnt[oi];
            vec_push(&calls, rc);
        }
        free(seen);
        free(cnt);
    }
    pi_unlock(pi);
    free(h);
    for (i = 0; i < calls.len; i++) {
        RawCall *rc = &calls.data[i];
        PqCall pc;
        uint32_t off;
        if (!place_rec(fs, rc->site.f, rc->site.fhash, rc->site.off, rc->site.len, false,
                       &off))
            continue;
        memset(&pc, 0, sizeof pc);
        pc.other = rc->other;
        pc.site = (PqLoc){rc->site.f, off, rc->site.len, 1};
        sym_apply(fs, decls.data + rc->first, rc->ndecl, &pc.other);
        vec_push(out, pc);
    }
    vec_free(&calls);
    vec_free(&decls);
}

void pq_sym(PqFiles *fs, ProjIndex *pi, PqSym *sym)
{
    PiHit *h;
    RawDecls decls = {0};
    size_t n, i;
    pi_rdlock(pi);
    n = pi_find(pi, &sym->key, &h);
    for (i = 0; i < n; i++)
        decls_raw(fs, h[i].rec, h[i].ki, &decls);
    pi_unlock(pi);
    free(h);
    sym_apply(fs, decls.data, decls.len, sym);
    vec_free(&decls);
}

/* ---- rename: what the records say against it ------------------------------------ */

typedef struct Mine {
    const char *path;
    uint64_t fhash;
    uint32_t off;
} Mine;

static int mine_cmp(const void *pa, const void *pb)
{
    const Mine *a = pa, *b = pb;
    int c = strcmp(a->path, b->path);
    if (c)
        return c;
    if (a->fhash != b->fhash)
        return a->fhash < b->fhash ? -1 : 1;
    return a->off < b->off ? -1 : a->off > b->off;
}

bool pq_has(ProjIndex *pi, const CIdxKey *k, bool def)
{
    PiHit *h;
    size_t n, i;
    bool any = false;
    pi_rdlock(pi);
    n = pi_find(pi, k, &h);
    for (i = 0; i < n && !any; i++) {
        const CRecView *v = &h[i].rec->map.v;
        uint32_t j;
        if (!def)
            any = true;
        for (j = 0; def && j < v->ndecls; j++)
            if (v->decls[j].key == h[i].ki && v->decls[j].role == CIX_DEF)
                any = true;
    }
    pi_unlock(pi);
    free(h);
    return any;
}

/* Mine sorted by mine_cmp is sorted by text (path, hash) first: this finds one. */
static int text_cmp(const void *pa, const void *pb)
{
    const Mine *a = pa, *b = pb;
    int c = strcmp(a->path, b->path);
    return c ? c : a->fhash < b->fhash ? -1 : a->fhash > b->fhash;
}

bool pq_ambiguous(PqFiles *fs, ProjIndex *pi, const CIdxKey *k, PqBlock *blk)
{
    PiHit *h;
    VEC(Mine) mine = {0};
    size_t n, i, r, nr;
    bool amb = false;
    Raw hit = {0};
    pi_rdlock(pi);
    n = pi_find(pi, k, &h);
    for (i = 0; i < n; i++) {
        const CRecView *v = &h[i].rec->map.v;
        uint32_t j;
        for (j = 0; j < v->nrefs; j++)       /* uses at an invocation share its place */
            if (v->refs[j].key == h[i].ki && !(v->refs[j].flags & CIX_AT_EXPANSION))
                vec_push(&mine, ((Mine){h[i].rec->path, h[i].rec->fhash, v->refs[j].off}));
        for (j = 0; j < v->ndecls; j++)
            if (v->decls[j].key == h[i].ki)
                vec_push(&mine, ((Mine){h[i].rec->path, h[i].rec->fhash, v->decls[j].off}));
    }
    if (mine.len > 1)
        sort_n(mine.data, mine.len, sizeof *mine.data, mine_cmp);
    nr = pi_nrecs(pi);
    for (r = 0; r < nr && !amb && mine.len; r++) {
        const PiRec *rec = pi_rec(pi, r);
        const CRecView *v = &rec->map.v;
        Mine probe = {rec->path, rec->fhash, 0};
        bool own = false;
        uint32_t j;
        size_t q;
        if (!bsearch(&probe, mine.data, mine.len, sizeof *mine.data, text_cmp))
            continue;                       /* not the text of a file we have a place in */
        for (q = 0; q < n; q++)
            own |= h[q].rec == rec;
        for (j = 0; j < v->nrefs + v->ndecls && !amb; j++) {
            bool isref = j < v->nrefs;
            uint32_t key = isref ? v->refs[j].key : v->decls[j - v->nrefs].key;
            Mine m = {rec->path, rec->fhash, isref ? v->refs[j].off : v->decls[j - v->nrefs].off};
            if (isref && (v->refs[j].flags & CIX_AT_EXPANSION))
                continue;
            for (q = 0; own && q < n; q++)  /* our own key in a record that has it */
                if (h[q].rec == rec && h[q].ki == key)
                    break;
            if ((own && q < n) || !bsearch(&m, mine.data, mine.len, sizeof *mine.data, mine_cmp))
                continue;
            amb = true;
            hit = (Raw){pq_file(fs, rec->path), rec->fhash, m.off, 1, 0, NULL};
        }
    }
    pi_unlock(pi);
    vec_free(&mine);
    free(h);
    if (amb && blk) {                       /* placed outside the lock */
        uint32_t at = hit.off;
        place_rec(fs, hit.f, hit.fhash, hit.off, 1, false, &at);
        blk->f = hit.f;
        blk->off = at;
    }
    return amb;
}

void pq_where(PqFiles *fs, PqFile *f, uint32_t off, char *buf, size_t bufsz)
{
    uint32_t line, ch;
    pq_linecol(fs, f, off, &line, &ch);          /* as the client counts them, 1-based */
    snprintf(buf, bufsz, "%s:%u:%u", f->path, line + 1, ch + 1);
}

bool pq_current(PqFiles *fs, PqFile *f, long long *version)
{
    uint64_t live;
    char *disk;
    size_t n;
    bool same;
    if (!load(fs, f))
        return false;
    if (lsp_doc_state(f->path, version, &live))
        return live == cur_hash(f);
    *version = -2;                      /* not open: the disk's */
    disk = read_file_nobom(f->path, &n, NULL);
    same = disk && cindex_hash(disk, n) == cur_hash(f);
    free(disk);
    return same;
}

/* ---- selftest ------------------------------------------------------------------ */

static const char *stub_text;            /* the open document's text, or NULL */

static char *stub_doc(const char *path, size_t *n)
{
    (void)path;
    if (!stub_text)
        return NULL;
    *n = strlen(stub_text);
    return xstrdup(stub_text);
}

static int st_fail(const char *what, const char *a, const char *b, long x, long got)
{
    fprintf(stderr, "pqmap: %s: \"%s\" -> \"%s\" at %ld: got %ld\n", what, a, b, x, got);
    return 1;
}

int pq_selftest(void)
{
    static const struct { const char *a, *b; uint32_t pre, oe, ne; } rows[] = {
        {"ab cd ef", "ab cd XY ef", 6, 6, 9},         /* pure insertion */
        {"ab cd XY ef", "ab cd ef", 6, 9, 6},         /* deletion */
        {"int x = 1;", "int x = 22;", 8, 9, 10},      /* replacement */
        {"aa = bbbb + c;", "aa = d + c;", 5, 9, 6},
        {"xy", "// c\nxy", 0, 0, 5},                  /* pure insertion at 0 */
        {"xy;", "xy;z;", 3, 3, 5},                    /* ... and at the end */
        {"abc", "abc", 3, 3, 3},                      /* identical */
        {"foo(x);", "foobar(x);", 0, 3, 6},           /* an identifier grown across it */
    };
    const char *nofile = "/nonexistent/pqmap";
    size_t r;
    PqFiles fs;
    PqFile *f;
    uint32_t o, o2;
    bool ok, touch;
    char tmp[] = "/tmp/pqmapXXXXXX";
    int fd;

    /* (a) clear of [pre, max(old_end, new_end)]: there and back is the identity */
    for (r = 0; r < sizeof rows / sizeof rows[0]; r++) {
        const char *a = rows[r].a, *b = rows[r].b;
        uint32_t na = (uint32_t)strlen(a), pre = rows[r].pre, oe = rows[r].oe, ne = rows[r].ne;
        uint32_t m = oe > ne ? oe : ne, x, len;
        SrcFile sf;
        CIdxEdit e;
        cindex_text_edit(a, na, b, strlen(b), &e);
        if (e.pre != pre || e.old_end != oe || e.new_end != ne)
            return st_fail("edit", a, b, pre, e.pre * 10000L + e.old_end * 100 + e.new_end);
        memset(&sf, 0, sizeof sf);
        sf.buf = a;
        sf.size = na;
        stub_text = b;
        pq_init(&fs, stub_doc, ENC_UTF8, NULL, NULL, 0);
        f = pq_file(&fs, nofile);
        for (len = 0; len <= 2; len++)
            for (x = 0; x + len <= na; x++) {
                if (!(x + len < pre || x > m))
                    continue;
                if (!pq_place(&fs, f, &sf, x, len, false, &o) ||
                    !pq_unplace(&fs, f, &sf, o, len, false, &o2, NULL) || o2 != x) {
                    pq_free(&fs);
                    return st_fail(len ? "range there and back" : "point there and back", a, b,
                                   x, o2);
                }
            }
        pq_free(&fs);
    }

    /* (b) the boundaries */
    {
        SrcFile sf;
        memset(&sf, 0, sizeof sf);
#define ST_ROW(k)                                                                         \
        (sf.buf = rows[k].a, sf.size = strlen(rows[k].a), stub_text = rows[k].b,           \
         pq_init(&fs, stub_doc, ENC_UTF8, NULL, NULL, 0), f = pq_file(&fs, nofile))
#define ST_CHECK(cond, what, x, got)                                                      \
        do {                                                                               \
            if (!(cond)) {                                                                 \
                pq_free(&fs);                                                              \
                return st_fail(what, sf.buf, stub_text, x, got);                           \
            }                                                                              \
        } while (0)
        ST_ROW(3);                                   /* (5, 9, 6) */
        ST_CHECK(pq_place(&fs, f, &sf, 3, 2, false, &o) && o == 3, "range ending at pre", 3, o);
        ST_CHECK(!pq_place(&fs, f, &sf, 4, 2, false, &o), "range ending at pre + 1", 4, o);
        ST_CHECK(pq_place(&fs, f, &sf, 9, 1, false, &o) && o == 6, "range at old_end", 9, o);
        ST_CHECK(!pq_place(&fs, f, &sf, 8, 1, false, &o), "range at old_end - 1", 8, o);
        ST_CHECK(!pq_place(&fs, f, &sf, 4, 6, false, &o) && o == 5, "range over the span", 4, o);
        ST_CHECK(pq_place(&fs, f, &sf, 5, 0, false, &o) && o == 5, "point at pre", 5, o);
        ST_CHECK(pq_place(&fs, f, &sf, 9, 0, false, &o) && o == 6, "point at old_end", 9, o);
        ok = pq_place(&fs, f, &sf, 6, 0, false, &o);
        ST_CHECK(!ok && o == 5, "point at pre + 1", 6, o);
        ok = pq_unplace(&fs, f, &sf, 5, 0, false, &o, &touch);
        ST_CHECK(ok && touch, "touch at pre", 5, touch);
        pq_unplace(&fs, f, &sf, 6, 0, false, &o, &touch);
        ST_CHECK(touch, "touch at new_end", 6, touch);
        pq_unplace(&fs, f, &sf, 4, 0, false, &o, &touch);
        ST_CHECK(!touch, "touch at pre - 1", 4, touch);
        pq_unplace(&fs, f, &sf, 7, 0, false, &o, &touch);
        ST_CHECK(!touch, "touch at new_end + 1", 7, touch);
        pq_free(&fs);

        ST_ROW(0);                                   /* (6, 6, 9): pure insertion */
        ST_CHECK(pq_place(&fs, f, &sf, 6, 0, false, &o) && o == 9, "point at an insertion", 6, o);
        ST_CHECK(pq_place(&fs, f, &sf, 6, 0, true, &o2) && o2 == 6, "end at an insertion", 6, o2);
        if (o2 < o)
            o2 = o;
        ST_CHECK(o2 >= o, "extent [pre, pre) clamped", 6, o2);
        ST_CHECK(pq_place(&fs, f, &sf, 6, 2, false, &o) && o == 9, "range at an insertion", 6, o);
        pq_unplace(&fs, f, &sf, 6, 0, false, &o, &touch);
        ST_CHECK(touch, "touch at pre", 6, touch);
        pq_unplace(&fs, f, &sf, 9, 0, false, &o, &touch);
        ST_CHECK(touch, "touch at new_end", 9, touch);
        pq_unplace(&fs, f, &sf, 5, 0, false, &o, &touch);
        ST_CHECK(!touch, "touch at pre - 1", 5, touch);
        pq_unplace(&fs, f, &sf, 10, 0, false, &o, &touch);
        ST_CHECK(!touch, "touch at new_end + 1", 10, touch);
        pq_free(&fs);

        ST_ROW(1);                                   /* (6, 9, 6): deletion */
        ST_CHECK(pq_place(&fs, f, &sf, 6, 0, false, &o) && o == 6, "point at a deletion", 6, o);
        ST_CHECK(pq_unplace(&fs, f, &sf, 6, 0, false, &o, NULL) && o == 9,
                 "unplaced at a deletion", 6, o);
        pq_free(&fs);

        ST_ROW(6);                                   /* identical */
        pq_unplace(&fs, f, &sf, 3, 0, false, &o, &touch);
        ST_CHECK(!touch, "touch in identical texts", 3, touch);
        pq_free(&fs);

        /* (f) two buffers of one path, named alternately */
        {
            SrcFile s2;
            memset(&s2, 0, sizeof s2);
            s2.buf = "ab cd ZZZZ ef";
            s2.size = strlen(s2.buf);
            ST_ROW(0);
            ST_CHECK(pq_place(&fs, f, &sf, 7, 0, false, &o) && o == 10, "first buffer", 7, o);
            ST_CHECK(pq_place(&fs, f, &s2, 11, 0, false, &o) && o == 9, "second buffer", 11, o);
            ST_CHECK(pq_place(&fs, f, &sf, 7, 0, false, &o) && o == 10, "first again", 7, o);
            ST_CHECK(pq_place(&fs, f, &s2, 12, 0, false, &o) && o == 10, "second again", 12, o);
            pq_free(&fs);
        }

        /* (c) no client text */
        stub_text = NULL;
        pq_init(&fs, stub_doc, ENC_UTF8, NULL, NULL, 0);
        f = pq_file(&fs, nofile);
        ST_CHECK(!pq_place(&fs, f, &sf, 1, 0, false, &o), "place with no client text", 1, o);
        ST_CHECK(!pq_unplace(&fs, f, &sf, 1, 0, false, &o, NULL), "unplace with no client text",
                 1, o);
        pq_free(&fs);

        /* (d) an open document with no disk file */
        stub_text = "abc";
        pq_init(&fs, stub_doc, ENC_UTF8, NULL, NULL, 0);
        f = pq_file(&fs, nofile);
        ST_CHECK(pq_unplace(&fs, f, NULL, 1, 1, false, &o, NULL) && o == 1, "to no disk", 1, o);
        ST_CHECK(!pq_place(&fs, f, NULL, 1, 1, false, &o), "from no disk", 1, o);
        pq_free(&fs);
#undef ST_ROW
#undef ST_CHECK
    }

    /* (e) the disk's hash only, open or not */
    if ((fd = mkstemp(tmp)) < 0 || write(fd, "int a;\n", 7) != 7) {
        fprintf(stderr, "pqmap: cannot write %s\n", tmp);
        return 1;
    }
    close(fd);
    for (r = 0; r < 2; r++) {
        uint64_t hd = cindex_hash("int a;\n", 7), ho = cindex_hash("int b;\n", 7);
        stub_text = r ? "int b;\n" : NULL;
        pq_init(&fs, stub_doc, ENC_UTF8, NULL, NULL, 0);
        f = pq_file(&fs, tmp);
        ok = pq_disk_is(&fs, f, hd) && !fs.hint && !pq_disk_is(&fs, f, ho) && fs.hint;
        ok = ok && pq_place(&fs, f, NULL, 0, 3, false, &o) && o == 0;
        pq_free(&fs);
        if (!ok) {
            unlink(tmp);
            return st_fail(r ? "disk hash, open" : "disk hash", "int a;", stub_text ? stub_text : "",
                           0, ok);
        }
    }
    unlink(tmp);
    return 0;
}
