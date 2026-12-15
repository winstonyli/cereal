/* A self-referential field may be the struct itself (a cyclic struct is legal): the write through it may be the write to c->nn, so `return == 0` is not proved. */
struct C { int nn; struct C *self; };
int self_cycle(struct C *c)
{
#pragma cereal requires $len(c->self) >= 1
#pragma cereal ensures return == 0
    c->nn = 0;
    c->self->nn = 1;
    return c->nn;
}
