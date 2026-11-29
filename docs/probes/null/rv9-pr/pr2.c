struct S { int *buf; int x; };
struct W { struct S *s; int k; };
void clear(struct S *s);
void other(int k);
struct S *mk(void);
struct S *pick(struct S *s);

/* an alias of the struct pointer shares the allocation: the havoc reaches it */
int alias(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = s;
    if (!t->buf) return 0;
    clear(s);
    if (!t->buf) return a[100];
    return 0;
}
/* a pointer local bound to the field holds the field's allocation */
int local_bound(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    int *b = s->buf;
    if (!b) return 0;
    clear(s);
    if (!b) return a[100];
    return 0;
}
/* a join of two paths: one calls, one does not */
int join(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (c) clear(s);
    if (!s->buf) return a[100];
    return 0;
}
/* a join where the call is on the other side */
int join2(struct S *s, int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    if (!c) other(1);
    if (!s->buf) return a[100];
    return 0;
}
/* a call in a loop body, the test after the loop */
int loop_after(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        other(i);
    }
    if (!s->buf) return a[100];
    return 0;
}
/* a call in a loop body, the test in the body before the call */
int loop_in(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        if (!s->buf) return 0;
        other(i);
        if (!s->buf) return a[100];
    }
    return 0;
}
/* no call in the function at all, a loop: the field is constant */
int loop_nocall(struct S *s, int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n >= 0
    int i;
    if (!s->buf) return 0;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        if (!s->buf) return a[100];
    }
    return 0;
}
/* a callee that takes the field value: its ensures about the argument is about the value given */
#pragma cereal ensures p != 0
void fill(int *p);
int ens_arg(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    fill(s->buf);
    if (!s->buf) return a[100];
    return 0;
}
/* a call result's field */
int cres_field(int *a)
{
#pragma cereal requires $len(a) >= 4
    struct S *t = mk();
    if (!t->buf) return 0;
    other(1);
    if (!t->buf) return a[100];
    return 0;
}
/* two calls in a row: the second does not see the first's state */
int two(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (!s->buf) return 0;
    other(1);
    other(2);
    if (!s->buf) return a[100];
    return 0;
}
