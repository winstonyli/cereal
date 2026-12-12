/* A postfix increment is the load its store's value starts from, then the store: one rule for a local, a pointer local, a field and
 * an element.  And a call result stored through the address of a local object (`(&v)->data = ...`, what a push macro writes for a
 * local) is a fresh store like `v.data = ...` (docs/PROVE_READBACK_PLAN.md, F1(c)). */
struct S { int n; unsigned char c; };
struct V { char *data; long len, cap; };
char *grow(char *p, long n)
{
#pragma cereal ensures $len(return) >= n
    ;
}

int old_value(struct S *p)      /* proved: the value is the one before the store */
{
#pragma cereal requires p->n == 4
#pragma cereal ensures return == 4 && p->n == 5
    return p->n++;
}
int dec(struct S *p)
{
#pragma cereal requires p->n == 4
#pragma cereal ensures return == 4 && p->n == 3
    return p->n--;
}
int wraps(struct S *p)          /* proved: the narrow field wraps, the value does not */
{
#pragma cereal requires p->c == 255
#pragma cereal ensures return == 255 && p->c == 0
    return p->c++;
}
int pre(struct S *p)            /* the prefix form's value is the new one */
{
#pragma cereal requires p->n == 4
#pragma cereal ensures return == 5 && p->n == 5
    return ++p->n;
}
int unused(struct S *p)
{
#pragma cereal requires p->n == 4
#pragma cereal ensures p->n == 5
    p->n++;
    return 0;
}
int overflow(struct S *p) { return p->n++; }        /* not proved: the signed add may overflow */
int elem(int *a, long i)        /* the element's bounds are owed */
{
#pragma cereal requires $len(a) >= 4 && i >= 0 && i < 4
    return a[i]++;
}
int elem_bare(int *a, long i) { return a[i]++; }    /* not proved */
int twice(struct S *p) { return p->n++ + p->n; }    /* unsequenced: a read beside the store */
int local(int k) { int a = k++; return a + k; }
int index_bump(char *b, struct V *v)                /* the idiom: a field as a cursor */
{
#pragma cereal requires $len(b) >= 8 && v->len >= 0 && v->len < 8
    b[v->len++] = 0;
    return 0;
}
int push(struct V *v, char c)                       /* translates; not proved: the call leaves v->len and v->cap unknown */
{
#pragma cereal requires v->len >= 0 && v->len <= v->cap && v->cap < 1000 && $len(v->data) >= v->cap
    if (v->len == v->cap) { v->cap = v->cap * 2 + 8; v->data = grow(v->data, v->cap); }
    v->data[v->len++] = c;
    return 0;
}
int push_local(char c)                              /* the same through the address of a local object: translates */
{
    struct V v = {0};
    if ((&v)->len == (&v)->cap) { (&v)->cap = (&v)->cap * 2 + 8; (&v)->data = grow((&v)->data, (&v)->cap); }
    (&v)->data[(&v)->len++] = c;
    return 0;
}
int local_at(long i, char c)                        /* proved: the stored object has the contract's 8 */
{
#pragma cereal requires i >= 0 && i < 8
    struct V v;
    (&v)->data = grow(0, 8);
    (&v)->data[i] = c;
    return 0;
}
int local_short(char c)                             /* not proved: the contract gives 4, the store is at 4 */
{
    struct V v;
    (&v)->data = grow(0, 4);
    (&v)->data[4] = c;
    return 0;
}
char *local_ptr(char *q)                            /* refused: `&p` of a pointer local is no object's address */
{
    struct V *p = (struct V *)q;
    (&p)[0]->data = grow(0, 4);
    return p->data;
}
