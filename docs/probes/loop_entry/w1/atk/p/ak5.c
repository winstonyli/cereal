struct T { int x; int y; };
struct E { int *p; int n; };
struct R { struct T *t; int *q; };
int *mk(void);
struct T *mkt(void);
/* class memory: array-of-struct elements are objects of one class */
int z01_bad(struct T *p, long n, long j)
{
#pragma cereal requires $len(p) >= 8 && n >= 3 && n < 100 && j >= 0 && j < 8
    int r = 0; long i; p[1].x = 5; p[3].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].x + 10 / p[3].x; p[j].x = 0; }
    return r;
}
int z02_bad(struct T *p, long n, long j)
{
#pragma cereal requires $len(p) >= 8 && n >= 3 && n < 100 && j >= 0 && j < 8 && j != 3
    int r = 0; long i; p[1].x = 5; p[3].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].x + 10 / p[3].x; p[j].x = 0; }
    return r;
}
int z03_bad(struct T *p, long n, long j)
{
#pragma cereal requires $len(p) >= 8 && n >= 3 && n < 100 && j >= 0 && j < 8 && j != 3
    int r = 0; long i; p[1].x = 5; p[3].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].x + 10 / p[3].x; p[j].x = 0; j = 3; }
    return r;
}
int z04_bad(struct T *p, long n, long j)
{
#pragma cereal requires $len(p) >= 8 && n >= 3 && n < 100 && j >= 0 && j < 8 && j != 3
    int r = 0; long i; p[1].x = 5; p[3].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].x + 10 / p[3].x; p[j].x = 0; p[j + 1].x = 0; }
    return r;
}
int z05_bad(struct T *p, long n, long j)
{
#pragma cereal requires $len(p) >= 8 && n >= 3 && n < 100 && j >= 0 && j < 2
    int r = 0; long i; p[1].x = 5; p[3].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].x + 10 / p[3].x; p[j].x = 0; p[j + 2].x = 0; }
    return r;
}
int z06_bad(struct T *p, long n, long j)
{
#pragma cereal requires $len(p) >= 8 && n >= 3 && n < 100 && j >= 0 && j < 2
    int r = 0; long i; p[1].x = 5; p[3].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].x + 10 / p[3].x; p[j].x = 0; p[3 - j].x = 0; }
    return r;
}
int z07_bad(struct T *p, long n, long j)
{
#pragma cereal requires $len(p) >= 8 && n >= 3 && n < 100 && j >= 0 && j < 2
    int r = 0; long i; p[1].x = 5; p[3].x = 5; struct T *q = p + j;
    for (i = 0; i < n; i++) { r += 10 / p[1].x + 10 / p[3].x; q[3 - 2 * j].x = 0; }
    return r;
}
/* free objects through pointer fields */
int z08_bad(struct R *s, long n)
{
#pragma cereal requires $len(s) >= 1 && n >= 3 && n < 100 && $len(s->q) >= 4
    int r = 0; long i; s->q[1] = 5; s->t->x = 5;
    for (i = 0; i < n; i++) { r += 10 / s->q[1] + 10 / s->t->x; s->q[1] = 0; }
    return r;
}
int z09_bad(struct R *s, long n)
{
#pragma cereal requires $len(s) >= 1 && n >= 3 && n < 100 && $len(s->q) >= 4
    int r = 0; long i; s->q[1] = 5; s->t->x = 5;
    for (i = 0; i < n; i++) { r += 10 / s->q[1] + 10 / s->t->x; s->t->x = 0; }
    return r;
}
int z10_bad(struct R *s, long n)
{
#pragma cereal requires $len(s) >= 1 && n >= 3 && n < 100 && $len(s->q) >= 4
    int r = 0; long i; s->q[1] = 5; s->q[2] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->q[1] + 10 / s->q[2]; s->q[1 + (n & 1)] = 0; }
    return r;
}
int z11_bad(struct R *s, long n)
{
#pragma cereal requires $len(s) >= 1 && n >= 3 && n < 100 && $len(s->q) >= 4
    int r = 0; long i; s->q[0] = 5; s->q[2] = 5; s->q[1] = 1;
    for (i = 0; i < n; i++) { r += 10 / s->q[0] + 10 / s->q[2]; s->q[s->q[1]] = 0; s->q[1] = 2; }
    return r;
}
int z12_bad(struct R *s, long n)
{
#pragma cereal requires $len(s) >= 1 && n >= 3 && n < 100 && $len(s->q) >= 4
    int r = 0; long i; s->q[0] = 5; s->q[2] = 5; int *w = s->q; w[1] = 2;
    for (i = 0; i < n; i++) { r += 10 / s->q[0] + 10 / s->q[2]; s->q[w[1]] = 0; w[1] = 0; }
    return r;
}
int z13_bad(long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; int *p = mk(); if (!p) return 0;
    p[0] = 5; p[2] = 5; p[1] = 2;
    for (i = 0; i < n; i++) { r += 10 / p[0] + 10 / p[2]; p[p[1] & 3] = 0; p[1] = 0; }
    return r;
}
int z14_bad(long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; int *p = mk(); if (!p) return 0;
    p[0] = 5; p[2] = 5; p[1] = 0;
    for (i = 0; i < n; i++) { r += 10 / p[0] + 10 / p[2]; p[p[1] & 3] = 0; p[1] = 2; }
    return r;
}
int z15_bad(long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; int *p = mk(), *q = mk(); if (!p || !q) return 0;
    p[0] = 5; q[0] = 5;
    for (i = 0; i < n; i++) { r += 10 / p[0] + 10 / q[0]; p[0] = 0; }
    return r;
}
int z16_bad(long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; int *p = mk(), *q = mk(); if (!p || !q) return 0;
    p[0] = 5; q[0] = 5; p[1] = 3;
    for (i = 0; i < n; i++) { r += 10 / p[0] + 10 / q[0]; q[0] = 0; }
    return r;
}
int z17_bad(long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; struct T *p = mkt(); if (!p) return 0;
    p->x = 5; p->y = 5;
    for (i = 0; i < n; i++) { r += 10 / p->x + 10 / p->y; p->y = 0; }
    return r;
}
int z18_ok(long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; struct T *p = mkt(); if (!p) return 0;
    p->x = 5; p->y = 5;
    for (i = 0; i < n; i++) { r += 10 / p->x; p->y = 0; }
    return r;
}
int z19_bad(struct E *e, long n)
{
#pragma cereal requires $len(e) >= 4 && n >= 3 && n < 100 && $len(e[0].p) >= 4 && $len(e[1].p) >= 4
    int r = 0; long i; e[0].p[1] = 5; e[1].p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / e[0].p[1] + 10 / e[1].p[1]; e[1].p[1] = 0; }
    return r;
}
int z20_bad(struct E *e, long n)
{
#pragma cereal requires $len(e) >= 4 && n >= 3 && n < 100 && $len(e[0].p) >= 4 && $len(e[1].p) >= 4
    int r = 0; long i; e[0].p[1] = 5; e[1].p[1] = 5; e[0].n = 1;
    for (i = 0; i < n; i++) { r += 10 / e[0].p[1] + 10 / e[1].p[1]; e[e[0].n].p[1] = 0; }
    return r;
}
int z21_bad(struct E *e, long n)
{
#pragma cereal requires $len(e) >= 4 && n >= 3 && n < 100 && $len(e[0].p) >= 4 && $len(e[1].p) >= 4
    int r = 0; long i; e[0].p[1] = 5; e[1].p[1] = 5; e[0].n = 1;
    for (i = 0; i < n; i++) { r += 10 / e[0].p[1] + 10 / e[1].p[1]; e[e[0].n].p[1] = 0; e[0].n = 0; }
    return r;
}
int z22_bad(struct E *e, long n)
{
#pragma cereal requires $len(e) >= 4 && n >= 3 && n < 100 && $len(e[0].p) >= 4 && $len(e[1].p) >= 4
    int r = 0; long i; e[0].p[1] = 5; e[1].p[1] = 5; e[0].n = 1;
    for (i = 0; i < n; i++) { r += 10 / e[0].p[1] + 10 / e[1].p[1]; e[0].n = 0; e[e[0].n].p[1] = 0; }
    return r;
}
int z23_bad(struct E *e, long n)
{
#pragma cereal requires $len(e) >= 4 && n >= 3 && n < 100 && $len(e[0].p) >= 4 && $len(e[1].p) >= 4
    int r = 0; long i; e[0].p[1] = 5; e[1].p[1] = 5; e[0].n = 1;
    for (i = 0; i < n; i++) { r += 10 / e[0].p[1] + 10 / e[1].p[1]; e[0].p[1 - e[0].n] = 0; }
    return r;
}
