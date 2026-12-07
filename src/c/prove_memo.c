/* prove_memo.c - the prover's memo: the run's answers in memory, failed queries on disk (see prove_memo.h). */
#include "prove_memo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hash.h"
#include "thread.h"

#ifdef PM_POSIX
#include <sys/stat.h>
#include <unistd.h>
#endif

char *pm_dir(void)
{
    const char *e = getenv("CEREAL_PROVE_MEMO"), *xdg = getenv("XDG_CACHE_HOME"), *home = getenv("HOME");
    StrBuf sb = {0};
    if (e) return *e ? xstrdup(e) : NULL;
    if (xdg && *xdg) sb_printf(&sb, "%s/cereal/prove-memo", xdg);
    else if (home && *home) sb_printf(&sb, "%s/.cache/cereal/prove-memo", home);
    else return NULL;
    sb_cstr(&sb);
    return sb.data;
}

char *pm_path(const char *dir, const char *key)
{
    StrBuf sb = {0};
    sb_printf(&sb, "%s/%016llx", dir, (unsigned long long)hash64_str(key, 0));
    sb_cstr(&sb);
    return sb.data;
}

#ifdef PM_POSIX

/* The run's tier: every answer this process's solvers gave, keyed on the whole key, shared by the run's threads (main.c's TU
 * pool) and never freed.  An open-addressed table of "key, NUL, value" strings, at most half full. */
typedef struct { uint64_t h; size_t kn; char *kv; } MemEnt;
static struct { MemEnt *e; size_t cap, n; } mem;
static Mutex mem_lock = PTHREAD_MUTEX_INITIALIZER;

static MemEnt *mem_slot(uint64_t h, const char *key, size_t kn)    /* key's entry, or the empty slot it would take */
{
    size_t i = (size_t)h & (mem.cap - 1);
    while (mem.e[i].kv && !(mem.e[i].h == h && mem.e[i].kn == kn && memcmp(mem.e[i].kv, key, kn) == 0)) i = (i + 1) & (mem.cap - 1);
    return &mem.e[i];
}

static char *mem_get(const char *key)
{
    size_t kn = strlen(key);
    uint64_t h = hash64(key, kn, 0);
    char *v = NULL;
    mutex_lock(&mem_lock);
    if (mem.cap) {
        MemEnt *e = mem_slot(h, key, kn);
        if (e->kv) v = xstrdup(e->kv + kn + 1);
    }
    mutex_unlock(&mem_lock);
    return v;
}

static void mem_put(const char *key, const char *val)
{
    size_t kn = strlen(key), vn = strlen(val), i;
    uint64_t h = hash64(key, kn, 0);
    char *kv = xmalloc(kn + vn + 2);
    MemEnt *e;
    memcpy(kv, key, kn + 1);
    memcpy(kv + kn + 1, val, vn + 1);
    mutex_lock(&mem_lock);
    if (2 * (mem.n + 1) > mem.cap) {
        MemEnt *old = mem.e;
        size_t ocap = mem.cap;
        mem.cap = ocap ? 2 * ocap : 64;
        mem.e = xcalloc(mem.cap, sizeof *mem.e);
        for (i = 0; i < ocap; i++)
            if (old[i].kv) *mem_slot(old[i].h, old[i].kv, old[i].kn) = old[i];
        free(old);
    }
    e = mem_slot(h, key, kn);
    if (e->kv) free(e->kv);
    else mem.n++;
    e->h = h;
    e->kn = kn;
    e->kv = kv;
    mutex_unlock(&mem_lock);
}

#else
static char *mem_get(const char *key) { (void)key; return NULL; }
#endif

char *pm_get(const char *dir, const char *key)
{
    char *p, *t, *v = mem_get(key);
    size_t len = 0, k = strlen(key);
    if (v) return v;
    p = pm_path(dir, key);
    t = read_file(p, &len);
    if (t && len > k && t[k] == 0 && memcmp(t, key, k) == 0 && !memchr(t + k + 1, 0, len - k - 1)) {
        v = xmalloc(len - k);
        memcpy(v, t + k + 1, len - k - 1);
        v[len - k - 1] = 0;
    }
    /* a proof is only ever this process's own: whatever wrote `unsat` to the directory, it is not believed */
    if (v && !strcmp(v, "unsat")) { free(v); v = NULL; }
    free(t);
    free(p);
    return v;
}

#ifdef PM_POSIX

char *pm_solver_id(const char *cmd)
{
    size_t n = strcspn(cmd, " \t");
    const char *path = getenv("PATH"), *q;
    StrBuf p = {0}, id = {0};
    struct stat st;
    bool found = false;
    if (memchr(cmd, '/', n)) {
        sb_putn(&p, cmd, n);
        found = stat(sb_cstr(&p), &st) == 0 && S_ISREG(st.st_mode);
    }
    else
        for (q = path; q && !found; q = strchr(q, ':') ? strchr(q, ':') + 1 : NULL) {
            size_t m = strcspn(q, ":");
            p.len = 0;
            if (m) sb_putn(&p, q, m); else sb_puts(&p, ".");
            sb_puts(&p, "/");
            sb_putn(&p, cmd, n);
            found = stat(sb_cstr(&p), &st) == 0 && S_ISREG(st.st_mode) && access(sb_cstr(&p), X_OK) == 0;
        }
    if (found)
        sb_printf(&id, "%s\n%s %llu %llu %lld %lld", cmd, sb_cstr(&p), (unsigned long long)st.st_dev,
                  (unsigned long long)st.st_ino, (long long)st.st_size, (long long)st.st_mtime);
    sb_free(&p);
    if (!found) return NULL;
    sb_cstr(&id);
    return id.data;
}

/* dir and its parents, user-private */
static void mkdirs(const char *dir)
{
    char *d = xstrdup(dir), *s;
    for (s = d + 1; *s; s++)
        if (*s == '/') { *s = 0; mkdir(d, 0700); *s = '/'; }
    mkdir(d, 0700);
    free(d);
}

void pm_put(const char *dir, const char *key, const char *val)
{
    char *p = pm_path(dir, key);
    StrBuf tmp = {0};
    FILE *f = NULL;
    size_t len = strlen(key) + 1, vn = strlen(val);
    int fd;
    mem_put(key, val);
    if (!strcmp(val, "unsat")) { free(p); return; }    /* a proof stays in the run's tier: never on disk */
    mkdirs(dir);
    /* a name of its own (mkstemp): two threads of one process writing the same key must not share a temporary file, or
     * one's truncation lands in the other's renamed entry and a reader takes the prefix */
    sb_printf(&tmp, "%s.XXXXXX", p);
    sb_cstr(&tmp);
    fd = mkstemp(tmp.data);
    if (fd >= 0 && !(f = fdopen(fd, "wb"))) { close(fd); remove(sb_cstr(&tmp)); }
    if (f) {
        bool ok = fwrite(key, 1, len, f) == len && fwrite(val, 1, vn, f) == vn;
        ok = fclose(f) == 0 && ok;
        if (!ok || rename(sb_cstr(&tmp), p) != 0) remove(sb_cstr(&tmp));
    }
    sb_free(&tmp);
    free(p);
}

#else

char *pm_solver_id(const char *cmd) { (void)cmd; return NULL; }
void pm_put(const char *dir, const char *key, const char *val) { (void)dir; (void)key; (void)val; }

#endif
