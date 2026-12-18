fn='/home/winstonyli/g2r4/x/sv_u/u2/p/adv.c'
s=open(fn).read()
s=s.replace('/* 20 a pointer cell re-pointed in the loop */\nint p1_bad','/* 20 the cell is not re-pointed: s->p[1] is not s->p[0] */\nint p1_ok')
s+='''
/* 41 a pointer cell re-pointed to another array in the loop; t[0] is 0 */
int p3_bad(struct S *s, int *t, long n)
{
#pragma cereal requires $len(s) >= 1 && $len(s->p) >= 4 && $len(t) >= 4 && n >= 2 && n < 100
    int r = 0; long i;
    s->p[0] = 5; t[0] = 0;
    for (i = 0; i < n; i++) { r += 10 / s->p[0]; s->p[1] = 0; s->p = t; }
    return r;
}
/* 42 one invariant store and one varying store to the array */
int s2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i;
    a[3] = 5;
    for (i = 0; i < n; i++) { a[2] = 0; a[i + 3] = 1; }
    return r + 10 / a[3];
}
/* 43 a moving pointer stores */
int q6_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i; int *q = a;
    a[0] = 5;
    for (i = 0; i < n; i++) { *q = 0; q++; }
    return r + 10 / a[0];
}
/* 44 inner loop stores the outer index, outer reads element 0 */
int n5_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[0] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 2; j++) a[i] = 0; r += 10 / a[0]; }
    return r;
}
/* 45 two loops: the first stores the element the second reads */
int l1_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) a[1] = 0;
    for (j = 0; j < n; j++) r += 10 / a[1];
    return r;
}
/* 46 two loops: the first stores another element */
int l1_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 100
    int r = 0; long i, j;
    a[1] = 5;
    for (i = 0; i < n; i++) a[2] = 0;
    for (j = 0; j < n; j++) r += 10 / a[1];
    return r;
}
/* 47 the store index is a kept pointer-offset local that a sibling loop moved before */
int l2_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 200 && n >= 1 && n < 100
    int r = 0; long i, j; long k = 0;
    a[0] = 5;
    for (i = 0; i < n; i++) k++;
    for (j = 0; j < n; j++) { r += 10 / a[0]; a[k - n] = 0; }
    return r;
}
'''
open(fn,'w').write(s)
