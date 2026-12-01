import os
T=os.path.expanduser('~/g2r2/tree/src/c/')
def sub(fn,old,new):
    s=open(T+fn).read(); assert s.count(old)==1,(fn,old[:50],s.count(old)); open(T+fn,'w').write(s.replace(old,new))
sub('prove_state.c','''        tg = e->kids.data[t->kid0];
        if (e->nodes.data[tg].op == TO_DEREF)
            x->fa.data[farr_of''','''        tg = e->kids.data[t->kid0];
        if (g_v >= 6 && is_ptr(x->c, e->nodes.data[tg].ty))
            continue;
        if (e->nodes.data[tg].op == TO_DEREF)
            x->fa.data[farr_of''')
sub('prove_state.c','''    if (!int_ty(x, pt, &w, &sg)) {
        note(x, "the pointer %s to a non-integer", nm);''','''    if (g_v >= 6 && is_ptr(x->c, pt)) {
        a.elem_bytes = 8;
        vec_push(&x->al, a);
        return;
    }
    if (!int_ty(x, pt, &w, &sg)) {
        note(x, "the pointer %s to a non-integer", nm);''')
sub('prove_vc.c','''        if (g_v >= 5 && !x->inspec && t->op == TO_REG''','''        if (g_v >= 6 && !x->inspec && (t->op == TO_FIELD || t->op == TO_DEREF) && is_ptr(x->c, t->ty) && (raw.k == V_PTR || raw.k == V_BV))
            return raw;
        if (g_v >= 5 && !x->inspec && t->op == TO_REG''')
sub('prove_vc.c','(g_v == 1 || g_v == 5 || (g_v == 2 && x->cur == 0))) {','(g_v == 1 || g_v >= 5 || (g_v == 2 && x->cur == 0))) {')
