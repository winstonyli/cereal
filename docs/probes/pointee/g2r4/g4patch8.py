# patch 8: with flag i, a struct or array local's initialiser refuses when an element is a pointer that is not a constant, or is itself
# record- or array-valued (wider than the planned rule, which asks that its type hold a pointer): an upper bound on what W6 costs.
import os
T = os.path.expanduser('~/g2r4/v/src/c/')
def sub(fn, old, new):
    s = open(T + fn).read(); assert s.count(old) == 1, (fn, old[:60], s.count(old)); open(T + fn, 'w').write(s.replace(old, new))
sub('prove_run.c', '''        if (g4('L') && nd(L, k)->op == TO_ELEM && is_ptr(x->c, nd(L, v)->ty)) {''', '''        if (g4('i')) {
            uint32_t cv = v;
            while (nd(L, cv)->op == TO_CAST)
                cv = kid(L, cv, 0);
            if (is_ptr(x->c, nd(L, v)->ty) ? nd(L, cv)->op != TO_CONST : type_is_record(&x->c->tt, nd(L, v)->ty) || tkind(x->c, nd(L, v)->ty) == TY_ARRAY)
                unsup(x, "a pointer put into a local object by its initializer");
        }
        if (g4('L') && nd(L, k)->op == TO_ELEM && is_ptr(x->c, nd(L, v)->ty)) {''')
print("patched8")
