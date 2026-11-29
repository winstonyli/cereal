/* A pointer field's nullness is a fresh Bool at every query (docs/PROVE_NULL_PLAN.md, N2): nothing is related across two reads, so no
 * dead-branch a[100] below is proved.  If a case here ever proves its a[100], a state of nullness has been added: check it against the
 * call, alias and operand-order shapes of the plan's review log (rounds 4 to 6) first. */
struct S { int *buf; int x; };
struct In { int *buf; };
struct T { struct In in; int y; };
struct W { struct S *s; };
struct S *mk(void);
void init(struct S *s);
void clear(struct S *s);
void clear_in(struct In *i);
void clear_w(struct S *s);
int zlz(struct S *s);
int needz(struct S *s);
int other(int r);

/* a retest of the same field: not shown dead (the recorded precision loss) */
int retest(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (!s->buf) return a[100];
    return a[0];
}
/* the lazy-init shape */
int init_shape(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) { init(s); if (!s->buf) return -1; }
    return a[100];
}
int clear_shape(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    clear(s);
    if (!s->buf) return a[100];
    return a[0];
}
int call_result_struct(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *s = mk();
    if (!s) return 0;
    if (!s->buf) return 0;
    clear(s);
    if (!s->buf) return a[100];
    return a[0];
}
int nested(struct T *t, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!t->in.buf) return 0;
    clear_in(&t->in);
    if (!t->in.buf) return a[100];
    return a[0];
}
int through_w(struct W *w, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!w->s->buf) return 0;
    clear_w(w->s);
    if (!w->s->buf) return a[100];
    return a[0];
}
/* an alias bound to a field: tested before and after a call, in a branch and in a loop */
int alias_before_after(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    if (!q) return 0;
    clear(s);
    if (!s->buf) { if (q) return a[100]; }
    return a[0];
}
int alias_loop(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int i;
    for (i = 0; i < n; i++) {
        if (!q) return 0;
        clear(s);
        if (!s->buf) { if (q) return a[100]; }
    }
    return a[0];
}
int two_aliases(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *q = s->buf;
    int *r = s->buf;
    if (!q) { if (r) return a[100]; }
    return a[0];
}
/* a nullness read inside a lowered ?:, && or || beside a call: the existing unseq guard refuses it (the integer array a counts), and a
 * fresh Bool per query would be sound without it; both are pinned by this being refused or, if the guard goes, not proved */
int operand_cond(struct S *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    int t = (l->buf ? 0 : -3) + zlz(l);
    if (t == -3 && l->buf) return a[100];
    return t;
}
int operand_and(struct S *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    int t = (l->buf && l->x) + zlz(l);
    if (t == 0 && l->buf) return a[100];
    return t;
}
int operand_or(struct S *l, int *a)
{
#pragma cereal requires $len(a) >= 4
    int t = (l->buf || l->x) + zlz(l);
    if (t == 0 && l->buf) return a[100];
    return t;
}
/* a ?: and a call in the function, the read in a later statement */
int cond_then_read(struct S *l, int c, int *a)
{
#pragma cereal requires $len(a) >= 4
    int r = c ? 1 : 2;
    zlz(l);
    if (!l->buf) return a[100];
    return r;
}
