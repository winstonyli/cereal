struct S { int *buf; int x; };
void clear(struct S *s);
void init(struct S *s);
int ok(int k);
int w1(struct S *s, int *a, int n, int m)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 4 && m >= 0 && m < 4
    int i, j;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        int *q = s->buf;
        for (j = 0; j < m; j++) {
#pragma cereal invariant j >= 0 && j <= m
            clear(s);
            if (q && !s->buf) return a[100];
        }
    }
    return 0;
}
int w2(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (c) { int *q = s->buf; if (q) { clear(s); if (!s->buf && q) return a[100]; } }
    else { int *r = s->buf; if (!r) { init(s); if (r) return a[100]; } }
    return 0;
}
int w3(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int x = 0;
    if (c) { int *q = s->buf; if (!q) return 0; x = 1; }
    clear(s);
    if (!s->buf && x) return a[100];
    return 0;
}
int w4(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 4
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        int *q = s->buf;
        if (!q) return 0;
        if (ok(i)) { clear(s); }
        if (!s->buf && q) return a[100];
    }
    return 0;
}
int w5(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = s->buf;
    if (!q) return 0;
    clear(s);
    if (r) { if (!s->buf) return a[100]; }
    return 0;
}
int w6(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (q == 0) return 0;
    init(s);
    clear(s);
    if (q != 0 && s->buf == 0) return a[100];
    return 0;
}
