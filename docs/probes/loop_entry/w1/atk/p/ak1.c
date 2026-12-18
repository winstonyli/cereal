/* ak1: attack probes on the frame guard (w1).  Pattern: a[1]=5 before the loop, the loop reads 10/a[1] then a hidden path zeroes it. */
struct T { int x; int y; };
struct S { int *p; int n; };
struct B { int v[4]; int w; };
struct U { struct T *t; struct T *u; int k; };
void ext(int *q);

/* store position probes */
int s01_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; a[1] = 0, i++) r += 10 / a[1];
    return r;
}
int s02_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2 && n < 100
    int r = 0; long i = 0; a[1] = 5;
    do { r += 10 / a[1]; } while (a[1] = 0, ++i < n);
    return r;
}
int s03_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2 && n < 100
    int r = 0; long i = 0; a[1] = 5;
    do { r += 10 / a[1]; a[1] = 0; i++; } while (i < n);
    return r;
}
int s04_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; if (i & 1) continue; a[1] = 0; }
    return r;
}
int s05_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; if (i == 50) break; a[1] = 0; }
    return r;
}
int s06_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 2 && n < 100
    int r = 0; long i = 0; a[1] = 5;
top:
    if (i >= n) goto end;
    r += 10 / a[1]; a[1] = 0; i++;
    goto top;
end:
    return r;
}
int s07_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; switch (i) { case 0: break; case 1: a[1] = 0; break; default: break; } }
    return r;
}
int s08_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[(n & 1) ? 1 : 2] = 0; }
    return r;
}
int s09_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[(0, 1)] = 0; }
    return r;
}
int s10_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; (void)(i > 1 && (a[1] = 0)); }
    return r;
}
int s11_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[1] -= 5; }
    return r;
}
int s12_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[1]--; a[1] -= 4; }
    return r;
}
int s13_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; --a[1]; a[1] = a[1] - 4; }
    return r;
}
/* nested loops */
int n01_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i, j; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; for (j = 0; j < 1; j++) a[1] = 0; }
    return r;
}
int n02_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i, j; a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 2; j++) { r += 10 / a[1]; a[1] = 0; } }
    return r;
}
int n03_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i, j; a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 2; j++) { a[2] = 7; } r += 10 / a[2]; a[2] = 0; }
    return r;
}
int n04_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 4
    int r = 0; long i, j; a[1] = 5; a[2] = 5; a[3] = 5;
    for (i = 1; i < n; i++) { for (j = 0; j < 2; j++) { r += 10 / a[2]; a[i] = 0; } }
    return r;
}
int n05_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 5
    int r = 0; long i, j; a[1] = 5; a[2] = 5; a[3] = 5;
    for (i = 1; i < n; i++) { r += 10 / a[3]; for (j = 0; j < 1; j++) a[j + 3] = 0; }
    return r;
}
int n06_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i, j, k = 1; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; for (j = 0; j < 2; j++) { a[k] = 0; k = 1; } k = 1; }
    return r;
}
int n07_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i, j, k = 2; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; for (j = 0; j < 2; j++) { a[k] = 0; k = 1; } k = 2; }
    return r;
}
int n08_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i, j; a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < n; j++) { a[0] = 1; } r += 10 / a[1]; a[i & 1] = 0; }
    return r;
}
int n09_dup_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i, j; a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 2; j++) { r += 10 / a[1]; if (j) a[1] = 0; } a[1] = 5; }
    return r;
}
/* variants that must stay proved: n09: after j loop, a[1]=5 resets; the j loop reads 10/a[1] on j=1 after write? a[1]=0 at j=1 after read; j<2 ends. true: ok */
int n10_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i, j; a[1] = 5;
    for (i = 0; i < n; i++) { for (j = 0; j < 2; j++) { r += 10 / a[1]; if (j) a[1] = 0; } a[1] = 5; }
    return r;
}
/* index sources */
int i01_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; b[0] = 1;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[b[0]] = 0; b[0] = 2; }
    return r;
}
int i02_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[2] = 1;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[a[2]] = 0; a[2] = 2; }
    return r;
}
int i03_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; a[2] = 1;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[a[2] & 3] = 0; a[2] = 3; }
    return r;
}
int i04_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; b[0] = 1;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[b[0] & 3] = 0; b[0] = b[0] + 1; }
    return r;
}
int i05_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100 && k >= 1 && k < 4
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; k = 1; }
    return r;
}
int i06_bad(int *a, long n, long k)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100 && k >= 2 && k < 4
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; k = k - 1; }
    return r;
}
int i07_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 7
    int r = 0; long i, k = 6; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[k] = 0; k -= 5; }
    return r;
}
int i08_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; int *q = a + 2;
    for (i = 0; i < n; i++) { r += 10 / a[1]; q[0] = 0; q--; }
    return r;
}
int i09_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; int *q = a + 2;
    for (i = 0; i < n; i++) { r += 10 / a[1]; *q = 0; q = q - 1; }
    return r;
}
int i10_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 8 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; int *q = a + 2, *w = a + 1;
    for (i = 0; i < n; i++) { r += 10 / a[1]; *q = 0; q = w; }
    return r;
}
/* unsequenced / seq_pois */
int u01_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[0] = a[1] = 0; }
    return r;
}
int u02_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[i & 1] = (a[0] = 1) + (a[1] = 0); }
    return r;
}
int u03_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[1] = (a[1] = 3) - 3; }
    return r;
}
/* struct fields and free objects */
int t01_bad(struct T *t, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; t->x = 5;
    for (i = 0; i < n; i++) { r += 10 / t->x; t->x = 0; }
    return r;
}
int t02_bad(struct U *u, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; u->t->x = 5;
    for (i = 0; i < n; i++) { r += 10 / u->t->x; u->t->x = 0; }
    return r;
}
int t03_bad(struct U *u, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; u->t->x = 5; u->u->x = 5;
    for (i = 0; i < n; i++) { r += 10 / u->u->x; u->t->x = 0; u->t = u->u; }
    return r;
}
int t04_bad(struct U *u, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; u->t->x = 5; u->u->x = 5;
    for (i = 0; i < n; i++) { r += 10 / u->u->x; u->u = u->t; u->u->x = 0; }
    return r;
}
int t05_bad(struct U *u, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; u->t->x = 5; u->u->x = 5; struct T *p = u->u;
    for (i = 0; i < n; i++) { r += 10 / p->x; p->x = 0; p = u->t; }
    return r;
}
int t06_bad(struct U *u, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; u->t->x = 5;
    for (i = 0; i < n; i++) { struct T *p = u->t; r += 10 / u->t->x; p->x = 0; }
    return r;
}
int t07_bad(struct B *b, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; b->v[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / b->v[1]; b->v[1 + (i & 0)] = 0; }
    return r;
}
int t08_bad(struct B *b, long n, long k)
{
#pragma cereal requires n >= 3 && n < 100 && k >= 0 && k < 4
    int r = 0; long i; b->v[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / b->v[1]; b->v[k] = 0; k = 1; }
    return r;
}
int t09_bad(struct T *t, long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; t[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / t[1].x; t[i & 1].x = 0; }
    return r;
}
int t10_bad(struct T *t, long n, long k)
{
#pragma cereal requires n >= 3 && n < 100 && k >= 0 && k < 5
    int r = 0; long i; t[1].x = 5;
    for (i = 0; i < n; i++) { r += 10 / t[1].x; t[k].x = 0; k = 1; }
    return r;
}
int t11_bad(struct S *s, long n)
{
#pragma cereal requires n >= 3 && n < 100 && $len(s->p) >= 4
    int r = 0; long i; s->p[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->p[1] = 0; }
    return r;
}
int t12_bad(struct S *s, int *b, long n)
{
#pragma cereal requires n >= 3 && n < 100 && $len(s->p) >= 4 && $len(b) >= 4
    int r = 0; long i; s->p[1] = 5; b[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / s->p[1]; s->p[1] = 0; s->p = b; }
    return r;
}
/* two arrays in one class / pointer joins */
int c01_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; b[1] = 5; int *q = (n & 1) ? a : b;
    for (i = 0; i < n; i++) { r += 10 / a[1]; q[1] = 0; }
    return r;
}
int c02_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; b[1] = 5; int *q = (n & 1) ? a : b;
    for (i = 0; i < n; i++) { r += 10 / b[1]; q[1] = 0; }
    return r;
}
int c03_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; b[1] = 5; int *q = (n & 1) ? a : b;
    for (i = 0; i < n; i++) { r += 10 / q[1]; a[1] = 0; b[1] = 0; }
    return r;
}
int c04_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; b[1] = 5; int *q = (n & 1) ? a : b;
    for (i = 0; i < n; i++) { r += 10 / q[1]; q[1] = 0; q = (i & 1) ? a : b; }
    return r;
}
int c05_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; b[1] = 5; int *q = a;
    for (i = 0; i < n; i++) { r += 10 / b[1]; q[1] = 0; q = b; }
    return r;
}
int c06_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; b[1] = 5; int *q = a;
    for (i = 0; i < n; i++) { r += 10 / b[1]; q[1] = 0; if (i > 0) q = b; }
    return r;
}
int c07_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; b[1] = 5; int *q = a;
    for (i = 0; i < n; i++) { r += 10 / b[1]; a[1] = 3; q[1] = 0; q = b; }
    return r;
}
int c08_bad(int *a, int *b, long n)
{
#pragma cereal requires $len(a) >= 4 && $len(b) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; b[1] = 5; int *q = a;
    for (i = 0; i < n; i++) { r += 10 / b[1]; (i ? b : a)[1] = 0; }
    return r;
}
/* calls and unknown stores */
int k01_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = 0; ext(a); }
    return r;
}
int k02_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = 0; __builtin_memset(a, 0, 16); }
    return r;
}
int k03_ok(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; int b[4] = {1, 1, 1, 1};
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = 0; __builtin_memcpy(a, b, 16); r += 10 / b[0]; }
    return r;
}
int k04_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; int z = 0;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = 0; ext(&z); a[1] = z; }
    return r;
}
int k05_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i; a[1] = 5; int *p = a;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[2] = 0; ext(p + 1); }
    return r;
}
/* a local array / address-taken scalar */
int l01_bad(long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i; int a[4] = {0, 5, 0, 0}; int *q = a + 1;
    for (i = 0; i < n; i++) { r += 10 / a[1]; q[0] = 0; }
    return r;
}
int l02_bad(long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i, j = 1; int a[4] = {0, 5, 0, 0}; long *pj = &j;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[j] = 0; *pj = 1; }
    return r;
}
int l03_bad(long n)
{
#pragma cereal requires n >= 3 && n < 100
    int r = 0; long i, j = 2; int a[4] = {0, 5, 0, 0}; long *pj = &j;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[j] = 0; *pj = 1; }
    return r;
}
int l04_bad(int *a, long n)
{
#pragma cereal requires $len(a) >= 4 && n >= 3 && n < 100
    int r = 0; long i, j = 2; long *pj = &j; a[1] = 5;
    for (i = 0; i < n; i++) { r += 10 / a[1]; a[j] = 0; *pj = 1; }
    return r;
}
