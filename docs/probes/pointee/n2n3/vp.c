void *al(long n)
{
#pragma cereal ensures $len(return) >= n
    ;
}
int vparam(void *p)
{
#pragma cereal requires $len(p) >= 4
    return ((char *)p)[3];
}
int vparam_i(void *p)
{
#pragma cereal requires $len(p) >= 4
    return ((int *)p)[3];
}
int callee_v(void *p)
{
#pragma cereal requires $len(p) >= 16
    ;
}
int pass(int *q)
{
#pragma cereal requires $len(q) >= 4
    return callee_v(q);
}
int *typed(long n)
{
#pragma cereal ensures $len(return) >= n
    ;
}
int useT(void) { int *p = typed(4); return p[3]; }
int useV(void) { int *p = al(4 * sizeof(int)); return p[3]; }
int useV_over(void) { int *p = al(4 * sizeof(int)); return p[4]; }
int useVc(void) { char *p = al(4); return p[3]; }
int useVraw(void) { return callee_v(al(16)); }
