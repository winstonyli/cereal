/* The address of an inline record or integer member (`&p->m`, `&p[i].m`, `&s.m`) is a pointer value: a window on the member's bytes of the
 * parent, indexed by the parent's element, owning no storage (docs/PROVE_WINDOW_PLAN.md).  It is bound to a local, read and written through, and
 * given to a callee, and what is read through it agrees with the parent's own access. */
struct M { int a; int b; };
struct N { struct M m; int c; };
struct NN { int z; struct N n; };
struct R2 { struct M m; struct M m2; };
struct Q { int *ptr; int x; };
struct RQ { int k; struct Q q; struct Q q2; };
struct PP { struct N *e; };
union U2 { int i; int *p; };
struct HU { int k; union U2 u; int z; };
struct FL { float f; double d; };
struct HF { int k; struct FL f; };
struct PK { char c; int i; } __attribute__((packed));
struct WPK { int k; struct PK pk; struct PK pk2; };
struct RECS { int n; struct M recs[4]; };
struct N *mk(void);
void die(void) __attribute__((noreturn));
#pragma cereal requires $len(v) == 1
void req1(struct M *v);
#pragma cereal requires $len(v) == 2
void req2(struct M *v);
#pragma cereal requires $len(a) == 1 && $len(b) == 1
void two(struct M *a, struct M *b);
#pragma cereal requires $len(a) == 1 && $len(b) == 1
void twoQ(struct Q *a, int *b);
#pragma cereal requires $len(a) == 1 && $len(b) == 1
void twoI(int *a, int *b);
#pragma cereal requires $len(a) == 1 && $len(b) == 1
void twoNM(struct N *a, struct M *b);
#pragma cereal requires $len(u) >= 1
void unreq(union U2 *u);
#pragma cereal requires $len(d) >= 1
void fltreq(double *d);
#pragma cereal requires $len(a) == 1
void one(void *a);
#pragma cereal requires $len(v) >= 1
void gM(struct M *v);

/* (a) proved: a store through the window is read through the parent */
int a_bound(struct N *p)
{
#pragma cereal ensures return == 5
    struct M *w = &p->m;
    w->a = 5;
    return p->m.a;
}

/* proved: a store through the parent is read through the window */
int a_rev(struct N *p)
{
#pragma cereal ensures return == 6
    struct M *w = &p->m;
    p->m.b = 6;
    return w->b;
}

/* proved: the address of an integer member */
int a_int(struct N *p)
{
#pragma cereal ensures return == 7
    int *w = &p->m.b;
    *w = 7;
    return p->m.b;
}

/* proved: a window in a window */
int a_nest(struct NN *p)
{
#pragma cereal ensures return == 8
    struct N *n = &p->n;
    struct M *q = &n->m;
    q->b = 8;
    return p->n.m.b;
}

/* proved: the same through a pointer entry (the address of an element's member) */
int a_nest_ptr(struct NN *p, int i)
{
#pragma cereal requires i >= 0 && i < $len(p)
#pragma cereal ensures return == 9
    struct N *n = &p[i].n;
    struct M *q = &n->m;
    q->a = 9;
    return p[i].n.m.a;
}

/* proved: a local object's member */
int a_local(void)
{
#pragma cereal ensures return == 3
    struct N o;
    struct M *w = &o.m;
    w->a = 3;
    return o.m.a;
}

/* proved: two windows over one member are the same object */
int a_two(struct N *p)
{
#pragma cereal ensures return == 4
    struct M *w = &p->m;
    struct M *v = &p->m;
    w->a = 4;
    return v->a;
}

/* (b) not proved: the pointer field is read through the window with no length for it */
int b_read(struct RQ *p)
{
#pragma cereal requires $len(p) >= 1
    struct Q *w = &p->q;
    return w->ptr[0];
}

/* (c) not proved: the field is re-pointed through the parent, then read through the window (a stale cell: a new object) */
int c_repoint(struct RQ *p, int *x)
{
#pragma cereal requires $len(p) >= 1 && $len(p->q.ptr) >= 1 && $len(x) >= 1
    struct Q *w = &p->q;
    p->q.ptr = x;
    return w->ptr[0];
}

/* not proved: the reverse order */
int c_repoint_rev(struct RQ *p, int *x)
{
#pragma cereal requires $len(p) >= 1 && $len(p->q.ptr) >= 1 && $len(x) >= 1
    struct Q *w = &p->q;
    w->ptr = x;
    return p->q.ptr[0];
}

/* (d) proved: the window at element i agrees with p[i].m */
int d_agree(struct R2 *p, unsigned i)
{
#pragma cereal requires i < $len(p)
#pragma cereal ensures return == 3
    struct M *q = &p[i].m;
    q->a = 3;
    return p[i].m.a;
}

/* not proved: p[j] is another element */
int d_other(struct R2 *p, unsigned i, unsigned j)
{
#pragma cereal requires i < $len(p) && j < $len(p)
#pragma cereal ensures return == 3
    struct M *q = &p[i].m;
    q->a = 3;
    return p[j].m.a;
}

/* not proved: the element is not known to exist */
int d_unb(struct R2 *p, unsigned i)
{
    struct M *q = &p[i].m;
    q->a = 3;
    return q->a;
}

/* refused: a member is one object, not an array of them */
int d_plus1(struct R2 *p)
{
#pragma cereal requires $len(p) >= 1
    struct M *q = &p->m;
    return (q + 1)->a;
}

int d_idx1(struct R2 *p)
{
#pragma cereal requires $len(p) >= 1
    struct M *q = &p->m;
    return q[1].a;
}

/* refused: a slice of two member windows */
int d_slice(struct R2 *p)
{
#pragma cereal requires $len(p) >= 1
    int *q = &p->m.a;
    int *r = &p->m2.a;
    int s = 0;
    for (int k = 0; k < 3; k++) {
#pragma cereal invariant q[0:1] == r[0:1]
        s += k;
    }
    return s;
}

/* proved: a window is one element for a callee that wants exactly one */
void d_len1(struct R2 *p, unsigned i)
{
#pragma cereal requires i < $len(p)
    struct M *q = &p[i].m;
    req1(q);
}

/* not proved: the callee wants two */
void d_len2(struct R2 *p, unsigned i)
{
#pragma cereal requires i < $len(p)
    struct M *q = &p[i].m;
    req2(q);
}

/* (e) refused: a window formed in a loop over a call's result, read after the back edge */
int e_loop(int n)
{
    int s = 0;
    struct M *w;
    for (int k = 0; k < n; k++) {
        struct N *c = mk();
        if (k > 0)
            s += w->a;
        w = &c->m;
    }
    return s;
}

/* not proved: a store through the window beside a direct read of the leaf in one expression */
int e_unseq(struct N *p)
{
#pragma cereal requires $len(p) >= 1
    struct M *w = &p->m;
    return (w->a = 4) + p->m.a;
}

/* proved: the store behind a noreturn call never reaches the read */
int e_noret(struct N *p, int c)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
    struct M *w = &p->m;
    p->m.a = 1;
    if (c) {
        w->a = 2;
        die();
    }
    return p->m.a;
}

/* not proved: without the noreturn call the store reaches the read */
int e_noret_bad(struct N *p, int c)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 2
    struct M *w = &p->m;
    p->m.a = 1;
    if (c) {
        w->a = 2;
    }
    return p->m.a;
}

/* not proved: the pointer field's length is unknown, so the element is not known to exist */
int e_unk(struct PP *pp)
{
#pragma cereal requires $len(pp) >= 1
    struct M *w = &pp->e->m;
    return w->a;
}

/* proved: with its length known */
int e_unk_ok(struct PP *pp)
{
#pragma cereal requires $len(pp) >= 1 && $len(pp->e) >= 1
    struct M *w = &pp->e->m;
    return w->a;
}

/* (f) refused: a window and its home */
void f_home(struct N *p)
{
#pragma cereal requires $len(p) >= 1
    struct M *w = &p->m;
    twoNM(p, w);
}

/* refused: a window and a window inside it */
void f_nested(struct NN *p)
{
#pragma cereal requires $len(p) >= 1
    struct N *n = &p->n;
    struct M *m = &n->m;
    twoNM(n, m);
}

/* refused: a window beside a pointer field under it */
void f_ptr(struct RQ *p)
{
#pragma cereal requires $len(p) >= 1 && $len(p->q.ptr) >= 1
    struct Q *w = &p->q;
    int *x = p->q.ptr;
    twoQ(w, x);
}

/* refused: two windows over one member */
void f_same(struct R2 *p)
{
#pragma cereal requires $len(p) >= 1
    struct M *a = &p->m;
    struct M *b = &p->m;
    two(a, b);
}

/* proved: two disjoint members */
void f_disj(struct R2 *p)
{
#pragma cereal requires $len(p) >= 1
    struct M *a = &p->m;
    struct M *b = &p->m2;
    two(a, b);
}

/* proved: two disjoint integer members */
void f_disj_int(struct M *p)
{
#pragma cereal requires $len(p) >= 1
    int *a = &p->a;
    int *b = &p->b;
    twoI(a, b);
}

/* (g) a member the model holds neither as a record nor as an integer (a union, a float) is a window with a value and no contents: it is given to a
 * callee that takes its type and compared, and any access through it is refused (the home may hold a leaf at that offset) */
/* proved: a union member's address given to a callee that takes the union */
void g_union_ok(struct HU *p)
{
#pragma cereal requires $len(p) >= 1
    unreq(&p->u);
}

/* proved: a float member's address given to a callee that takes a double */
void g_float_ok(struct HF *p)
{
#pragma cereal requires $len(p) >= 1
    fltreq(&p->f.d);
}

/* proved: the same through a bound local */
void g_float_local(struct HF *p)
{
#pragma cereal requires $len(p) >= 1
    double *d = &p->f.d;
    fltreq(d);
}

/* refused: a callee that takes void * is no match for the member's type */
void g_union_void(struct HU *p)
{
#pragma cereal requires $len(p) >= 1
    one(&p->u);
}

/* refused: the same for a float member */
void g_float_void(struct HF *p)
{
#pragma cereal requires $len(p) >= 1
    one(&p->f.d);
}

/* refused: a read through a value-only window */
double g_float_read(struct HF *p)
{
#pragma cereal requires $len(p) >= 1
    double *d = &p->f.d;
    return *d;
}

/* refused: a read and a write through a union member's window */
int g_union_read(struct HU *p)
{
#pragma cereal requires $len(p) >= 1
    union U2 *u = &p->u;
    return u->i;
}

int g_union_write(struct HU *p)
{
#pragma cereal requires $len(p) >= 1
    union U2 *u = &p->u;
    u->i = 3;
    return p->k;
}

/* refused: `*q = *s` copies packed members whose leaves the function also reads and writes directly */
int g_packed_copy(struct WPK *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
    struct PK *q = &p->pk;
    struct PK *s = &p->pk2;
    p->pk.i = 1;
    p->pk2.i = 2;
    *q = *s;
    return p->pk.i;
}

/* (h) the (f) pairs written in the argument, a member address being an ordinary pointer argument */
/* refused: a window and its home */
void h_home(struct N *p)
{
#pragma cereal requires $len(p) >= 1
    twoNM(p, &p->m);
}

/* refused: a window and a window inside it */
void h_nested(struct NN *p)
{
#pragma cereal requires $len(p) >= 1
    twoNM(&p->n, &p->n.m);
}

/* refused: a window beside a pointer field under it */
void h_ptr(struct RQ *p)
{
#pragma cereal requires $len(p) >= 1 && $len(p->q.ptr) >= 1
    twoQ(&p->q, p->q.ptr);
}

/* refused: two windows over one member */
void h_same(struct M *p)
{
#pragma cereal requires $len(p) >= 1
    twoI(&p->a, &p->a);
}

/* proved: two disjoint members */
void h_disj(struct R2 *p)
{
#pragma cereal requires $len(p) >= 1
    two(&p->m, &p->m2);
}

void h_disj_int(struct M *p)
{
#pragma cereal requires $len(p) >= 1
    twoI(&p->a, &p->b);
}

/* not proved: the callee wants one struct at the pointer's index, which an unbounded j does not reach */
void h_idx(struct RECS *p, unsigned j)
{
    gM(p->recs + j);
}

/* proved: with j below the array's length */
void h_idx_ok(struct RECS *p, unsigned j)
{
#pragma cereal requires $len(p) >= 1 && j < 4
    gM(p->recs + j);
}

#pragma cereal requires $len(a) == 1 && $len(b) == 1
void twoMI(struct M *a, int *b);
/* refused: a struct window beside the window of its first integer member, which starts at the same byte */
void h_first_int(struct N *p)
{
#pragma cereal requires $len(p) >= 1
    twoMI(&p->m, &p->m.a);
}
