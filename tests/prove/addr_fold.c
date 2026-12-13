/* `(&E)->f` reads through the window of E's member, so it shares the member's array and path allocation with the direct access; the element
 * is owed where the address is formed (docs/PROVE_WINDOW_PLAN.md; docs/PROVE_CORPUS.md, "Member-address options measured"). */
struct V { int len; int cap; int *data; };
struct O { int id; struct V v; };

int rd(struct O *p)
{
    return (&p->v)->len;
}

int same(struct O *p)
{
#pragma cereal ensures return == 7
    p->v.len = 7;
    return (&p->v)->len;
}

int wr(struct O *p)
{
#pragma cereal ensures return == 3
    (&p->v)->cap = 3;
    return p->v.cap;
}

/* not proved: the store through the address is a store to the member */
int other(struct O *p)
{
#pragma cereal ensures return == 1
    p->v.len = 1;
    (&p->v)->len = 2;
    return p->v.len;
}

/* not proved: the element is owed where the address is formed */
int idx(struct O *p, int i)
{
    return (&p[i].v)->len;
}

int idx_ok(struct O *p)
{
#pragma cereal requires $len(p) >= 4
    return (&p[3].v)->len;
}

/* the pointer field behind the address is the one path allocation the direct access names */
int path(struct O *p)
{
#pragma cereal requires $len(p->v.data) >= 2
    return (&p->v)->data[1];
}

/* not proved: no length is known for the data */
int path_bare(struct O *p)
{
    return (&p->v)->data[1];
}

int local(void)
{
#pragma cereal ensures return == 5
    struct O s;
    (&s.v)->len = 5;
    return s.v.len;
}

/* proved: the address of a member is a window, so an index of it works as it does of any pointer (docs/PROVE_WINDOW_PLAN.md) */
int twice(struct O *p)
{
#pragma cereal ensures return == 9
    (&(&p->v)->cap)[0] = 9;
    return p->v.cap;
}

/* the address kept in a local is a window too: no goal is owed for the first element of a parameter */
int kept(struct O *p)
{
    struct V *q = &p->v;
    return q->len;
}
