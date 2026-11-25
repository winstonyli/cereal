/* A self-referential field is a distinct object (bit 6): the write through it is not seen as aliasing c. */
struct C { int nn; struct C *self; };
int self_cycle(struct C *c)
{
#pragma cereal requires $len(c->self) >= 1
#pragma cereal ensures return == 0
    c->nn = 0;
    c->self->nn = 1;
    return c->nn;
}
