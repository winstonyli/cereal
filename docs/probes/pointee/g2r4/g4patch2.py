import os
T = os.path.expanduser('~/g2r4/v/src/c/')
def sub(fn, old, new):
    s = open(T + fn).read(); assert s.count(old) == 1, (fn, old[:60], s.count(old)); open(T + fn, 'w').write(s.replace(old, new))
# (f) an assignment to a pointer parameter (or bound local): the store is ignored
sub('prove_vc.c', '''    v = bv(x, v);
    if (t->op == TO_REG) {
        int i = slot_of(x, (uint32_t)t->val, true);
        if (v.w''', '''    if (g4('f') && t->op == TO_SYM && slot_of(x, t->sym, false) < 0 && alloc_of_sym(x, t->sym) >= 0 && (v.k == V_PTR || v.k == V_BV))
        return v;
    v = bv(x, v);
    if (t->op == TO_REG) {
        int i = slot_of(x, (uint32_t)t->val, true);
        if (v.w''')
print("patched2")
