/* A struct stored by value is one store per leaf (docs/PROVE_STRUCT_COPY_PLAN.md, S1-S4, task T2).  Each case is a true and a false
 * twin (`_true`, `_false`) unless the name gives the verdict: `_refused` is a shape the prover refuses (today's text), `_left` a copy
 * the split leaves alone (an operand, a register root), `_proves` a case with one verdict.  A false twin claims what the copy does not
 * give, and several are what a wrong split would prove (an address read again after the first leaf, an address evaluated once per
 * leaf).  Names follow the plan's list:
 *   win_, unk_    through a window both ways, at an unknown index
 *   aij_, self_   a[i] = a[j], *p = *p (C allows only exact overlap or none; a partly overlapping cast view is refused)
 *   nest_, empty_, mix_, m65_   a nested record, an empty one, _Bool/enum/mixed widths, 65 members
 *   init_, unnamed_             a local initialised from a record, either side modified; a local nothing names
 *   loop_                       a loop that copies, a requires on the destination's entry value read after it
 *   eff_                        a destination address with a side effect, the claim on k
 *   dadr_, sadr_                state pinned by a guard; the destination's or the source's address reads a member the copy writes
 *   wid_                        members of another width read before and after (a cast view of a member is refused)
 *   ptr_                        a pointer member first, middle, last and alone (a pointer's value is not observable: the claims are
 *                               on the integer members and on the bounds)
 *   pload_, alias_, paddr_      a load through a copied pointer; an alias bound before the copy; a pointer read in an address
 *   cm_, va_, rt_               a comma, a va_arg, a record-typed call in an address
 *   op_, reg_, rf_              each operand form, a register-rooted lvalue, every record refusal of S1 */
#include <stdarg.h>

struct R { int i; int j; };
struct N { int a; struct R r; int z; };
struct E { };
struct ER { int i; struct E e; };
enum Col { RED, GREEN = 5 };
struct M { _Bool b; enum Col e; char c; short s; long l; unsigned char u; };
struct S3 { char c; short s; int i; };
struct Q { int n; int v; };
struct H { int n; struct R a[4]; };
#define M8(x) int x##0, x##1, x##2, x##3, x##4, x##5, x##6, x##7;
struct B65 { M8(a) M8(b) M8(c) M8(d) M8(e) M8(f) M8(g) M8(h) int z; };
struct PF { int *p; int a; };
struct PM { int a; int *p; int b; };
struct PL { int a; int *p; };
struct PA { int *p; };
struct T { struct T *self; int a; };

/* ---- windows ---- */
int win_in_true(struct R *d, struct R *s)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 1
#pragma cereal ensures return == 1
    struct R *w = &d[2];
    *w = *s;
    return d[2].i == s->i && d[2].j == s->j;
}
int win_in_false(struct R *d, struct R *s)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 1
#pragma cereal ensures return == 1
    struct R *w = &d[2];
    *w = *s;
    return d[2].i == s->j && 1;
}
int win_out_true(struct R *d, struct R *s)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 1
#pragma cereal ensures return == 1
    struct R *w = &d[2];
    *s = *w;
    return s->i == d[2].i && s->j == d[2].j;
}
int win_out_false(struct R *d, struct R *s)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 1
#pragma cereal ensures return == 1
    struct R *w = &d[2];
    *s = *w;
    return s->i == d[3].i && 1;
}
/* an unknown index, the destination and the source */
int unk_dst_true(struct R *d, struct R *s, unsigned k)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 1 && k < 4
#pragma cereal ensures return == 1
    d[k] = *s;
    return d[k].i == s->i && d[k].j == s->j;
}
int unk_dst_false(struct R *d, struct R *s, unsigned k)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 1 && k < 4
#pragma cereal ensures return == 1
    d[k] = *s;
    return d[0].i == s->i && 1;     /* k is not 0 */
}
int unk_src_true(struct R *d, struct R *s, unsigned k)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 1 && k < 4
#pragma cereal ensures return == 1
    *s = d[k];
    return s->i == d[k].i && s->j == d[k].j;
}
int unk_src_false(struct R *d, struct R *s, unsigned k)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 1 && k < 4
#pragma cereal ensures return == 1
    *s = d[k];
    return s->i == d[0].i && 1;     /* k is not 0 */
}

/* ---- overlap ---- */
int aij_true(struct R *a, unsigned i, unsigned j)
{
#pragma cereal requires $len(a) >= 4 && i < 4 && j < 4
#pragma cereal ensures return == 1
    a[i] = a[j];
    return a[i].i == a[j].i && a[i].j == a[j].j;        /* i == j leaves both as they were */
}
int aij_false(struct R *a, unsigned i, unsigned j)
{
#pragma cereal requires $len(a) >= 4 && i < 4 && j < 4
#pragma cereal ensures return == 1
    a[i] = a[j];
    return a[i].i == a[j].j && 1;
}
int self_true(struct R *d)
{
#pragma cereal ensures return == 1
    int o = d->i, q = d->j;
    *d = *d;
    return d->i == o && d->j == q;
}
int self_false(struct R *d)
{
#pragma cereal ensures return == 1
    *d = *d;
    return d->i == d->j && 1;
}
/* a cast view that overlaps partly: refused as today (6.5.16.1p3 allows exact overlap or none) */
int ov_part_refused(struct R *d)
{
#pragma cereal requires $len(d) >= 4
#pragma cereal ensures return == 1
    *(struct R *)((int *)d + 1) = *d;
    return 1;
}

/* ---- records ---- */
int nest_true(struct N *d, struct N *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->a == s->a && d->r.i == s->r.i && d->r.j == s->r.j && d->z == s->z;
}
int nest_false(struct N *d, struct N *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->r.i == s->r.j && 1;
}
/* a record member copied on its own */
int nest_sub_true(struct N *d, struct N *s)
{
#pragma cereal ensures return == 1
    d->r = s->r;
    return d->r.i == s->r.i && d->r.j == s->r.j;
}
int nest_sub_false(struct N *d, struct N *s)
{
#pragma cereal ensures return == 1
    d->r = s->r;
    return d->z == s->z && 1;       /* z is not written */
}
/* an empty record's copy is left alone and refused (zero stores would drop the goals of its addresses; empty_div_refused below) */
int empty_true(struct E *d, struct E *s, int *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
    *p = 5;
    *d = *s;
    return *p == 5 && 1;
}
int empty_false(struct E *d, struct E *s, int *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
    *p = 5;
    *d = *s;
    return *p == 6 && 1;
}
int empty_mem_true(struct ER *d, struct ER *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->i == s->i && 1;
}
int empty_mem_false(struct ER *d, struct ER *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->i == s->i + 1 && 1;
}
int mix_true(struct M *d, struct M *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->b == s->b && d->e == s->e && d->c == s->c && d->s == s->s && d->l == s->l && d->u == s->u;
}
int mix_false(struct M *d, struct M *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->u == s->c && 1;       /* unsigned char against char */
}
int m65_true(struct B65 *d, struct B65 *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->a0 == s->a0 && d->h7 == s->h7 && d->z == s->z;
}
int m65_false(struct B65 *d, struct B65 *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->z == s->h7 && 1;
}
/* members of three widths: a char read into an int before the copy, the narrower members after it */
int wid_true(struct S3 *d, struct S3 *s)
{
#pragma cereal ensures return == 1
    int o = d->c;
    *d = *s;
    return d->c == s->c && d->s == s->s && d->i == s->i && (o == o);
}
int wid_false(struct S3 *d, struct S3 *s)
{
#pragma cereal ensures return == 1
    int o = d->c;
    *d = *s;
    return d->c == o && 1;
}
/* a cast view of a member at another width is outside the subset, with or without the copy */
int wid_view_refused(struct R *d, struct R *s)
{
#pragma cereal ensures return == 1
    short *h = (short *)&d->i;
    *d = *s;
    return *h == (short)s->i && 1;
}

/* ---- locals ---- */
/* the source is read at the declaration: t keeps what *s held then */
int init_src_true(struct R *s)
{
#pragma cereal ensures return == 1
    int o = s->i;
    struct R t = *s;
    s->i = 0;
    return t.i == o && t.j == s->j;
}
int init_src_false(struct R *s)
{
#pragma cereal ensures return == 1
    struct R t = *s;
    s->i = 0;
    return t.i == s->i && 1;
}
/* the local is modified: the source is not */
int init_dst_true(struct R *s)
{
#pragma cereal ensures return == 1
    struct R t = *s;
    t.i = 0;
    return t.j == s->j && s->i == s->i;
}
int init_dst_false(struct R *s)
{
#pragma cereal ensures return == 1
    struct R t = *s;
    t.i = 0;
    return t.i == s->i && 1;
}
/* a local nothing names still reads the source: its bounds are goals */
int unnamed_true(struct R *s)
{
#pragma cereal requires $len(s) >= 3
#pragma cereal ensures return == 1
    struct R t = s[2];
    return 1;
}
int unnamed_false(struct R *s)
{
#pragma cereal ensures return == 1
    struct R t = s[2];
    return 1;
}

/* ---- a loop that copies ---- */
/* the destination is another array, e: d->i keeps its entry value (a loop's stores are havoced per array, not per element, so a
 * different element of d would not do) */
int loop_true(struct R *d, struct R *e, struct R *s, unsigned n)
{
#pragma cereal requires $len(e) >= 2 && n <= 4 && d->i == 5
#pragma cereal ensures return == 1
    unsigned k;
    for (k = 0; k < n; k++) {
#pragma cereal invariant k <= n
        e[1] = *s;
    }
    return d->i == 5 && 1;
}
/* the destination is d[0]: its entry value is gone when n > 0 */
int loop_false(struct R *d, struct R *s, unsigned n)
{
#pragma cereal requires $len(d) >= 2 && n <= 4 && d->i == 5
#pragma cereal ensures return == 1
    unsigned k;
    for (k = 0; k < n; k++) {
#pragma cereal invariant k <= n
        d[0] = *s;
    }
    return d->i == 5 && 1;
}

/* ---- an address evaluated once ---- */
int eff_true(struct R *d, struct R *s, int k)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 4 && k >= 0 && k < 100
#pragma cereal ensures return == 1
    int k0 = k;
    d[k++ & 3] = s[3];
    return k == k0 + 1 && d[k0 & 3].i == s[3].i && d[k0 & 3].j == s[3].j;
}
int eff_false(struct R *d, struct R *s, int k)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 4 && k >= 0 && k < 100
#pragma cereal ensures return == 1
    int k0 = k;
    d[k++ & 3] = s[3];
    return k == k0 + 2 && 1;        /* what an address evaluated once per leaf would give */
}

/* ---- an address that reads a member the copy writes; the state is pinned so a second reading would differ ---- */
int dadr_arr_true(struct R *a, struct R *s)
{
#pragma cereal requires $len(a) >= 4 && $len(s) >= 1
#pragma cereal ensures return == 1
    if (a[0].i != 0 || s->i != 1 || s->j != 7) return 1;
    a[a[0].i & 3] = *s;
    return a[0].i == 1 && a[0].j == 7;
}
int dadr_arr_false(struct R *a, struct R *s)
{
#pragma cereal requires $len(a) >= 4 && $len(s) >= 1
#pragma cereal ensures return == 1
    if (a[0].i != 0 || s->i != 1 || s->j != 7) return 1;
    a[a[0].i & 3] = *s;
    return a[1].j == 7 && 1;        /* what a second reading of a[0].i would write */
}
int dadr_ptr_true(struct Q *p, struct Q *s)
{
#pragma cereal requires $len(p) >= 4 && $len(s) >= 1
#pragma cereal ensures return == 1
    if (p->n != 0 || s->n != 1 || s->v != 7) return 1;
    p[p->n] = *s;
    return p->n == 1 && p->v == 7;
}
int dadr_ptr_false(struct Q *p, struct Q *s)
{
#pragma cereal requires $len(p) >= 4 && $len(s) >= 1
#pragma cereal ensures return == 1
    if (p->n != 0 || s->n != 1 || s->v != 7) return 1;
    p[p->n] = *s;
    return p[1].v == 7 && 1;
}
int dadr_loc_true(struct R *s)
{
#pragma cereal requires $len(s) >= 1
#pragma cereal ensures return == 1
    struct R l[4];
    l[0].i = 0; l[0].j = 0; l[1].i = 0; l[1].j = 0; l[2].i = 0; l[2].j = 0; l[3].i = 0; l[3].j = 0;
    if (s->i != 1 || s->j != 7) return 1;
    l[l[0].i & 3] = *s;
    return l[0].i == 1 && l[0].j == 7;
}
int dadr_loc_false(struct R *s)
{
#pragma cereal requires $len(s) >= 1
#pragma cereal ensures return == 1
    struct R l[4];
    l[0].i = 0; l[0].j = 0; l[1].i = 0; l[1].j = 0; l[2].i = 0; l[2].j = 0; l[3].i = 0; l[3].j = 0;
    if (s->i != 1 || s->j != 7) return 1;
    l[l[0].i & 3] = *s;
    return l[1].j == 7 && 1;
}
int dadr_mem_true(struct H *h, struct R *s)
{
#pragma cereal requires $len(s) >= 1
#pragma cereal ensures return == 1
    if (h->a[0].i != 0 || s->i != 1 || s->j != 7) return 1;
    h->a[h->a[0].i & 3] = *s;
    return h->a[0].i == 1 && h->a[0].j == 7;
}
int dadr_mem_false(struct H *h, struct R *s)
{
#pragma cereal requires $len(s) >= 1
#pragma cereal ensures return == 1
    if (h->a[0].i != 0 || s->i != 1 || s->j != 7) return 1;
    h->a[h->a[0].i & 3] = *s;
    return h->a[1].j == 7 && 1;
}
/* the source's address: a[0] = a[a[0].i + 1] reads a[1] = {2, 7}; a second reading of a[0].i would pick a[3] for .j */
int sadr_arr_true(struct R *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal ensures return == 1
    if (a[0].i != 0 || a[1].i != 2 || a[1].j != 7) return 1;
    a[0] = a[a[0].i + 1];
    return a[0].i == 2 && a[0].j == 7;
}
int sadr_arr_false(struct R *a)
{
#pragma cereal requires $len(a) >= 4
#pragma cereal ensures return == 1
    if (a[0].i != 0 || a[1].i != 2 || a[1].j != 7) return 1;
    a[0] = a[a[0].i + 1];
    return a[0].j == a[3].j && 1;
}
int sadr_ptr_true(struct Q *p)
{
#pragma cereal requires $len(p) >= 4
#pragma cereal ensures return == 1
    if (p[0].n != 0 || p[1].n != 2 || p[1].v != 7) return 1;
    p[0] = p[p->n + 1];
    return p->n == 2 && p->v == 7;
}
int sadr_ptr_false(struct Q *p)
{
#pragma cereal requires $len(p) >= 4
#pragma cereal ensures return == 1
    if (p[0].n != 0 || p[1].n != 2 || p[1].v != 7) return 1;
    p[0] = p[p->n + 1];
    return p->v == p[3].v && 1;
}
int sadr_loc_true(void)
{
#pragma cereal ensures return == 1
    struct R l[4];
    l[0].i = 0; l[0].j = 0; l[1].i = 2; l[1].j = 7; l[2].i = 0; l[2].j = 0; l[3].i = 0; l[3].j = 5;
    l[0] = l[l[0].i + 1];
    return l[0].i == 2 && l[0].j == 7;
}
int sadr_loc_false(void)
{
#pragma cereal ensures return == 1
    struct R l[4];
    l[0].i = 0; l[0].j = 0; l[1].i = 2; l[1].j = 7; l[2].i = 0; l[2].j = 0; l[3].i = 0; l[3].j = 5;
    l[0] = l[l[0].i + 1];
    return l[0].j == l[3].j && 1;
}
int sadr_mem_true(struct H *h)
{
#pragma cereal ensures return == 1
    if (h->a[0].i != 0 || h->a[1].i != 2 || h->a[1].j != 7) return 1;
    h->a[0] = h->a[h->a[0].i + 1];
    return h->a[0].i == 2 && h->a[0].j == 7;
}
int sadr_mem_false(struct H *h)
{
#pragma cereal ensures return == 1
    if (h->a[0].i != 0 || h->a[1].i != 2 || h->a[1].j != 7) return 1;
    h->a[0] = h->a[h->a[0].i + 1];
    return h->a[0].j == h->a[3].j && 1;
}

/* ---- pointer members: first, middle, last, alone.  A pointer's value cannot be compared, so the claims are on the integer members and
 * on the bounds of the access ---- */
int ptr_first_true(struct PF *d, struct PF *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->a == s->a && 1;
}
int ptr_first_false(struct PF *d, struct PF *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->a == 0 && 1;
}
int ptr_mid_true(struct PM *d, struct PM *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->a == s->a && d->b == s->b;
}
int ptr_mid_false(struct PM *d, struct PM *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->a == s->b && 1;
}
int ptr_last_true(struct PL *d, struct PL *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->a == s->a && 1;
}
int ptr_last_false(struct PL *d, struct PL *s)
{
#pragma cereal ensures return == 1
    *d = *s;
    return d->a == 0 && 1;
}
int ptr_alone_true(struct PA *d, struct PA *s)
{
#pragma cereal requires $len(d) >= 4
#pragma cereal ensures return == 1
    d[3] = *s;
    return 1;
}
int ptr_alone_false(struct PA *d, struct PA *s)
{
#pragma cereal ensures return == 1
    d[3] = *s;
    return 1;
}
/* a load through a copied pointer reads a stale cell, which gives a new object (cell_read): directly, through a window (the destination is
 * d[1]; the cell is shared by every struct PF, so d->p is stale too) and at a loop head */
int pload_false(struct PF *d, struct PF *s)
{
#pragma cereal requires $len(s->p) >= 1 && $len(d->p) >= 1
#pragma cereal ensures return == 1
    *d = *s;
    return *d->p == 0 && 1;
}
int pload_win_false(struct PF *d, struct PF *s)
{
#pragma cereal requires $len(d) >= 4 && $len(s->p) >= 1 && $len(d->p) >= 1
#pragma cereal ensures return == 1
    d[1] = *s;
    return *d->p == 0 && 1;
}
int pload_loop_true(struct PF *d, struct PF *s, unsigned n)
{
#pragma cereal requires $len(s->p) >= 1 && $len(d->p) >= 1 && n <= 4
#pragma cereal ensures return == 1
    int x = 0;
    unsigned k;
    for (k = 0; k < n; k++) {
#pragma cereal invariant k <= n
        x = *d->p;
        *d = *s;
    }
    return x == x && 1;
}
/* an alias bound before the copy: q is the old cell's allocation, which may be d->a itself (d->p == &d->a), so the copy may change *q: not proved */
int alias_proves(struct PF *d, struct PF *s)
{
#pragma cereal requires $len(d->p) >= 1 && $len(s) >= 1
#pragma cereal ensures return == 1
    int *q = d->p;
    int v = *q;
    *d = *s;
    return *q == v && 1;
}
int alias_false(struct PF *d, struct PF *s)
{
#pragma cereal requires $len(d->p) >= 1 && $len(s) >= 1
#pragma cereal ensures return == 1
    int *q = d->p;
    int v = *q;
    *d = *s;
    return *q == v + 1 && 1;
}
/* a pointer read in an address.  The source's address reads the cell the copy overwrites (the destination is *t): refused. */
int paddr_src_refused(struct T *t)
{
#pragma cereal requires $len(t->self) >= 1
#pragma cereal ensures return == 1
    *t = *t->self;
    return 1;
}
/* The destination's address reads t->self, which may be t itself (a cyclic struct is legal): the copy's stores may re-point t->self between the
 * leaf stores and the address is read again, stale, so the later leaves go to a new object (cell_read) and their bounds are not proved
 * (paddr_dst_*: sound, weaker than C, which reads the address once); bound first (paddr_bound_*), the address is read once
 * and the twins are decided on the stores alone.  An integer read in an address (d[*d->p & 3]) is hoisted, so it too is read once. */
int paddr_bound_true(struct T *t, struct T *s)
{
#pragma cereal requires $len(t->self) >= 1
#pragma cereal ensures return == 1
    struct T *d = t->self;
    *d = *s;
    return d->a == s->a && 1;
}
int paddr_bound_false(struct T *t, struct T *s)
{
#pragma cereal requires $len(t->self) >= 1
#pragma cereal ensures return == 1
    struct T *d = t->self;
    int a0 = d->a;
    *d = *s;
    return d->a == a0 && 1;
}
int paddr_dst_true(struct T *t, struct T *s)
{
#pragma cereal requires $len(t->self) >= 1
#pragma cereal ensures return == 1
    *t->self = *s;
    return 1;
}
int paddr_dst_false(struct T *t, struct T *s)
{
#pragma cereal requires $len(t->self) >= 1
#pragma cereal ensures return == 1
    int a0 = t->self->a;
    *t->self = *s;
    return t->self->a == a0 && 1;
}
int paddr_int_true(struct PF *d, struct PF *s)
{
#pragma cereal requires $len(d) >= 4 && $len(d->p) >= 1 && $len(s) >= 1
#pragma cereal ensures return == 1
    d[*d->p & 3] = *s;
    return 1;
}
int paddr_int_false(struct PF *d, struct PF *s)
{
#pragma cereal requires $len(d) >= 4 && $len(d->p) >= 1 && $len(s) >= 1
#pragma cereal ensures return == 1
    int k = *d->p & 3;
    int a0 = d[k].a;
    d[*d->p & 3] = *s;
    return d[k].a == a0 && 1;
}

/* ---- a comma, a va_arg, a record-typed call in an address: refused ---- */
int cm1_refused(struct R *d, int k)
{
#pragma cereal requires $len(d) >= 4 && k >= 0 && k < 3
#pragma cereal ensures return == 1
    d[(k, 1)] = d[(k, 2)];
    return d[1].i == d[2].i && d[1].j == d[2].j;
}
/* a hoisted store would run before the division: d[(100 / k, k = 1, 0)] with k == 0 divides by zero */
int cm2_refused(struct R *d, int k)
{
#pragma cereal requires $len(d) >= 4 && k >= 0 && k < 3
#pragma cereal ensures return == 1
    d[(100 / k, k = 1, 0)] = d[2];
    return d[0].i == d[2].i && d[0].j == d[2].j;
}
int va_dst_refused(struct R *a, int n, ...)
{
    va_list ap;
    va_start(ap, n);
    a[va_arg(ap, int) & 3] = a[0];
    va_end(ap);
    return a[1].i;
}
int va_src_refused(struct R *a, int n, ...)
{
    va_list ap;
    va_start(ap, n);
    a[0] = a[va_arg(ap, int) & 3];
    va_end(ap);
    return 1 / (a[0].i - a[0].i + 1);
}
struct R mkr(int);
int rt_dst_refused(struct R *s, int k)
{
    s[mkr(k).i & 3] = s[0];
    return s[1].i;
}
int rt_src_refused(struct R *s, int k)
{
    s[0] = s[mkr(k).i & 3];
    return 1 / (s[0].i - s[0].i + 1);
}

/* ---- operand forms and register roots: left alone, refused as today ---- */
int op_void_left(struct R *d, struct R *s)
{
    (void)(*d = *s);
    return 0;
}
int op_cond_left(struct R *d, struct R *s, int c)
{
    c ? (void)(*d = *s) : (void)0;
    return 0;
}
int op_chain_left(struct R *d, struct R *e, struct R *s)
{
    *d = *e = *s;
    return 0;
}
int op_value_left(struct R *d, struct R *s)
{
    return (*d = *s).i;
}
int op_init_left(struct R *s)
{
    struct { struct R r; } w = { *s };
    return w.r.i;
}
int reg_src_left(struct R *d, struct R *a, struct R *b, int c)
{
    *d = c ? *a : *b;
    return 0;
}
int reg_init_left(struct R *a, struct R *b, int c)
{
    struct R t = c ? *a : *b;
    return t.i;
}

/* ---- every refusal of S1: the record is left as it is ---- */
union U { int i; int j; };
struct WU { union U u; int k; };
struct P1 { char c; int i; } __attribute__((packed));
struct B { int a : 3; int b; };
struct B0 { int a; int : 0; int b; };
struct V { volatile int v; int k; };
struct VV { struct V in; int z; };
struct VP { int *volatile p; int w; };
struct AT { _Atomic int a; int w; };
struct FL { double x; int k; };
struct AR { int a[4]; int k; };
struct FX { int n; int a[]; };
int rf_union_refused(union U *d, union U *s) { *d = *s; return 0; }
int rf_member_union_refused(struct WU *d, struct WU *s) { *d = *s; return 0; }
int rf_packed_refused(struct P1 *d, struct P1 *s) { *d = *s; return 0; }
int rf_bitfield_refused(struct B *d, struct B *s) { *d = *s; return 0; }
int rf_zero_width_refused(struct B0 *d, struct B0 *s) { *d = *s; return 0; }
int rf_vol_member_refused(struct V *d, struct V *s) { *d = *s; return 0; }
int rf_vol_lvalue_refused(volatile struct R *d, struct R *s) { *d = *s; return 0; }
int rf_vol_source_refused(struct R *d, volatile struct R *s) { *d = *s; return 0; }
int rf_vol_deep_refused(struct VV *d, struct VV *s) { *d = *s; return 0; }
int rf_vol_ptr_refused(struct VP *d, struct VP *s) { *d = *s; return 0; }
int rf_atomic_refused(struct AT *d, struct AT *s) { *d = *s; return 0; }
int rf_float_refused(struct FL *d, struct FL *s) { *d = *s; return 0; }
int rf_array_refused(struct AR *d, struct AR *s) { *d = *s; return 0; }
int rf_flex_refused(struct FX *d, struct FX *s) { *d = *s; return 0; }
int rf_init_union_refused(union U *s) { union U t = *s; return t.i; }
int rf_init_vol_refused(struct V *s) { struct V t = *s; return t.k; }

/* ---- clauses the cases above pin by text only, each pinned by verdict (mutation sample of the plan's T4) ----
 * A record member that is volatile: its leaves are plain ints, so only the member's own type says volatile (sp_leaves' member test; the
 * prover would not see it on the one flat field node each leaf store gets). */
struct VM { volatile struct R in; int z; };
int rf_vol_record_member_refused(struct VM *d, struct VM *s) { *d = *s; return 0; }
/* a packed record inside a record that is not packed (sp_leaves' RF_PACKED test, reached by its recursion) */
struct PN { struct P1 in; int k; };
int rf_packed_member_refused(struct PN *d, struct PN *s) { *d = *s; return 0; }
/* a register of an empty record type (`?:` makes one): S1 leaves its stores alone, and the prover refuses the register
 * (sp_in_reg, the source and the destination test; an empty record is now refused by sp_copy's `!nl` as well) */
int reg_empty_src_left(struct E *d, struct E *a, struct E *b, int c) { *d = c ? *a : *b; return 0; }
int reg_empty_init_left(struct E *a, struct E *b, int c) { struct E t = c ? *a : *b; return 0; }
/* a va_arg in the address of an empty record's copy: refused by sp_copy's `!nl` (before it, the hoist kept the va_arg as a statement of
 * its own by sp_effect's TO_VA and the function translated).  The list is a parameter: a va_start would refuse by itself */
int va_empty_refused(va_list ap, struct E *s) { *va_arg(ap, struct E *) = *s; return 0; }
/* an empty record's copy has no stores to carry the goals of its addresses (a division, an unsequenced access) or the link from a
 * hoisted subtree to its consumer, so it is left alone and refused, as the scalar copy would be proved or owed them */
int empty_div_refused(struct E *d, struct E *s, int z)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 4
#pragma cereal ensures return == 1
    d[0] = s[1 / z];
    return 1;
}
int empty_unseq_refused(struct E *d, struct E *s, unsigned k)
{
#pragma cereal requires $len(d) >= 4 && $len(s) >= 4
#pragma cereal ensures return == 1
    d[k++ & 3] = s[k & 3];
    return 1;
}
