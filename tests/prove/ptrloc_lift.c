/* A pointer local or register with an offset initialiser, a reassignment or an increment (docs/PROVE_POINTEE_G1A_PLAN.md): one allocation, an offset slot. */
int off_init(int *a)
{
#pragma cereal requires $len(a) >= 5
    int *p = a + 4;
    return p[0];
}
int off_init_bad(int *a)
{
#pragma cereal requires $len(a) >= 5
    int *p = a + 4;
    return p[1];
}
int cond_one_root(int *a, int c)
{
#pragma cereal requires $len(a) >= 3
    int *p = c ? a : a + 2;
    return p[0];
}
int reassign(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = a;
    p = a + 3;
    return *p;
}
int reassign_bad(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = a;
    p = a + 4;
    return *p;
}
int pre_inc(int *a)
{
#pragma cereal requires $len(a) >= 3
    int *p = a;
    p++;
    p += 1;
    return *p;
}
int post_inc(int *a)
{
#pragma cereal requires $len(a) >= 2
    int *p = a;
    int x = *p++;
    return x + *p;
}
int post_inc_bad(int *a)
{
#pragma cereal requires $len(a) >= 2
    int *p = a;
    int x = *p++;
    return x + p[1];
}
