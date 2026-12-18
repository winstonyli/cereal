fn='/home/winstonyli/g2r4/x/sv_u/u2/p/adv.c'
s=open(fn).read()
a=s.index('/* 16 the store index')
b=s.index('/* 18 two arrivals')
new='''/* 16 the store index is read from another array the loop leaves alone, which may hold the read index */
int m2_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 1 && n >= 1 && n < 100
    int r = 0; long i;
    if (b[0] < 0 || b[0] >= 4) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { a[b[0]] = 0; r += 10 / a[1]; }
    return r;
}
/* 17 ... and known to differ: proved */
int m2_ok(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 1 && n >= 1 && n < 100
    int r = 0; long i;
    if (b[0] != 2) return 0;
    a[1] = 5;
    for (i = 0; i < n; i++) { a[b[0]] = 0; r += 10 / a[1]; }
    return r;
}
'''
s=s[:a]+new+s[b:]
a=s.index('/* 39 the invariant')
b=s.index('/* 40 field of an object')
s=s[:a]+s[b:]
open(fn,'w').write(s)
