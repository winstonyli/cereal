/* a getter returning a pointer field: the banner (then entry 7) did not say the result is distinct from the objects held by pointer fields */
struct C { int nn; int *nodes; };
int *getbuf2(struct C *c);
int via_getter(struct C *c)
{
#pragma cereal requires $len(c->nodes) >= 1
#pragma cereal ensures return == 1
    int *b = getbuf2(c);
    b[0] = 1;
    c->nodes[0] = 2;
    return b[0];
}
