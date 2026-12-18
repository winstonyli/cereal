import sys
root='/home/winstonyli/g2r4/x/sv_u/u2/t/src/c/'
def sub(fn, old, new, cnt=1):
    s=open(root+fn).read()
    assert s.count(old)==cnt, (fn, old[:40], s.count(old))
    open(root+fn,'w').write(s.replace(old,new))
sub('prove_vc.c','static Val field_base(Ctx *x, St *s, uint32_t fld, uint32_t *d, uint32_t *off)','Val field_base(Ctx *x, St *s, uint32_t fld, uint32_t *d, uint32_t *off)')
sub('prove_int.h','Val ev(Ctx *x, St *s, uint32_t n);\n','Val ev(Ctx *x, St *s, uint32_t n);\nVal field_base(Ctx *x, St *s, uint32_t fld, uint32_t *d, uint32_t *off);\n')
sub('prove_run.c','enum { LS_FRESH = 1, LS_STALE = 2 };','enum { LS_FRESH = 1, LS_STALE = 2, LS_HARD = 4 };')
sub('prove_run.c','''static const uint8_t *loop_stores(Ctx *x, uint32_t t)
{
    const El *e = x->L->e;
    size_t n = st_cells(x), b, j;
    uint8_t *in = xa(x, e->nodes.len), *st = xa(x, n);
    uint32_t i;
    for (b = 0; b < x->nblk; b++)
        if (x->body[(size_t)t * x->nblk + b])
            mark_block(x, in, (uint32_t)b);
''','''static uint8_t *loop_nodes(Ctx *x, uint32_t t)
{
    uint8_t *in = xa(x, x->L->e->nodes.len);
    size_t b;
    for (b = 0; b < x->nblk; b++)
        if (x->body[(size_t)t * x->nblk + b])
            mark_block(x, in, (uint32_t)b);
    return in;
}

static const uint8_t *loop_stores(Ctx *x, uint32_t t)
{
    const El *e = x->L->e;
    size_t n = st_cells(x), j;
    uint8_t *in = loop_nodes(x, t), *st = xa(x, n);
    uint32_t i;
''')
sub('prove_run.c','''            for (j = 0; j < x->fa.len; j++)
                st[x->sl.len + j] |= LS_FRESH;''','''            for (j = 0; j < x->fa.len; j++)
                st[x->sl.len + j] |= LS_FRESH | LS_HARD;''')
sub('prove_run.c','''                for (j = 0; j < n; j++)
                    st[j] |= LS_FRESH;''','''                for (j = 0; j < n; j++)
                    st[j] |= LS_FRESH | LS_HARD;''')
print('ok')
