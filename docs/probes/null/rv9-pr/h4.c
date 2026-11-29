struct S { int *buf; int x; };
struct T { struct S in; int k; };
struct W { struct S *s; int k; };
struct L { struct L *next; int *d; int v; };
void init(struct S *s);
void clear(struct S *s);
void clr_w(struct W *w);
void clr_l(struct L *l);
void clr_t(struct T *t);
void other(int k);
int ok(int k);
/* snapshot q of the field; the field is NULLed by the call; q (non-null) and the field (NULL) differ in reality */
int m_snap1(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    if (!s->buf) { if (q) return a[100]; }
    return 0;
}
/* snapshot NULL, field set by the call */
int m_snap2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (q) return 0;
    init(s);
    if (s->buf) { if (!q) return a[100]; }
    return 0;
}
int m_snap3(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    clear(s);
    if (q && !s->buf) return a[100];
    return 0;
}
int m_snap4(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    init(s);
    if (!q && s->buf) return a[100];
    return 0;
}
/* snapshot of a struct-pointer field */
int m_snap5(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *q = w->s;
    clr_w(w);
    if (q && !w->s) return a[100];
    return 0;
}
int m_snap6(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *q = w->s;
    if (!q) return 0;
    clr_w(w);
    if (!w->s) return a[100];
    return 0;
}
/* snapshot taken by passing to a callee; equal-ness via comparison unsupported; use two snapshots */
int m_snap7(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    clear(s);
    int *q2 = s->buf;
    if (q1 && !q2) return a[100];
    return 0;
}
int m_snap8(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    init(s);
    int *q2 = s->buf;
    if (!q1 && q2) return a[100];
    return 0;
}
int m_snap9(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    clear(s);
    int *q2 = s->buf;
    if (q1) { if (!q2) return a[100]; }
    return 0;
}
int m_snap10(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q1 = s->buf;
    other(1);
    int *q2 = s->buf;
    if (!q1) { if (q2) return a[100]; }
    return 0;
}
/* nested */
int m_snap11(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = t->in.buf;
    clr_t(t);
    if (q && !t->in.buf) return a[100];
    return 0;
}
int m_snap12(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct L *q = l->next;
    clr_l(l);
    if (q && !l->next) return a[100];
    return 0;
}
int m_snap13(struct L *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct L *q = l->next;
    struct L *r = q->next;
    clr_l(l);
    if (r && !l->next->next) return a[100];
    return 0;
}
/* snapshots through loops */
int m_snap14(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 1 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        int *q = s->buf;
        clear(s);
        if (q && !s->buf) return a[100];
    }
    return 0;
}
/* snapshot with a guard-established fact then merge */
int m_snap15(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) clear(s);
    if (q && !s->buf) return a[100];
    return 0;
}
int m_snap16(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (c) init(s);
    if (!q && s->buf) return a[100];
    return 0;
}
/* control: no call, same shape: dead is right */
int m_ctl(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (q && !s->buf) return a[100];
    return 0;
}
