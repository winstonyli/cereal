root='/home/winstonyli/g2r4/x/sv_u/u2/%s/src/c/'
import sys
def sub(fn, old, new, cnt=1):
    s=open(root % sys.argv[1]+fn).read()
    assert s.count(old)==cnt, (fn, old[:40], s.count(old))
    open(root % sys.argv[1]+fn,'w').write(s.replace(old,new))
sub('prove_run.c','''        c = store_cell(x, lv);
        if (c < 0 || st[c])
            return false;
        break;''','''        c = store_cell(x, lv);
        if (c < 0 ? !is_ptr(x->c, t->ty) : st[c])       /* a pointer cell nothing in the function stores has no slot */
            return false;
        break;''')
