import os
T = os.path.expanduser('~/g2r4/v/src/c/')
def sub(fn, old, new):
    s = open(T + fn).read(); assert s.count(old) == 1, (fn, old[:60], s.count(old)); open(T + fn, 'w').write(s.replace(old, new))
sub('prove_int.h', 'int g4(int c);', 'int g4(int c);\nvoid g4log(Ctx *x, uint32_t n, const char *tag);')
sub('prove_state.c', 'int g4(int c) {', '''void g4log(Ctx *x, uint32_t n, const char *tag)
{
    SrcFile *f;
    uint32_t line = 0, col = 0;
    const char *fn;
    if (!g4('L'))
        return;
    fn = x->L->e->fsym ? cident(x->c, csym(x->c, x->L->e->fsym)->name) : "?";
    f = n == TN ? NULL : srcmgr_file_of(x->c->sm, nd(x->L, n)->loc);
    if (f)
        srcmgr_linecol(f, nd(x->L, n)->loc, &line, &col);
    fprintf(stderr, "G4LOG %s %s:%u %s\n", fn, f ? f->name : "?", line, tag);
}

int g4(int c) {''')
# (a) site
sub('prove_vc.c', '''    if (g4('a') && (t->op == TO_FIELD || t->op == TO_DEREF) && is_ptr(x->c, t->ty) && (v.k == V_PTR || v.k == V_BV))
        return v;''', '''    if (g4('a') && (t->op == TO_FIELD || t->op == TO_DEREF) && is_ptr(x->c, t->ty) && (v.k == V_PTR || v.k == V_BV)) {
        if (g4('L')) {
            char tag[96];
            const char *shape = "other";
            if (t->op == TO_FIELD) {
                uint32_t d, off;
                const char *why;
                TypeId pt = pointee(x->c, t->ty);
                shape = "field";
                if (field_chain(x, lv, &d, &off, &why) && type_is_record(&x->c->tt, pt) && type_is_record(&x->c->tt, nd(x->L, d)->ty) &&
                    type_record(&x->c->tt, pt)->ty == type_record(&x->c->tt, nd(x->L, d)->ty)->ty)
                    shape = "field-selflink";
            } else {
                uint32_t a = kid(x->L, lv, 0);
                while (nd(x->L, a)->op == TO_CAST)
                    a = kid(x->L, a, 0);
                if (nd(x->L, a)->op == TO_PTRADD)
                    shape = nd(x->L, kid(x->L, a, 1))->op == TO_CONST ? "deref-constidx" : "deref-varidx";
                else if (nd(x->L, a)->op == TO_LOAD)
                    shape = "deref-outparam";
            }
            snprintf(tag, sizeof tag, "store:%s:%s", shape, v.k == V_BV ? "null" : "ptr");
            g4log(x, n, tag);
        }
        return v;
    }''')
sub('prove_vc.c', '''        if ((g4('c') && v.k == V_BV) ||''', '''        if (g4('c') && v.k == V_BV)
            g4log(x, n, t->op == TO_REG ? "nullwrite:reg" : "nullwrite:local");
        if ((g4('c') && v.k == V_BV) ||''')
sub('prove_scan.c', '''    if (g4('b') && is_ptr(x->c, pt)) {
        bool ok;''', '''    if (g4('b') && is_ptr(x->c, pt)) {
        bool ok;
        g4log(x, TN, parent == PAR_PARAM ? "pp:param" : parent >= 0 ? "pp:field" : "pp:other");''')
print("patched3")
