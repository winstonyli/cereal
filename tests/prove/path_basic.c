/* A pointer field of a pointer parameter is an allocation of its own (docs/PROVE_PATH_ALLOCS_PLAN.md): its length is a free variable a requires may state. */
struct N { int kind; int next; };
struct C { int nn; int *nodes; struct N *recs; char *buf; };
struct D { struct C in; int k; };
struct Q { int f; };
struct R { struct Q *q; int k; };

int path_index(struct C *c, int i)
{
#pragma cereal requires $len(c->nodes) >= 4
#pragma cereal requires 0 <= i && i < 4
    return c->nodes[i];
}
int path_spec_len(struct C *c, int i)
{
#pragma cereal requires 0 <= i && i < c->nn && $len(c->nodes) >= c->nn
    return c->nodes[i];
}
int path_nospec(struct C *c, int i)
{
#pragma cereal requires 0 <= i
    return c->nodes[i];
}
int path_rec_const0(struct C *c)
{
    return c->recs[0].kind;
}
int path_rec_ok(struct C *c, int i)
{
#pragma cereal requires 0 <= i && i < 3 && $len(c->recs) >= 3
    return c->recs[i].next;
}
int path_parent_valid(struct R *r)
{
    return r->q->f;
}
int path_two_params(struct C *c, struct C *d)
{
#pragma cereal requires $len(c->nodes) >= 1 && $len(d->nodes) >= 1
    c->nodes[0] = 1;
    d->nodes[0] = 2;
    return c->nodes[0];
}
int path_int_field(struct C *c)
{
#pragma cereal requires $len(c->buf) >= 2 && $len(c->nodes) >= 2
    c->buf[1] = 'x';
    return c->nodes[1];
}
int path_nested(struct D *d)
{
#pragma cereal requires $len(d->in.nodes) >= 1
    return d->in.nodes[0];
}
