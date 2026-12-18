import sys
root = sys.argv[1]
def sub(path, old, new, cnt=1):
    s = open(path).read()
    assert s.count(old) == cnt, (path, old, s.count(old))
    s = s.replace(old, new)
    open(path, "w").write(s)

vc = root + "/src/c/prove_vc.c"
run = root + "/src/c/prove_run.c"
# global fn name
sub(run, "void prove_func(Cfg *L, const uint32_t *ord, FILE *out)\n{",
    "const char *g_prove_fn;\nvoid prove_func(Cfg *L, const uint32_t *ord, FILE *out)\n{")
sub(run, "    memset(&x, 0, sizeof x);\n    x.L = L;\n    x.assume = 1;",
    "    g_prove_fn = fn;\n    memset(&x, 0, sizeof x);\n    x.L = L;\n    x.assume = 1;")
sub(vc, '#include "c/prove_int.h"', '#include "c/prove_int.h"\nextern const char *g_prove_fn;\n#define TR(k) fprintf(stderr, "TRACE %s %s\\n", g_prove_fn, k)')
# cell_read
sub(vc, """        if (seq_pois(x, n, c, s->loc[c]) != s->loc[c])
            unsup(x, "a pointer read after the function may have re-pointed it");
        return;""", """        if (seq_pois(x, n, c, s->loc[c]) != s->loc[c]) {
            TR("RD_REFUSE_present_seq");
            unsup(x, "a pointer read after the function may have re-pointed it");
        }
        return;""")
sub(vc, """    if (!cell_remakable(x, c) || seq_pois(x, n, c, 1) != 1)        /* a sibling may store it (an initialiser's elements): as above */
        unsup(x, "a pointer read after the function may have re-pointed it");
    for (i = 0; i < x->al.len; i++)
        if (path_cell(x, (int)i) == c)
            obj_remake""", """    if (!cell_remakable(x, c) || seq_pois(x, n, c, 1) != 1) {       /* a sibling may store it (an initialiser's elements): as above */
        size_t q;
        int named = 0, noslot = 0;
        for (q = 0; q < x->al.len; q++)
            if (path_cell(x, (int)q) == c) {
                if (obj_slot(x, (int)q, 0) < 0) noslot = 1;
                else if (path_named(x, (int)q)) named = 1;
            }
        TR(named ? "RD_REFUSE_stale_named" : noslot ? "RD_REFUSE_stale_noslot" : "RD_REFUSE_stale_seq");
        unsup(x, "a pointer read after the function may have re-pointed it");
    }
    TR("RD_REMAKE");
    for (i = 0; i < x->al.len; i++)
        if (path_cell(x, (int)i) == c)
            obj_remake""")
# store
sub(vc, """        if (!dead)
            s->loc[k] = 0;
        return v;
    }
    ad = aaddr""", """        {
            int pa = path_at(x, p.al, off);
            if (v.k != V_PTR) TR("CSTORE_NONPTR");
            else if (pa >= 0 && v.al == pa) TR(is_const0(x, v.t) ? "CSTORE_SELF0" : "CSTORE_SELF_ADV");
            else TR("CSTORE_OTHER");
        }
        if (!dead)
            s->loc[k] = 0;
        return v;
    }
    ad = aaddr""")
