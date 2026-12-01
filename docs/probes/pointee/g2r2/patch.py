import os,re
T=os.path.expanduser('~/g2r2/tree/src/c/')
def sub(fn,old,new,count=1):
    s=open(T+fn).read()
    assert s.count(old)==count,(fn,old[:40],s.count(old))
    s=s.replace(old,new); open(T+fn,'w').write(s)
# prove_int.h globals
sub('prove_int.h','#define RLIMIT 100000000UL','#define RLIMIT 100000000UL\nextern uint32_t g_ploc[4096]; extern int g_nploc; extern int g_v;')
# state
sub('prove_state.c','static void scan_nodes(Ctx *x, const U32Vec *decl)\n{','uint32_t g_ploc[4096]; int g_nploc; int g_v = -1;\nstatic void scan_nodes(Ctx *x, const U32Vec *decl)\n{\n    if (g_v < 0) { const char *e = getenv("G2V"); g_v = e ? atoi(e) : 0; }\n    if (!x->pool) g_nploc = 0;')
sub('prove_state.c','    U32Vec unbound = {0};','    U32Vec unbound = {0}, unty = {0};')
sub('prove_state.c','            bind_local(x, (uint32_t)i);\n            continue;','            bind_local(x, (uint32_t)i);\n            if (g_nploc < 4096) g_ploc[g_nploc++] = t->sym;\n            continue;')
sub('prove_state.c','                vec_push(&unbound, sym);\n                continue;','                vec_push(&unbound, sym);\n                vec_push(&unty, (uint32_t)t->ty);\n                if (g_nploc < 4096) g_ploc[g_nploc++] = sym;\n                continue;')
sub('prove_state.c','''        if (alloc_of_sym(x, unbound.data[j]) < 0)
            note(x, "the pointer local %s", cident(c, csym(c, unbound.data[j])->name));''','''        if (alloc_of_sym(x, unbound.data[j]) < 0) {
            if (g_v >= 1)
                make_alloc(x, unbound.data[j], pointee(c, (TypeId)unty.data[j]), PAR_PARAM, 0, 0, cident(c, csym(c, unbound.data[j])->name));
            else
                note(x, "the pointer local %s", cident(c, csym(c, unbound.data[j])->name));
        }''')
sub('prove_state.c','    vec_free(&unbound);\n}','    vec_free(&unbound);\n    vec_free(&unty);\n}')
# vc
sub('prove_vc.c','''    Val v = bv(x, ev(x, s, kid(x->L, n, 1)));
    if (x->inspec)
        return unsup(x, "an assignment in a spec");''','''    Val v;
    {
        Val raw = ev(x, s, kid(x->L, n, 1));
        if (g_v >= 1 && !x->inspec && t->op == TO_SYM && alloc_of_sym(x, t->sym) >= 0 && (g_v < 2 || x->cur == 0)) {
            int k, isl = 0;
            for (k = 0; k < g_nploc; k++) isl |= g_ploc[k] == t->sym;
            if (isl && (raw.k == V_PTR || raw.k == V_BV))
                return raw;
        }
        v = bv(x, raw);
    }
    if (x->inspec)
        return unsup(x, "an assignment in a spec");''')
sub('prove_run.c','            if (al >= 0 && (v.k != V_PTR','            if (g_v < 1 && al >= 0 && (v.k != V_PTR')
