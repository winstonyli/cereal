import os
T=os.path.expanduser('~/g2r2/tree/src/c/')
def sub(fn,old,new):
    s=open(T+fn).read(); assert s.count(old)==1,(fn,old[:50],s.count(old)); open(T+fn,'w').write(s.replace(old,new))
sub('prove_state.c','''            if (!int_ty(x, t->ty, &w, &sg)) {
                note(x, "a register of a type outside the subset");''','''            if (g_v >= 5 && is_ptr(c, t->ty)) {
                if (alloc_of_sym(x, 0x3f000000u | (uint32_t)t->val) < 0)
                    make_alloc(x, 0x3f000000u | (uint32_t)t->val, pointee(c, t->ty), PAR_PARAM, 0, 0, "preg");
                continue;
            }
            if (!int_ty(x, t->ty, &w, &sg)) {
                note(x, "a register of a type outside the subset");''')
sub('prove_state.c','''        if (t->op == TO_SYM && (a = alloc_of_sym(x, t->sym)) >= 0)
            return a;''','''        if (t->op == TO_SYM && (a = alloc_of_sym(x, t->sym)) >= 0)
            return a;
        if (g_v >= 5 && t->op == TO_REG && (a = alloc_of_sym(x, 0x3f000000u | (uint32_t)t->val)) >= 0)
            return a;''')
sub('prove_vc.c','''    if (t->op == TO_REG) {
        int i = slot_of(x, (uint32_t)t->val, true);
        return mkv(V_BV''','''    if (t->op == TO_REG) {
        int i = slot_of(x, (uint32_t)t->val, true);
        if (g_v >= 5 && i < 0) {
            int a = alloc_of_sym(x, 0x3f000000u | (uint32_t)t->val);
            if (a >= 0) { Val p = mkv(V_PTR, zero64(x), 64, false); p.al = a; return p; }
        }
        return mkv(V_BV''')
sub('prove_vc.c','''        if (g_v >= 1 && !x->inspec && t->op == TO_SYM''','''        if (g_v >= 5 && !x->inspec && t->op == TO_REG && slot_of(x, (uint32_t)t->val, true) < 0 && alloc_of_sym(x, 0x3f000000u | (uint32_t)t->val) >= 0 && (raw.k == V_PTR || raw.k == V_BV))
            return raw;
        if (g_v >= 1 && !x->inspec && t->op == TO_SYM''')
sub('prove_vc.c','(g_v == 1 || (g_v == 2 && x->cur == 0))) {','(g_v == 1 || g_v == 5 || (g_v == 2 && x->cur == 0))) {')
