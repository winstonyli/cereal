struct S { int *buf; int x; };
struct W { struct S *s; int k; };
void other(int k);
void clear(struct S *s);
#pragma cereal requires q != 0
void need(int *q);
/* precision: loop with no call, function with no call: expect proved (dead) */
int p_nocall_loop(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}
/* the same with a call after the loop only */
int p_call_after(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    other(1);
    return 0;
}
/* the same with a call before the guard only */
int p_call_before(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    other(1);
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return a[100];
    }
    return 0;
}
/* guard then loop (no call), then retest after the loop, call after */
int p_after_loop(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
    }
    if (!s->buf) return a[100];
    other(1);
    return 0;
}
/* guard inside the loop, use inside the loop, call after the loop */
int p_in_loop(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return 0;
        if (!s->buf) return a[100];
    }
    other(1);
    return 0;
}
/* guard + need() inside a loop body with a call after the use in the body */
int p_need_loop(struct S *s, int n)
{
#pragma cereal requires n >= 0 && n < 5
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        if (!s->buf) return 0;
        need(s->buf);
        other(i);
    }
    return 0;
}
/* guard then need, no loop, a call elsewhere */
int p_need_plain(struct S *s)
{
    if (!s->buf) return 0;
    need(s->buf);
    other(1);
    return 0;
}
int p_need_cond(struct S *s, int c)
{
    if (c) other(1);
    if (!s->buf) return 0;
    need(s->buf);
    return 0;
}
int p_need_and(struct S *s)
{
    if (s->buf) need(s->buf);
    return 0;
}
int p_need_and_after(struct S *s)
{
    if (s->buf) { need(s->buf); other(1); }
    return 0;
}
int p_need_w(struct W *w)
{
    if (w->s) { if (w->s->buf) need(w->s->buf); }
    return 0;
}
int p_need_w_call(struct W *w)
{
    if (w->s) { if (w->s->buf) { other(1); need(w->s->buf); } }
    return 0;
}
int p_need_while(struct S *s, int n)
{
#pragma cereal requires n >= 0 && n < 5
    while (s->buf && n-- > 0) {
        need(s->buf);
    }
    return 0;
}
int p_need_while_call(struct S *s, int n)
{
#pragma cereal requires n >= 0 && n < 5
    while (s->buf && n-- > 0) {
        need(s->buf);
        other(1);
    }
    return 0;
}
int p_need_while_call2(struct S *s, int n)
{
#pragma cereal requires n >= 0 && n < 5
    while (s->buf && n-- > 0) {
        other(1);
        need(s->buf);
    }
    return 0;
}
