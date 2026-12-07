/* prove_memo.c - the prover's memo of failed queries (see prove_memo.h). */
#include "prove_memo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hash.h"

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

char *pm_get(const char *dir, const char *key)
{
    char *p = pm_path(dir, key), *t, *v = NULL;
    size_t len = 0, k = strlen(key);
    t = read_file(p, &len);
    if (t && len > k && t[k] == 0 && memcmp(t, key, k) == 0 && !memchr(t + k + 1, 0, len - k - 1)) {
        v = xmalloc(len - k);
        memcpy(v, t + k + 1, len - k - 1);
        v[len - k - 1] = 0;
    }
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
