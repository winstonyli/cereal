/* A statement expression's statements run ahead of the operation that holds it; their accesses and marks join the operand that loads
 * its register (x1 T3), so a read beside a call that may write it is poisoned (base proved the first two reads safe, a[100] is
 * reachable). */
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
/* a callee given no pointer may still write s->x (through an alias it kept, as the havoc after a call assumes): u reads a fresh
 * value, so a[100] is not proved unreachable (r1, 2026-12-04; it proved before) */
int no_effect(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal requires s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + pure(3);
    if (u != 0) return a[100];
    return t;
}
