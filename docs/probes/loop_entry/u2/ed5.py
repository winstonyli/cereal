root='/home/winstonyli/g2r4/x/sv_u/u2/t2/src/c/'
def sub(fn, old, new, cnt=1):
    s=open(root+fn).read()
    assert s.count(old)==cnt, (fn, old[:40], s.count(old))
    open(root+fn,'w').write(s.replace(old,new))
sub('prove_state.c','static PsT *aroot(Ctx *x, int al, unsigned w)','PsT *aroot(Ctx *x, int al, unsigned w)')
sub('prove_int.h','PsT class_fit(Ctx *x, int al);\n','PsT class_fit(Ctx *x, int al);\nPsT *aroot(Ctx *x, int al, unsigned w);\n')
sub('prove_run.c','''        for (k = 0; k < x->reqt.len; k++)
            vec_push(&x->base, x->reqt.data[k]);''','''        if (getenv("U2_CONG") && x->cmask) {    /* experiment: two free objects of one record type are one array's elements or disjoint: their bases agree mod the record size */
            size_t j2;
            unsigned w;
            for (k = 0; k < x->al.len; k++)
                for (j2 = k + 1; j2 < x->al.len; j2++) {
                    const Alloc *p = &x->al.data[k], *q = &x->al.data[j2];
                    if (!AFREE(p) || !AFREE(q) || p->win || q->win || !p->rec || p->rec != q->rec || p->elem_bytes != q->elem_bytes)
                        continue;
                    for (w = 8; w <= 64; w *= 2) {
                        PsT *bp, *bq, f;
                        uint32_t units = p->elem_bytes / (w / 8);
                        if (!(x->cmask >> wix(w) & 1) || p->elem_bytes % (w / 8) || units < 2)
                            continue;
                        bp = aroot(x, (int)k, w);
                        bq = aroot(x, (int)j2, w);
                        f = op2(x, PS_EQ, op2(x, PS_BVSREM, op2(x, PS_BVSUB, bp[1], bq[1]), ps_bvc(&x->ps, 64, units)), ps_bvc(&x->ps, 64, 0));
                        vec_push(&x->base, op2(x, PS_IMP, op2(x, PS_EQ, bp[0], bq[0]), f));
                    }
                }
        }
        for (k = 0; k < x->reqt.len; k++)
            vec_push(&x->base, x->reqt.data[k]);''')
print('ok')
