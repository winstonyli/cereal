struct S { int *buf; int x; };
struct T { struct S in; int k; };
void init(struct S *s);
void clear(struct S *s);
void other(int k);
int lookup(struct S *s);
#pragma cereal ensures p != 0
void fill(int *p);
#pragma cereal requires q != 0
void need(int *q);
void takes_int(int *q);
void takes_char(char *q);
void takes_void(void *q);
#pragma cereal requires $len(q) >= 1
void takes_len(int *q);
struct S *get(struct S *s);
void takes_s(struct S *s);
void takes_arr(int (*q)[4]);

/* ---- null_cond ---- */
int c1(int *p) { if (!p) return 0; return p[0]; }
int c2(int *p) { return p && p[0]; }
int c3(int *p) { return (_Bool)p; }
int c4(struct S *s) { if (!s) return s->x; return 0; }
int c5(int *a) { int b[4]; b[0] = 0; if (b) return 1; return a[100]; }
int c5b(int *a) { int b[4]; b[0] = 0; if (!b) return a[100]; return 0; }
int c6(int *a, struct S *s) { if (lookup(s)) return 1; return 0; }
/* ---- null_value ---- */
int v1(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == 0) return 0;
    if (0 != p) return 0;
    return a[100];
}
int v2(int *a) { int *z = 0; return a[0]; }
int *v3(int *p) { return 0; }
struct S *v4(struct S *s) { return 0; }
int v5(struct S *s, int *a) { if (lookup(s) == 0) return 1; return a[0]; }
int v6(int *p, int *q) { return q == p; }
int v7(int *p) { return p == p + 1; }
int v8(int *p, int *q) { return p < q; }
int v9(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == (int *)5) return a[100];
    return 0;
}
int v9b(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == (int *)5) { if (!p) return a[100]; return 0; }
    return 0;
}
int v10(int *p, int n, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == (int *)(long)n) return a[100];
    return 0;
}
int v10b(int *p, int n, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == n) return a[100];
    return 0;
}
#pragma cereal ensures return == 0
int *v11(int *p) { return 0; }
#pragma cereal ensures return != 0
int *v12(int *p) { return p; }
int v13(int *a) { int b[4]; b[0] = 0; need(b); return a[0]; }
int v14(int *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    need(q);
    return a[0];
}
int v14b(int *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!q) return 0;
    need(q);
    return a[0];
}
int v15(int *q) { int *p = 0; need(p); return 0; }
int v16(int *a) { fill(a); return a[0]; }
/* ---- null_arg ---- */
int g1(int *a) { takes_int(0); return a[0]; }
int g2(int *a) { takes_char(0); return a[0]; }
int g3(int *a) { takes_void(0); return a[0]; }
int g4(int *a) { need(0); return a[0]; }
int g5(int *a) { takes_len(0); return a[0]; }
int g6(int *a) { takes_s(0); return a[0]; }
int g7(int *a) { takes_arr(0); return a[0]; }
/* ---- loopn and loop/alias soundness ---- */
int lp1(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5 && s->buf != 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
        clear(s);
    }
    return 0;
}
int lp2(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        int *q = s->buf;
        clear(s);
        if (q && !s->buf) return a[100];
    }
    return 0;
}
int lp3(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) {
        int *q = s->buf;
        if (!q) return 0;
        clear(s);
        if (q && !s->buf) return a[100];
    }
    return 0;
}
int lp4(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = q;
    if (!r) return 0;
    clear(s);
    if (r && !s->buf) return a[100];
    return 0;
}
int lp5(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) clear(s);
    if (!q) { if (c) { if (s->buf) return a[100]; } }
    return 0;
}
int lp6(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int *q = s->buf;
    int i;
    if (!q) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        clear(s);
        if (q && !s->buf) return a[100];
    }
    return 0;
}
int lp7(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    fill(s->buf);
    if (q) return a[100];
    return 0;
}
int lp8(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q;
    if (c) q = s->buf;
    else q = 0;
    return 0;
}
