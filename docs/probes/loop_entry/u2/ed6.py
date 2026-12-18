root='/home/winstonyli/g2r4/x/sv_u/u2/%s/src/c/'
import sys
def sub(fn, old, new, cnt=1):
    s=open(root % sys.argv[1]+fn).read()
    assert s.count(old)==cnt, (fn, old[:40], s.count(old))
    open(root % sys.argv[1]+fn,'w').write(s.replace(old,new))
sub('prove_run.c','''    s = st_copy(x, merge(x, list));
    wm = x->ps.v.len;''','''    s = st_copy(x, merge(x, list));
    for (i = x->sl.len; i < st_cells(x); i++)       /* warm-up: a free object's slot and base are made by their first address: before the watermark, as they are one value for the whole function */
        if (st[i] == LS_FRESH)
            (void)frame_mem(x, s, i, loop_nodes(x, t), st, (size_t)1 << 30);
    wm = x->ps.v.len;''')
