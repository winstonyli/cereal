/* What a path allocation does not cover: an indexed element's pointer field, a cast, a store to a pointer field, a struct copy, a global beside (a copy of integer and pointer members is split into stores: struct_copy.c). */
struct N { int d; struct N *next; };
struct S { struct N *nodes; struct N s[2]; int n; };
struct In { int *p; };
struct W { struct In in; int k; };
struct X { int v; };
union U { int *p; int q; };
struct H { union U u; };
int *gp;
int elem_index(struct S *s, int i)
{
#pragma cereal requires $len(s->nodes) >= 2 && 0 <= i && i < 2
    return s->nodes[i].next->d;
}
int elem_array(struct S *s)
{
    return s->s[1].next->d;
}
int cast_field(struct S *s)
{
    return ((struct X *)s->nodes)->v;
}
int int_parent(int *p)
{
    return ((struct X *)p)->v;
}
int union_ancestor(struct H *h)
{
    return h->u.p[0];
}
int store_ptr(struct S *s)
{
    s->nodes = 0;
    return 0;
}
int incr_ptr(struct S *s)
{
    s->nodes++;
    return 0;
}
int copy_struct(struct S *s, struct S *t)
{
    *s = *t;
    return 0;
}
int copy_inner(struct W *w, struct W *v)
{
    w->in = v->in;
    return 0;
}
int global_beside(struct S *s)
{
#pragma cereal requires $len(s->nodes) >= 1
    return s->nodes[0].d + gp[0];
}
struct In3 { int n; int *p; };
struct W3 { struct In3 in; int k; };
int copy_inner_int(struct W3 *w, struct W3 *v)
{
    w->in = v->in;
    return w->in.n;
}
