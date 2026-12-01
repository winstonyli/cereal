/* `&p[k]` as a pointer local's initialiser: an offset slot over p's allocation (docs/PROVE_POINTEE_G1A_PLAN.md, follow-up m2). */
struct R { int *a; int n; };
int addr_param(int *a, int d)
{
#pragma cereal requires d >= 0 && d < 4 && $len(a) >= 4
    const int *x = &a[d];
    return *x;
}
int addr_param_bad(int *a, int d)
{
#pragma cereal requires d >= 0 && d < 5 && $len(a) >= 4
    const int *x = &a[d];
    return *x;
}
int addr_field(struct R *r, int d)
{
#pragma cereal requires d >= 0 && d < 2 && $len(r->a) >= 2
    const int *x = &r->a[d];
    return *x;
}
int addr_field_bad(struct R *r, int d)
{
#pragma cereal requires d >= 0 && d < 3 && $len(r->a) >= 2
    const int *x = &r->a[d];
    return *x;
}
int addr_reassign_bad(int *a, int *b, int d)
{
#pragma cereal requires d >= 0 && d < 4 && $len(a) >= 4 && $len(b) >= 1
    int *x = &a[d];
    x = b;
    return x[1];
}
int addr_zero_stays(int *a)
{
#pragma cereal requires $len(a) >= 1
    int *x = &a[0];
    return *x;
}
