struct T { int x; int y; };
struct U { struct T *a; struct T *b; int n; int *ip; };
struct V { struct T t[4]; int k; };
struct S { int *p; int *q; int n; };
int *mk(void);
/* gain candidates: store one element, read another */
int g01_bad(struct U *u, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; u->b->x = 5;
    for (i = 0; i < n; i++) { r += 10 / u->b->x; u->a->x = 0; }
    return r;
}
int g02_bad(struct S *s, long n)
{
#pragma cereal requires n >= 3 && n < 100 && $len(s->p) >= 4 && $len(s->q) >= 4
    int r = 0; long i; s->q[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->q[1]; s->p[1] = 0; }
    return r;
}
int g03_bad(struct V *v, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; v->t[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / v->t[1].x; v->t[v->k].x = 0; }
    return r;
}
int g04_bad(struct V *v, long n)
{
#pragma cereal requires n >= 3 && n < 100 && v->k >= 0 && v->k < 4
    int r = 0; long i; v->t[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / v->t[1].x; v->t[v->k].x = 0; }
    return r;
}
int g05_bad(struct V *v, long n)
{
#pragma cereal requires n >= 3 && n < 100 && v->k >= 0 && v->k < 4
    int r = 0; long i; v->t[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / v->t[1].x; v->t[v->k].x = 0; v->k = 1; }
    return r;
}
int g06_bad(struct V *v, long n)
{
#pragma cereal requires n >= 3 && n < 100 && v->k >= 0 && v->k < 4
    int r = 0; long i; v->t[1].x = 5; struct V *w = v;
    for (i = 0; i < n; i++) { r += 10 / v->t[1].x; v->t[v->k].x = 0; w->k = 1; }
    return r;
}
int g07_bad(struct V *v, long n)
{
#pragma cereal requires n >= 3 && n < 100 && v->k >= 0 && v->k < 4
    int r = 0; long i; v->t[1].x = 5; int *pk = &v->k;
    for (i = 0; i < n; i++) { r += 10 / v->t[1].x; v->t[v->k].x = 0; *pk = 1; }
    return r;
}
int g08_bad(struct V *v, long n)
{
#pragma cereal requires n >= 3 && n < 100 && v->k >= 0 && v->k < 4
    int r = 0; long i; v->t[1].x = 5; int *pk = &v->k;
    for (i = 0; i < n; i++) { r += 10 / v->t[1].x; v->t[*pk].x = 0; v->k = 1; }
    return r;
}
int g09_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100 && a[0] == 2
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[a[0]] = 0; a[0] = 3 - (i&0) ; }
    return r;
}
int g10_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 8 && $len(b) >= 1 && n >= 3 && n < 100 && b[0] == 2
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[b[0]] = 0; b[0] = 3; }
    return r;
}
int g11_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 8 && $len(b) >= 1 && n >= 3 && n < 100 && b[0] == 2
    int r = 0; long i; a[1] = 5; a[3] = 5; int *c = b;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[b[0]] = 0; c[0] = 3; }
    return r;
}
int g12_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 8 && $len(b) >= 4 && n >= 3 && n < 100 && b[0] == 2
    int r = 0; long i; a[1] = 5; a[3] = 5; int *c = b + 1;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[b[1]] = 0; c[0] = 3; }
    return r;
}
int g13_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 8 && $len(b) >= 4 && n >= 3 && n < 100 && b[1] == 2
    int r = 0; long i; a[1] = 5; a[3] = 5; int *c = b + 1;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[c[0]] = 0; b[1] = 3; }
    return r;
}
int g14_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 8 && $len(b) >= 4 && n >= 3 && n < 100 && b[1] == 2
    int r = 0; long i; a[1] = 5; a[3] = 5; int *c = b + 1;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[*c] = 0; c[0] = 3; }
    return r;
}
int g15_bad(int *a, int *b, long n, long j)
{
#pragma cereal requires $len(a) >= 8 && $len(b) >= 4 && n >= 3 && n < 100 && b[1] == 2 && j == 1
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[b[1]] = 0; b[j] = 3; }
    return r;
}
int g16_bad(int *a, int *b, long n, long j)
{
#pragma cereal requires $len(a) >= 8 && $len(b) >= 4 && n >= 3 && n < 100 && b[1] == 2 && j >= 0 && j < 4
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[b[1]] = 0; b[j] = 3; j = 1; }
    return r;
}
/* the stored address mentions a loop-exit-conditional value */
int g17_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5; long k = 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[k] = 0; if (i) k = 3; }
    return r;
}
int g18_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5; long k = 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[k] = 0; k += 1; }
    return r;
}
int g19_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[2 + (i > 0)] = 0; }
    return r;
}
int g20_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[2 + ((i * 7) >> 3 != 0)] = 0; }
    return r;
}
int g21_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5; int *p = a + 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; *p = 0; p++; }
    return r;
}
int g22_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5; int *p = a + 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; *p = 0; p += 1; }
    return r;
}
int g23_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5; int *p = a + 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; *p++ = 0; }
    return r;
}
int g24_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5; int *p = a + 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; *(p + i) = 0; }
    return r;
}
int g25_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[2 + i] = 0; }
    return r;
}
int g26_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[2 + (i & 1)] = 0; }
    return r;
}
int g27_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; { long t = 2; a[t] = 0; t = 3; a[t] = 0; } }
    return r;
}
int g28_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5; long t = 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[t] = 0; t = 3; }
    return r;
}
int g29_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5; long t = 2;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[t] = 0; if (i == 0) t = 3; else t = t; }
    return r;
}
int g30_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[3] = 5; long t = 2; long *pt = &t;
    for (i = 0; i < n; i++) { r += 10 / a[1] + 10 / a[3]; a[t] = 0; *pt = 3; }
    return r;
}
