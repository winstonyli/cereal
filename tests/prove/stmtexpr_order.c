/* A statement expression's statements run ahead of the operation that holds it, so its reads and its call are not seen as that
 * operation's operands: check the order on the tree as written (base proved the first two reads safe, a[100] is reachable). */
struct S { int *buf; int x; };
int clobber(struct S *s);
int pure(int k);

/* a field read in the statement expression, the call beside it */
int read_in(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal requires s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + clobber(s);
    if (u != 0) return a[100];
    return t;
}
/* the call in the statement expression, the read beside it */
int call_in(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal requires s->x == 0
    int u = 0;
    int t = s->x + ({ u = clobber(s); 1; });
    if (t != 0) return a[100];
    return u;
}
/* the same operands without a statement expression: s->x is poisoned by clobber (x1 T2), so a[100] is not proved */
int plain(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal requires s->x == 0
    int t = s->x + clobber(s);
    if (t != 0) return a[100];
    return 0;
}
/* a callee that touches nothing is still a call: refused (the statement-expression check, until x1 T3) */
int no_effect(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal requires s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + pure(3);
    if (u != 0) return a[100];
    return t;
}
