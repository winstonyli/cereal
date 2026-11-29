struct S { int *buf; int x; };
int clobber(struct S *s);
int pure(int k);

/* T: R  int-field read hoisted out of a statement expression ahead of a call that may change the field: a[100] is reachable */
int i1(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal requires s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + clobber(s);
    if (u != 0) return a[100];
    return t;
}
/* T: R  same with the call in the stmt expr and the read as the sibling: the read may come first or last */
int i2(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal requires s->x == 0
    int u = 0;
    int t = s->x + ({ u = clobber(s); 1; });
    if (t != 0) return a[100];
    return u;
}
/* T: R  plain operands (no statement expression), the existing guard */
int i3(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal requires s->x == 0
    int t = s->x + clobber(s);
    if (t != 0) return a[100];
    return 0;
}
/* T: D  a statement expression with no call anywhere near: no order issue */
int i4(struct S *s, int *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal requires s->x == 0
    int u = 0;
    int t = ({ u = s->x; 1; }) + pure(3);
    if (u != 0) return a[100];
    return t;
}
