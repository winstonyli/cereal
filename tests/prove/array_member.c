/* An inline array member of a struct is a child allocation of its parent, at the member's byte offset, with its declared length
 * (docs/PROVE_ARRAY_MEMBER_PLAN.md).  Decaying it (`t->w`, `&t->w[i]`) gives a pointer into that child, so an index, a store, an alias and a
 * compare against NULL work like an array object's.  Two pointers compare as offsets when they are in one allocation and as a fresh Bool
 * when they are not (objects can be adjacent), so a self-pointer test (`ch->p == ch->buf`) proves nothing about either branch. */
struct T { unsigned long w[4]; int n; struct T *nx; };
struct W { int k; int tab[8]; };
struct E { struct W e[2]; };
struct F { int n; char tail[]; };
struct P { int *ptrs[4]; };
struct Ch { char *p; char buf[16]; };

unsigned long get(struct T *t, unsigned a) { return t->w[a & 3]; }
unsigned long get_unmasked(struct T *t, unsigned a) { return t->w[a]; }
void set(struct T *t, unsigned a) { t->w[a & 3] = 5; }
int local_member(unsigned a) { struct T t; t.n = 1; t.w[2] = 3; return t.w[a % 4] > 0; }
unsigned long alias_store(struct T *t, unsigned a) { unsigned long *q = t->w; q[a & 3] = 1; return t->w[a & 3]; }
int decay_nonnull(struct T *t) { return t->w != 0; }
int two_members(struct W *x) { return x->tab[0] + x->tab[7]; }
int two_members_oob(struct W *x) { return x->tab[8]; }
/* an interior pointer is an offset entry over the member's allocation (a local alias bound at offset 0 is a bind): the bound is checked */
int addr_elem(struct W *x, unsigned i) { int *q = &x->tab[i & 7]; return *q; }
int addr_elem_oob(struct W *x, unsigned i) { int *q = &x->tab[i]; return *q; }

/* an array of structs inside a struct: each element's own member is still refused (an index other than 0 into the parent) */
int struct_elems(struct E *e, unsigned i) { return e->e[i & 1].tab[0]; }

/* the same member compared with a pointer that is not in its allocation: a fresh Bool, so neither branch is proved */
int self_ptr(struct Ch *ch, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (ch->p == ch->buf) return a[100];
    return a[0];
}
int self_ptr_ne(struct Ch *ch, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (ch->p != ch->buf) return a[0];
    return a[100];
}
/* two pointers into one allocation compare as their offsets */
int same_alloc(int *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == p + 1) return a[100];
    return a[0];
}
int same_member(struct W *x, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (x->tab == x->tab + 1) return a[100];
    return a[0];
}
/* two parameters may point to adjacent objects: unrelated */
int two_params(int *p, int *q, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p == q) return a[100];
    return a[0];
}
/* a literal is its own allocation: unrelated to a parameter */
int lit_cmp(const char *p) { return p == "abc"; }
/* the compares that stay refused */
int ptr_rel(int *p, int *q) { return p < q; }

/* what stays refused */
int flexible(struct F *f, unsigned i) { return f->tail[i]; }
int ptr_elems(struct P *p, unsigned i) { return *p->ptrs[i & 3]; }
int indexed_elem(struct T *t, unsigned a) { return t[1].w[a & 3]; }
int via_field(struct T *t, unsigned a) { return t->nx->w[a & 3]; }

/* a member found through a cast to another struct, or at the bytes of another field, is not an allocation of its own: the parent's allocation is a
 * different struct (its length is not the cast type's), and a scalar at the same bytes would be a second model of the same memory */
struct B { int x; };
struct A { int x; int w[4]; };
struct T1 { int a[8]; };
struct Sa { union { int i; int a[4]; }; };
int cast_small(struct B *p, unsigned i) { return ((struct A *)p)->w[i & 3]; }
int cast_local(unsigned i) { struct B b; b.x = 0; return ((struct A *)&b)->w[i & 3]; }
int cast_content(struct T1 *p, int *a)
{
#pragma cereal requires $len(a) >= 1
    p->a[1] = 0;
    ((struct A *)p)->w[0] = 5;
    return a[p->a[1]];
}
int anon_union(struct Sa *p, int *b)
{
#pragma cereal requires $len(b) >= 1
    p->i = 0;
    p->a[0] = 100;
    return b[p->i];
}

/* an array member is a window on its parent's element 0, indexed by the array index, its integer leaves the parent's own: an element agrees with
 * the integer window over the same bytes, and an array inside a member window is the window's */
struct Aw { int pre; int arr[4]; int post; };
struct Bw { int z; struct Aw a; int k; };
int am_elem(struct W *x)
{
#pragma cereal requires $len(x) >= 1
#pragma cereal ensures return == 5
    int *q = &x->tab[2];
    *q = 5;
    return x->tab[2];
}
int am_elem_rev(struct W *x)
{
#pragma cereal requires $len(x) >= 1
#pragma cereal ensures return == 5
    int *q = &x->tab[2];
    x->tab[2] = 5;
    return *q;
}
/* not proved: another element */
int am_elem_bad(struct W *x)
{
#pragma cereal requires $len(x) >= 1
#pragma cereal ensures return == 5
    int *q = &x->tab[2];
    *q = 5;
    return x->tab[3];
}
int am_arrwin_int(struct W *x)
{
#pragma cereal requires $len(x) >= 1
#pragma cereal ensures return == 6
    int *q = x->tab;
    int *r = &x->tab[1];
    q[1] = 6;
    return *r;
}
int am_inwin(struct Bw *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 3
    struct Aw *w = &p->a;
    w->arr[1] = 3;
    return p->a.arr[1];
}
int am_inwin_i(struct Bw *p, unsigned i)
{
#pragma cereal requires $len(p) >= 1 && i < 4
#pragma cereal ensures return == 3
    struct Aw *w = &p->a;
    w->arr[i] = 3;
    return p->a.arr[i];
}
/* not proved: the index is not below the array's length */
int am_inwin_oob(struct Bw *p, unsigned i)
{
#pragma cereal requires $len(p) >= 1
    struct Aw *w = &p->a;
    w->arr[i] = 3;
    return 0;
}
/* not proved: the store at element 2 is not the read at element 1 */
int am_inwin_other(struct Bw *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 3
    struct Aw *w = &p->a;
    w->arr[1] = 3;
    p->a.arr[2] = 4;
    return w->arr[1];
}
/* an array of pointers keeps its elements' path allocations, one per load site */
int am_ptrs_loop(struct P *p, unsigned n)
{
#pragma cereal requires $len(p) >= 1 && n <= 4
    int s = 0;
    for (unsigned i = 0; i < n; i++) {
#pragma cereal invariant i <= n
        int *q = p->ptrs[i];
        if (q) s += 1;
    }
    return s;
}
/* not proved: an element's length is unknown */
int am_ptrs_loop_deref(struct P *p, unsigned n)
{
#pragma cereal requires $len(p) >= 1 && n <= 4
    int s = 0;
    for (unsigned i = 0; i < n; i++) {
#pragma cereal invariant i <= n
        s += *p->ptrs[i];
    }
    return s;
}
