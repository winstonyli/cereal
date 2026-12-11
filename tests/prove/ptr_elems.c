/* An element of an inline array of pointers (`p->ptrs[i]`): the index is bounds-checked against the member's declared length, and the pointer
 * loaded is one allocation per load site (a path, as a pointer field's is), non-null only where a fact says so.  A store into the member stays refused. */
struct P { int *ptrs[4]; int n; };
struct Q { struct Q *kids[2]; int k; };

/* the loaded pointer is a fresh array: its own length is free, so the deref is owed */
int load_deref(struct P *p, unsigned i) { return *p->ptrs[i & 3]; }
int load_oob(struct P *p) { return *p->ptrs[4]; }
int load_idx_oob(struct P *p, unsigned i) { return *p->ptrs[i]; }
int load_in_range(struct P *p)
{
    int *q = p->ptrs[1];
    if (!q)
        return 0;
    return q[0];
}
/* a pointer element is not known to be non-null: the deref is not proved */
int load_unchecked(struct P *p) { int *q = p->ptrs[2]; return q[0]; }
/* a struct pointee reads its own fields */
int kid_field(struct Q *q) { return q->kids[1]->k; }
int local_ptrs(unsigned i) { struct P p; return p.ptrs[i & 3] != 0; }

/* the same element through an alias of the decayed member, and two loads of one element (two load nodes: unrelated allocations) */
int via_alias(struct P *p) { int **q = p->ptrs; return *q != 0; }
int same_elem_twice(struct P *p, int *a)
{
#pragma cereal requires $len(a) >= 4
    if (p->ptrs[0] == p->ptrs[0]) return a[100];
    return a[0];
}

/* a store into an element (of a pointer, of NULL) translates: it only makes the cell stale (pp_store.c); refused: a store through a
 * view, the address of an element */
int g(int **);
void store_elem(struct P *p, int *q) { p->ptrs[1] = q; }
void store_null(struct P *p) { p->ptrs[0] = 0; }
int store_through_view(struct P *p) { *(long *)p->ptrs = 0; return 0; }
int addr_elem(struct P *p) { int **q = &p->ptrs[1]; return **q; }
int addr_elem_call(struct P *p) { return g(&p->ptrs[1]); }

/* a bound on the index: a guard or a mask proves the bounds goal, a wider mask does not */
int idx_guard(struct P *p, unsigned i) { if (i < 4) return p->ptrs[i] != 0; return 0; }
int idx_mask8(struct P *p, unsigned i) { return p->ptrs[i & 7] != 0; }

/* a null check, then a dereference: the check says nothing about the pointee's length, and a second load is a second allocation: not proved */
int check_then_deref(struct P *p) { if (p->ptrs[1]) return p->ptrs[1][0]; return 0; }

/* a chain of struct-pointer elements: each load is its own allocation, with its own fields */
int kid_chain(struct Q *q) { return q->kids[0]->kids[1]->k; }

/* the documented aliasing limit: an element is a new object, distinct from every parameter, so `a[0]` survives the store and the read of a[100] in the
 * dead branch is proved; in C, p->ptrs[0] == a makes that branch live and the proof false (the banner's entry 6) */
int alias_param(struct P *p, int *a)
{
#pragma cereal requires $len(a) >= 1
    a[0] = 1;
    if (p->ptrs[0])
        p->ptrs[0][0] = 2;
    return a[0] == 1 ? 0 : a[100];
}

/* refused: a store through another route than an element access (the member has no integer array to store to) */
void *memcpy(void *, const void *, unsigned long);
void copy_in(struct P *p, struct P *q) { memcpy(p->ptrs, q->ptrs, sizeof p->ptrs); }
void copy_struct(struct P *p, struct P *q) { *p = *q; }
int copy_then_load(struct P *p, struct P *q) { *p = *q; return *p->ptrs[0]; }

/* a union holder: the member shares its bytes with another member, so it is no allocation */
struct U { union { int *ptrs[4]; long raw[4]; } u; };
int union_holder(struct U *u, unsigned i) { return *u->u.ptrs[i & 3]; }
struct V { union { int *ptrs[4]; long raw[4]; }; };
int anon_union_holder(struct V *v, unsigned i) { return *v->ptrs[i & 3]; }
