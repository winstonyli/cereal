struct S { int *buf; int x; };
struct T { struct S in; int k; };
struct W { struct S *s; int k; };
void init(struct S *s);
void clear(struct S *s);
void other(int k);
struct S *mk(void);
#pragma cereal requires q != 0
void need(int *q);
#pragma cereal requires q != 0
void needs(struct S *q);

/* round-2 probe 1: lazy init (must NOT be proved) */
int lazy(struct S *s, int *a)
{
#pragma cereal requires s->x == 2 && $len(a) >= 4
    if (!s->buf) { init(s); if (!s->buf) return -1; }
    return a[s->x];
}
/* probe 2: clear(s) */
int clr(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* probe 3: a call-result-held struct */
int cres(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (!t->buf) return 0;
    clear(t);
    if (!t->buf) return a[100];
    return 0;
}
/* probe 4: a nested field */
int nest(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!t->in.buf) return 0;
    clear(&t->in);
    if (!t->in.buf) return a[100];
    return 0;
}
/* probe 4b: a field of a field through a pointer */
int nest2(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s->buf) return 0;
    clear(w->s);
    if (!w->s->buf) return a[100];
    return 0;
}
/* the sound baseline without a call: the dead branch is dead (proved) */
int nocall_dead(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (!s->buf) return a[100];
    return 0;
}
/* a call that cannot touch it: other(int) still havocs in the model (sound, loses the proof) */
int unrelated(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    other(1);
    if (!s->buf) return a[100];
    return 0;
}
/* guarded proofs without a call between */
int g_idx(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 1
    if (!s->buf) return 0;
    return s->buf[0];
}
int g_and(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 1
    return s->buf && s->buf[0];
}
int g_need(struct S *s)
{
    if (!s->buf) return 0;
    need(s->buf);
    return 1;
}
int g_need_bad(struct S *s)
{
    need(s->buf);
    return 1;
}
/* guard then a call in between, then the use of the field */
int g_need_after_call(struct S *s)
{
    if (!s->buf) return 0;
    other(1);
    need(s->buf);
    return 1;
}
/* the call is after the use: still proved */
int g_need_before_call(struct S *s)
{
    if (!s->buf) return 0;
    need(s->buf);
    other(1);
    return 1;
}
/* requires states it: after a call, no longer known */
int r_need(struct S *s)
{
#pragma cereal requires s->buf != 0
    need(s->buf);
    return 1;
}
int r_need_after_call(struct S *s)
{
#pragma cereal requires s->buf != 0
    other(1);
    need(s->buf);
    return 1;
}
/* loop with a call and a field test */
int loopc(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 3
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        clear(s);
    }
    if (!s->buf) return a[100];
    return 0;
}
/* non-field pointers: parameter, struct parameter, local object */
int pnull(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!p) return 0;
    other(1);
    if (!p) return a[100];
    return a[p == 0];
}
int snull(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s) return a[100];
    return 0;
}
int ret0(int *a) { return a == 0; }
int *retnull(int *a) { if (a) return a; return 0; }
void passnull(void) { need(0); other(0); }
int cmpn(int *p, int *q) { return p == 0 && 0 != q; }
