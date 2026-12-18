struct T { int x; int y; };
struct Q { struct T a; struct T b; int z; };
union UU { int i; unsigned u; };
/* struct copies: x and y are two cells, the copy writes both */
int y01_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5; p[2].x = 0; p[2].y = 0; p[0].x = 1;
    for (i = 0; i < n; i++) { r += 10 / p[1].y; p[1] = p[2]; }
    return r;
}
int y02_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5; p[2].x = 0; p[2].y = 0; p[0].x = 1;
    for (i = 0; i < n; i++) { r += 10 / p[1].y; p[0].x = 3; p[1] = p[2]; }
    return r;
}
int y03_bad(struct Q *q, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; q->a.x = 5; q->b.x = 0; q->b.y = 0; q->a.y = 5; q->z = 1;
    for (i = 0; i < n; i++) { r += 10 / q->a.y; q->z = 2; q->a = q->b; }
    return r;
}
int y04_bad(struct Q *q, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; q->a.x = 5; q->b.x = 0; q->b.y = 0; q->a.y = 5; q->z = 1;
    for (i = 0; i < n; i++) { r += 10 / q->a.y; q->a.x = 2; *(&q->a) = q->b; }
    return r;
}
int y05_bad(struct T *p, struct T *r2, long n)
{
#pragma cereal requires $len(p) >= 4 && $len(r2) >= 1 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5; r2->x = 0; r2->y = 0; p[0].x = 1;
    for (i = 0; i < n; i++) { r += 10 / p[1].y; p[0].x = 3; p[1] = *r2; }
    return r;
}
int y06_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5; p[2].x = 0; p[2].y = 0; struct T t = p[2];
    for (i = 0; i < n; i++) { r += 10 / p[1].y; p[0].x = 3; p[1] = t; }
    return r;
}
int y07_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5; p[2].x = 0; p[2].y = 0;
    for (i = 0; i < n; i++) { struct T t = p[2]; r += 10 / p[1].y; p[0].x = 3; p[1] = t; }
    return r;
}
int y08_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5; p[2].x = 0; p[2].y = 0;
    for (i = 0; i < n; i++) { r += 10 / p[1].y; p[0].x = 3; p[1] = (struct T){0, 0}; }
    return r;
}
int y09_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].y; p[0].x = 3; __builtin_memset(&p[1], 0, sizeof p[1]); }
    return r;
}
int y10_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / p[1].y; p[0].x = 3; ((int *)&p[1])[1] = 0; }
    return r;
}
int y11_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5; int *q = &p[1].x;
    for (i = 0; i < n; i++) { r += 10 / p[1].y; p[0].x = 3; q[1] = 0; }
    return r;
}
int y12_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5; int *q = &p[0].y;
    for (i = 0; i < n; i++) { r += 10 / p[1].x; p[0].x = 3; q[2] = 0; }
    return r;
}
int y13_bad(struct T *p, long n)
{
#pragma cereal requires $len(p) >= 4 && n >= 3 && n < 100
    int r = 0; long i; p[1].y = 5; p[1].x = 5; int *q = &p[0].x;
    for (i = 0; i < n; i++) { r += 10 / p[1].x; p[0].y = 3; q[2] = 0; }
    return r;
}
int y14_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[4] = 5; int *q = a + 2; int *w = q + 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[4]; a[0] = 3; w[-3] = 0; }
    return r;
}
int y15_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[4] = 5; int *q = a + 2; int *w = q + 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[4]; a[0] = 3; *(w - 3) = 0; }
    return r;
}
int y16_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[4] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[4]; a[0] = 3; 1[a] = 0; }
    return r;
}
int y17_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[4] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[4]; a[0] = 3; (a + 2)[-1] = 0; }
    return r;
}
int y18_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[4] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[4]; a[0] = 3; *(a + 4 - 3) = 0; }
    return r;
}
int y19_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[4] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[4]; a[0] = 3; a[1 + 0 * i] = 0; }
    return r;
}
int y20_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[4] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[4]; a[0] = 3; a[(i - i) + 1] = 0; }
    return r;
}
int y21_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[4] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[4]; a[0] = 3; a[(i ^ i) + 1] = 0; }
    return r;
}
int y22_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[4] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[4]; a[0] = 3; a[1] = a[0] - 3; }
    return r;
}
