/* atk5: free-object classes (pointer fields), overlap */
struct T { int x; int y; };
struct U { struct T *a; struct T *b; int n; };
struct S { int *p; int *q; long k; };

int fo1_bad(struct S *s, long n)
{
#pragma cereal requires $len(s->p) >= 4 && $len(s->q) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    s->p[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[0]; s->q[1] = 0; }
    return r;
}
int fo2_bad(struct S *s, long n, long k)
{
#pragma cereal requires $len(s->p) >= 4 && $len(s->q) >= 4 && n >= 0 && n < 100 && k >= 0 && k < 4
    int r = 0; long i;
    s->p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->q[k] = 0; }
    return r;
}
int fo3_bad(struct U *u, long n)
{
#pragma cereal requires $len(u->a) >= 2 && $len(u->b) >= 2 && n >= 0 && n < 100
    int r = 0; long i;
    u->a->x = 5;
    for (i = 0; i < n; i++) { r += 10 / u->a->x; u->b->y = 0; }
    return r;
}
int fo4_ok(struct U *u, long n)
{
#pragma cereal requires $len(u->a) >= 2 && $len(u->b) >= 2 && n >= 0 && n < 100
    int r = 0; long i;
    u->a->x = 5;
    for (i = 0; i < n; i++) { r += 10 / u->a->x; u->a->y = 0; }
    return r;
}
int fo5_bad(struct U *u, long n)
{
#pragma cereal requires $len(u->a) >= 4 && $len(u->b) >= 4 && n >= 0 && n < 100
    int r = 0; long i;
    u->a[0].x = 5;
    for (i = 0; i < n; i++) { r += 10 / u->a[0].x; u->b[1].x = 0; }
    return r;
}
int fo6_bad(struct U *u, long n, long k)
{
#pragma cereal requires $len(u->a) >= 4 && $len(u->b) >= 4 && n >= 0 && n < 100 && k >= 0 && k < 4
    int r = 0; long i;
    u->a[k].x = 5;
    for (i = 0; i < n; i++) { r += 10 / u->a[k].x; u->b[k].x = 0; }
    return r;
}
int fo7_bad(struct U *u, long n)
{
#pragma cereal requires $len(u->a) >= 4 && $len(u->b) >= 4 && n >= 0 && n < 100
    int r = 0; long i, j;
    u->a[0].x = 5;
    for (j = 0; j < 2; j++) for (i = 0; i < n; i++) { r += 10 / u->a[0].x; u->b[0].x = 0; }
    return r;
}
/* the object's stored field index is changed in an outer loop, the inner stores through the other free object */
int fo8_bad(struct S *s, long n, long m)
{
#pragma cereal requires $len(s->p) >= 8 && $len(s->q) >= 8 && n >= 0 && n < 10 && m >= 0 && m < 3
    int r = 0; long i, o;
    s->p[1] = 5; s->q[1] = 5;
    for (o = 0; o < m; o++) { for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->q[o] = 0; } }
    return r;
}
int fo9_bad(struct S *s, long n)
{
#pragma cereal requires $len(s->p) >= 8 && $len(s->q) >= 8 && n >= 0 && n < 10
    int r = 0; long i;
    s->p[1] = 5; s->q[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->q[1] = 0; }
    return r;
}
/* k field as an index into the free object where the loop stores the field through the same struct */
int fo10_bad(struct S *s, long n)
{
#pragma cereal requires $len(s->p) >= 8 && n >= 0 && n < 10 && s->k == 2
    int r = 0; long i;
    s->p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->p[s->k] = 0; s->k = 1; }
    return r;
}
/* an object read and stored under the same index class, stored element and read element in different iterations of a 2-deep nest */
int fo11_bad(struct S *s, long n, long m)
{
#pragma cereal requires $len(s->p) >= 8 && n >= 0 && n < 10 && m >= 0 && m < 10
    int r = 0; long i, j;
    s->p[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < m; j++) { r += 10 / s->p[1]; s->p[j] = 0; } }
    return r;
}
int fo12_ok(struct S *s, long n)
{
#pragma cereal requires $len(s->p) >= 8 && n >= 0 && n < 10
    int r = 0; long i;
    s->p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->p[2] = 0; }
    return r;
}
