/* A non-integer initialiser kid that reads through a pointer owes a bounds goal it cannot be given: refused, referenced or not (L1 review); a record copy (struct_kid, deref_kid) is split into integer reads and owes its goals. */
struct S { int len; int cap; };
struct N { int *p; int d; };
int struct_kid(struct S *p)
{
    struct S t = p[100];
    return 0;
}
int ptr_kid(struct N *q)
{
    struct N n = {q[7].p, 0};
    return 0;
}
int deref_kid(struct S *p)
{
    struct S t = *p;
    return 0;
}
