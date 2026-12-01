/* prove_state.c - the symbolic state of --prove: values, slots, allocations, the per-path state, goals and the join
 * (docs/PROVE_OBLIGATIONS_DESIGN.md). */
#include "c/prove_int.h"

const char *const opn[TO_COUNT] = {
#define X(n, s) s,
    TAST_OPS(X)
#undef X
};

Val unsup(Ctx *x, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(x->why, sizeof x->why, fmt, ap);
    va_end(ap);
    longjmp(x->jb, 1);
}

/* A refusal that scan_syms may collect instead of ending the run: every distinct reason is listed in the report, so what
 * hides behind the first one is visible (survey q2). */
void note(Ctx *x, const char *fmt, ...)
{
    char r[160];
    size_t n = strlen(x->refs);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(r, sizeof r, fmt, ap);
    va_end(ap);
    if (strstr(x->refs, r))
        return;
    if (n + strlen(r) + 6 > sizeof x->refs) {
        if (n + 4 <= sizeof x->refs && !strstr(x->refs, "..."))
            snprintf(x->refs + n, sizeof x->refs - n, "...");
        return;
    }
    snprintf(x->refs + n, sizeof x->refs - n, "%s%s", n ? "; " : "", r);
}

void *xa(Ctx *x, size_t n)
{
    void *p = xcalloc(1, n ? n : 1);
    vec_push(&x->blobs, p);
    return p;
}

const char *fmt_a(Ctx *x, const char *fmt, const char *a)
{
    size_t n = strlen(fmt) + strlen(a) + 1;
    char *s = xa(x, n);
    snprintf(s, n, fmt, a);
    return s;
}

PsT op2(Ctx *x, int op, PsT a, PsT b) { return ps_op(&x->ps, op, a, b); }
PsT notq(Ctx *x, PsT a) { return ps_op(&x->ps, PS_NOT, a, 0); }
PsT andq(Ctx *x, PsT a, PsT b) { return a ? op2(x, PS_AND, a, b) : b; }

static PsT and_all(Ctx *x, const PsT *t, size_t n)
{
    PsT r = 0;
    size_t i;
    for (i = 0; i < n; i++)
        r = andq(x, r, t[i]);
    return r;
}

Val mkv(int k, PsT t, unsigned w, bool sgn)
{
    Val v;
    memset(&v, 0, sizeof v);
    v.k = (uint8_t)k;
    v.t = t;
    v.w = (uint8_t)w;
    v.sgn = sgn;
    return v;
}

/* ---- types ---- */

bool int_ty(Ctx *x, TypeId t, unsigned *w, bool *sgn)
{
    Checker *c = x->c;
    unsigned b;
    if (!type_is_integer(&c->tt, t))
        return false;
    b = int_bits(c, t);
    if (b < 8)
        b = 8;                              /* _Bool */
    if (b != 8 && b != 16 && b != 32 && b != 64)
        return false;
    *w = b;
    *sgn = type_is_signed(&c->tt, t);
    return true;
}

/* May an access of type `ty` read or write allocation `al`?  Its integer width must equal the element's (`int_ty` widths, so
 * _Bool is 8 bits); the access type's sign comes back in *sgn (the same bits, reinterpreted). */
bool ptr_compatible(Ctx *x, int al, TypeId ty, bool *sgn)
{
    unsigned w;
    bool sg;
    const Alloc *a = &x->al.data[al];
    if (type_is_record(&x->c->tt, ty))      /* a struct access matches a struct allocation of the same record */
        return a->rec && a->rec == type_record(&x->c->tt, ty)->ty;
    if (a->rec)
        return false;
    if (!int_ty(x, ty, &w, &sg) || w != x->fa.data[farr_of(x, al, 0)].w)
        return false;
    if (sgn)
        *sgn = sg;
    return true;
}

/* The integer array of allocation al at byte offset off (every pointer parameter has one at 0 for now). */
int farr_of(Ctx *x, int al, uint32_t off)
{
    size_t i;
    for (i = 0; i < x->fa.len; i++)
        if (x->fa.data[i].al == al && x->fa.data[i].off == off)
            return (int)i;
    unsup(x, "a field that is not one of the pointer's integer arrays");
    return -1;
}

/* A symbol read off a retained spec stands for this function's parameter at the same position; its other locals mean nothing here
 * (their ids can equal this body's own). */
static uint32_t bound_sym(Ctx *x, uint32_t sym)
{
    size_t i;
    if (!x->pool)
        return sym;
    for (i = 0; i < x->pool->psym.len && i < x->psym.len; i++)
        if (x->pool->psym.data[i] == sym)
            return x->psym.data[i];
    return sym & SYM_LOCAL ? SYM_NONE : sym;
}

int slot_of(Ctx *x, uint32_t sym, bool reg)
{
    size_t i;
    if (!reg)
        sym = bound_sym(x, sym);
    if (sym == SYM_NONE)                /* an unnamed parameter has no name to match */
        return -1;
    for (i = 0; i < x->sl.len; i++)
        if (x->sl.data[i].sym == sym && x->sl.data[i].reg == reg && !x->sl.data[i].ptr)      /* an integer slot: a pointer entry is found by its own lookup */
            return (int)i;
    return -1;
}

/* The pointer entry (offset slot) of local sym or register sym; -1 when there is none. */
int pslot_of(Ctx *x, uint32_t sym, bool reg)
{
    size_t i;
    if (!reg)
        sym = bound_sym(x, sym);
    if (sym == SYM_NONE)
        return -1;
    for (i = 0; i < x->sl.len; i++)
        if (x->sl.data[i].ptr && x->sl.data[i].reg == reg && x->sl.data[i].sym == sym)
            return (int)i;
    return -1;
}

int alloc_of_sym(Ctx *x, uint32_t sym)
{
    size_t i;
    sym = bound_sym(x, sym);
    if (sym == SYM_NONE)
        return -1;
    for (i = 0; i < x->sl.len; i++)             /* a pointer entry holds its slot's allocation (its offset is the slot's) */
        if (x->sl.data[i].ptr && !x->sl.data[i].reg && x->sl.data[i].sym == sym)
            return x->sl.data[i].al;
    for (i = 0; i < x->al.len; i++)
        if (x->al.data[i].sym == sym)
            return (int)i;
    for (i = 0; i < x->lb.len; i++)             /* a bound alias holds its root's allocation */
        if (x->lb.data[i].sym == sym)
            return x->lb.data[i].al;
    return -1;
}

/* The allocation keyed by node sn (made by scan_nodes, the node in poff); -1 when there is none.  A string literal is the PAR_OBJ one
 * with sym == SYM_NONE (a local object always carries its symbol), a call's pointer result the PAR_LOCAL one.  Spec-stub node numbers
 * are another function's: nothing is keyed in a spec tree (x->pool). */
int node_alloc(Ctx *x, int parent, uint32_t sn)
{
    size_t i;
    if (x->pool)
        return -1;
    for (i = 0; i < x->al.len; i++)
        if (x->al.data[i].parent == parent && x->al.data[i].sym == SYM_NONE && x->al.data[i].poff == sn)
            return (int)i;
    return -1;
}

/* The allocation of the local object n names: the symbol itself or its address, or a string literal's.  It must be the symbol's own
 * allocation, not an alias's (an alias is a pointer local, and `&q` of it stays refused).  A literal is not resolved in a spec tree
 * (x->pool): its node numbers are another function's. */
int obj_base(Ctx *x, uint32_t n)
{
    const TNode *t = nd(x->L, n);
    uint32_t o = n;
    int a;
    if (t->op == TO_ADDR) {
        o = kid(x->L, n, 0);
        t = nd(x->L, o);
    }
    if (t->op == TO_STR)
        return node_alloc(x, PAR_OBJ, o);
    if (t->op != TO_SYM)
        return -1;
    a = alloc_of_sym(x, t->sym);
    return a >= 0 && x->al.data[a].parent == PAR_OBJ && x->al.data[a].sym == bound_sym(x, t->sym) ? a : -1;
}

/* Is allocation al a local object, or a path under one? */
bool under_obj(Ctx *x, int al)
{
    for (; al >= 0; al = x->al.data[al].parent)
        if (x->al.data[al].parent == PAR_OBJ)
            return true;
    return false;
}

/* An unnamed parameter's symbol has name id 0. */
const char *sym_name(Ctx *x, uint32_t sym)
{
    uint32_t n = sym == SYM_NONE ? 0 : csym(x->c, sym)->name;
    return n ? cident(x->c, n) : "unnamed";
}

/* A struct allocation a parameter points to (not one a pointer field holds): the b1 hypothesis 0 < len is its alone. */
bool param_rec(Ctx *x, int al) { return x->al.data[al].parent == PAR_PARAM && x->al.data[al].rec; }

/* Is the pointer value v null (a Bool)?  A local object, a literal and a struct-pointer parameter (b1) are not.  A path allocation's nullness is
 * memory a call changes and an unsequenced operand may read late: every query is a Bool of its own, so the Bool alone proves nothing.  Any other
 * allocation has one variable, which nothing changes.  Null only if it has no elements (the Bool is ANDed with `len == 0`: a NULL has none, so a pointer known to have one is not null, even past a call: that rests on the banner's "a call does not re-point a pointer field"; a non-null pointer may have none). */
PsT ptr_isnull(Ctx *x, Val v)
{
    char nm[48];
    if (x->al.data[v.al].nelem || param_rec(x, v.al))
        return notq(x, ps_true(&x->ps));
    if (x->al.data[v.al].parent >= 0)
        snprintf(nm, sizeof nm, "nf%u", x->nfresh++);
    else
        snprintf(nm, sizeof nm, "nul%d", v.al);
    return op2(x, PS_AND, ps_var(&x->ps, nm, PS_BOOL, 0), op2(x, PS_EQ, x->al.data[v.al].len, ps_bvc(&x->ps, 64, 0)));      /* a NULL has no elements: $len(p) >= 1 makes p non-null */
}

/* The path allocation of the pointer field at byte offset poff of allocation parent; -1 when there is none. */
int path_find(Ctx *x, int parent, uint32_t poff)
{
    size_t i;
    for (i = 0; i < x->al.len; i++)
        if (x->al.data[i].parent == parent && x->al.data[i].poff == poff && parent >= 0)
            return (int)i;
    return -1;
}

/* Is anc a proper ancestor of path allocation al? */
bool path_under(Ctx *x, int al, int anc)
{
    for (al = x->al.data[al].parent; al >= 0; al = x->al.data[al].parent)
        if (al == anc)
            return true;
    return false;
}

static int ptr_root(Ctx *x, uint32_t n);

/* Is allocation al an array of pointers: neither a record nor an integer array (make_alloc gives every other allocation one)? */
static bool ptr_elems(Ctx *x, int al)
{
    size_t i;
    if (x->al.data[al].rec)
        return false;
    for (i = 0; i < x->fa.len; i++)
        if (x->fa.data[i].al == al)
            return false;
    return true;
}

/* The allocation a field chain's base d (a dereference, or a local object itself) reads; -1 when it has none. */
int chain_alloc(Ctx *x, uint32_t d)
{
    return nd(x->L, d)->op == TO_DEREF ? ptr_root(x, kid(x->L, d, 0)) : obj_base(x, d);
}

/* The pointer field a load of the field chain fld reads: the allocation parent of the struct it lies in and its byte offset.  False,
 * with the reason, when the chain is not rooted at a struct allocation of the dereferenced type. */
bool path_key(Ctx *x, uint32_t fld, int *parent, uint32_t *poff, const char **why)
{
    uint32_t d;
    TypeId rt;
    if (nd(x->L, fld)->op == TO_DEREF) {        /* an element of an array of pointers: keyed by its dereference node, one allocation per load site */
        *why = NULL;
        if (x->pool || (*parent = ptr_root(x, kid(x->L, fld, 0))) < 0 || !ptr_elems(x, *parent))
            return false;
        *poff = fld;
        return true;
    }
    if (!field_chain(x, fld, &d, poff, why))
        return false;
    *parent = chain_alloc(x, d);
    if (*parent < 0) {
        *why = "a field of a pointer that is not a parameter plus an index";
        return false;
    }
    rt = type_is_record(&x->c->tt, nd(x->L, d)->ty) ? type_record(&x->c->tt, nd(x->L, d)->ty)->ty : 0;
    if (!x->al.data[*parent].rec || x->al.data[*parent].rec != rt) {
        *why = x->al.data[*parent].rec ? "a pointer field through a pointer of another struct type" : "a pointer field through an integer pointer";
        return false;
    }
    return true;
}

/* The allocation a pointer expression walks from, read off its tree; -1 when it walks from none. */
static int ptr_root(Ctx *x, uint32_t n)
{
    const TNode *t = nd(x->L, n);
    int a, parent;
    uint32_t poff;
    const char *why;
    switch (t->op) {
    case TO_PTRADD: case TO_CAST: case TO_DEREF: return ptr_root(x, kid(x->L, n, 0));
    case TO_ADDR:
        if (nd(x->L, kid(x->L, n, 0))->op == TO_FIELD && tkind(x->c, nd(x->L, kid(x->L, n, 0))->ty) == TY_ARRAY) {      /* a decayed array member: its child allocation */
            uint32_t d2, off2;
            if (field_chain(x, kid(x->L, n, 0), &d2, &off2, &why) && (parent = chain_alloc(x, d2)) >= 0)
                return path_find(x, parent, off2);
            return -1;
        }
        return obj_base(x, n);
    case TO_CALL: return node_alloc(x, PAR_LOCAL, n);
    case TO_LOAD:
        n = kid(x->L, n, 0);
        t = nd(x->L, n);
        if (t->op == TO_SYM && (a = alloc_of_sym(x, t->sym)) >= 0)
            return a;
        if (t->op == TO_REG && (a = pslot_of(x, (uint32_t)t->val, true)) >= 0)      /* a pointer register: its entry's allocation */
            return x->sl.data[a].al;
        if ((t->op == TO_FIELD || t->op == TO_DEREF) && path_key(x, n, &parent, &poff, &why))
            return path_find(x, parent, poff);
        break;
    default: break;
    }
    return -1;
}

static int ptr_alloc(Ctx *x, uint32_t n)
{
    int a = ptr_root(x, n);
    if (a < 0)
        unsup(x, "a pointer that is not a parameter plus an index");
    return a;
}

/* Is t the constant 0 (a pointer offset that owes no bounds goal)? */
bool is_const0(Ctx *x, PsT t) { return ps_at(&x->ps, t)->op == PS_BVC && !ps_at(&x->ps, t)->k; }

/* A field access `f1.f2...fn` ending at a DEREF or at a local object itself: that base node and the byte offset summed along the chain.  False, with the reason,
 * for what the integer arrays of an allocation cannot hold: a bit-field, a volatile field, a union, or a chain not rooted at a
 * dereference. */
bool field_chain(Ctx *x, uint32_t n, uint32_t *deref, uint32_t *off, const char **why)
{
    TypeTable *tt = &x->c->tt;
    uint64_t o = 0;
    while (nd(x->L, n)->op == TO_FIELD) {
        const TNode *t = nd(x->L, n);
        uint32_t b = kid(x->L, n, 0);
        TypeId bty = nd(x->L, b)->ty;
        if (t->pun || t->width) {
            *why = "a bit-field";
            return false;
        }
        if (TYPE_QUALS(t->ty) & TQ_VOLATILE) {
            *why = "a volatile field";
            return false;
        }
        if (bty && type_is_record(tt, bty) && (type_record(tt, bty)->flags & RF_UNION)) {
            *why = "a union member";
            return false;
        }
        o += (uint64_t)t->val;
        n = b;
    }
    if (nd(x->L, n)->op != TO_DEREF && obj_base(x, n) < 0) {
        *why = "a field of something but a dereferenced pointer parameter";
        return false;
    }
    *deref = n;
    *off = (uint32_t)o;
    return true;
}

/* The record type a struct type names, 0 for anything else. */
static TypeId rec_of(Ctx *x, TypeId ty)
{
    return type_is_record(&x->c->tt, ty) ? type_record(&x->c->tt, ty)->ty : 0;
}

/* Is the array member fl a named field of its record and the only one over its bytes?  The members of an anonymous union are reached through the
 * enclosing struct, so a scalar or another array at the same offset would be a second model of the same memory. */
static bool member_alone(Ctx *x, uint32_t fl)
{
    TypeTable *tt = &x->c->tt;
    const Record *r;
    uint64_t lo = (uint64_t)nd(x->L, fl)->val, hi, n = 0;
    uint32_t i;
    bool ok;
    TypeId bty = nd(x->L, kid(x->L, fl, 0))->ty;
    if (!type_is_record(tt, bty))
        return false;
    r = type_record(tt, bty);
    hi = lo + type_size(tt, nd(x->L, fl)->ty, &ok);
    if (!ok)
        return false;
    for (i = 0; i < r->nfields; i++) {
        const Field *f = &tt->fields.data[r->fields + i];
        uint64_t flo = f->off_bits / 8, fhi = f->width ? (f->off_bits + f->width + 7) / 8 : flo + type_size(tt, f->ty, &ok);
        if (flo < hi && lo < fhi)
            n += f->name && flo == lo ? 1 : 2;      /* an unnamed field (an anonymous union or struct holds the member) is not the member */
    }
    return n == 1;
}

/* Why a struct is not an allocation element (NULL: it is one): a complete, non-union, non-packed, non-variably-modified record. */
static const char *rec_refusal(Ctx *x, TypeId ty)
{
    const Record *r = type_record(&x->c->tt, ty);
    bool ok;
    if (!r || !(r->flags & RF_COMPLETE))
        return "an incomplete struct";
    if (r->flags & RF_UNION)
        return "a union";
    if (r->flags & RF_PACKED)
        return "a packed struct";
    if (r->flags & (RF_VLA | RF_VMOD))
        return "a variably modified struct";
    (void)type_size(&x->c->tt, ty, &ok);
    return ok ? NULL : "a struct of unknown size";
}

/* The element type and count of a local that can be an object (an allocation of known length): a complete non-union record (one
 * element), or a one-dimensional constant-length array of integers or of such records, or (an inline member only) of pointers: it has
 * no contents, its elements are loaded as paths.  0 when it cannot (the caller keeps its note). */
static uint64_t obj_shape(Ctx *x, TypeId ty, TypeId *elem, bool member)
{
    TypeTable *tt = &x->c->tt;
    uint64_t n = 1;
    unsigned w;
    bool sg;
    *elem = ty;
    if (tkind(x->c, ty) == TY_ARRAY) {
        TypeId ct = type_canon(tt, ty);
        n = type_ent(tt, ct)->n;
        *elem = type_base(tt, ct);
    }
    if (tquals(x->c, *elem) & (TQ_VOLATILE | TQ_ATOMIC))
        return 0;
    if (type_is_record(tt, *elem))
        return rec_refusal(x, *elem) ? 0 : n;
    return int_ty(x, *elem, &w, &sg) || (member && is_ptr(x->c, *elem)) ? n : 0;
}

/* An allocation for a pointer to pt: sym names a parameter (parent PAR_PARAM) or a local object of nelem elements of type pt (PAR_OBJ);
 * a call's pointer result (PAR_LOCAL) has no sym and its call node in poff, a string literal (PAR_OBJ, no sym) its node; else it is
 * the array a pointer field of allocation parent holds at byte offset poff.
 * nm names it in a refusal and a witness.  A struct's integer arrays are made by scan_fields; an integer pointee's one array here.  A
 * pointee outside the subset is noted and makes no allocation (an object's shape was checked by obj_shape). */
static void make_alloc(Ctx *x, uint32_t sym, TypeId pt, int parent, uint32_t poff, uint64_t nelem, const char *nm)
{
    Alloc a;
    FArr f;
    unsigned w;
    bool sg;
    memset(&a, 0, sizeof a);
    memset(&f, 0, sizeof f);
    a.sym = sym; a.parent = parent; a.poff = poff; a.nelem = nelem;
    snprintf(a.name, sizeof a.name, "%s", nm);
    if (parent != PAR_PARAM && parent != PAR_OBJ)
        x->assume |= parent == PAR_LOCAL ? 64 | 128 : 64;
    if (type_is_record(&x->c->tt, pt)) {
        const char *why = rec_refusal(x, pt);
        bool ok;
        if (why) {
            note(x, "the pointer %s to %s", nm, why);
            return;
        }
        a.rec = type_record(&x->c->tt, pt)->ty;
        a.elem_bytes = (uint32_t)type_size(&x->c->tt, pt, &ok);
        vec_push(&x->al, a);
        if (parent != PAR_LOCAL && parent != PAR_OBJ)
            x->assume |= 2;
        return;
    }
    if (nelem && is_ptr(x->c, pt)) {            /* an array of pointers (obj_shape: a member): no integer array, so nothing is stored to it */
        bool ok;
        a.elem_bytes = (uint32_t)type_size(&x->c->tt, pt, &ok);
        vec_push(&x->al, a);
        return;
    }
    if (!int_ty(x, pt, &w, &sg)) {
        note(x, "the pointer %s to a non-integer", nm);
        return;
    }
    a.elem_bytes = w / 8u;
    f.al = (int)x->al.len; f.w = (uint8_t)w; f.sgn = sg;
    vec_push(&x->al, a);
    vec_push(&x->fa, f);
}

/* The allocation for the pointer field the load ld reads (made once per parent allocation and offset; kids come before their parents,
 * so the parent's own allocation exists).  Named for a witness: the parent's name, `->` and the field at that offset of the parent's
 * record, else `+offset` (a pointer inside an inline nested struct). */
static void make_path(Ctx *x, uint32_t ld)
{
    const Record *r;
    const char *why, *fname = NULL;
    char nm[160];
    uint32_t off, k;
    int parent;
    if (!path_key(x, kid(x->L, ld, 0), &parent, &off, &why)) {
        if (why)
            note(x, "%s", why);
        return;
    }
    if (path_find(x, parent, off) >= 0)
        return;
    r = type_record(&x->c->tt, x->al.data[parent].rec);
    for (k = 0; r && k < r->nfields; k++) {
        const Field *f = &x->c->tt.fields.data[r->fields + k];
        if (f->off_bits == (uint64_t)off * 8 && f->name && is_ptr(x->c, f->ty))
            fname = cident(x->c, f->name);
    }
    if (!r)
        snprintf(nm, sizeof nm, "a pointer element");
    else if (fname)
        snprintf(nm, sizeof nm, "%.47s->%.100s", x->al.data[parent].name, fname);
    else
        snprintf(nm, sizeof nm, "%.47s+%u", x->al.data[parent].name, off);
    make_alloc(x, SYM_NONE, pointee(x->c, nd(x->L, ld)->ty), parent, off, 0, nm);
}

/* The declaration n of a pointer local with an initialiser (`T *p = e;`): bound, when p is never an lvalue (evaluation refuses a store
 * to it, an increment or its address), to the allocation e names: a load of a parameter, a path or an earlier alias, an address, or a
 * call's result (its node's own allocation, made by scan_nodes before this declaration), all an LBind.  Anything else (an offset,
 * NULL, a conditional) binds nothing, and a use of p is refused after the scan (noted as "the pointer local p").  The first declaration of a symbol
 * wins (lowering leaves dead clones in the node array), and a later one is the same local. */
static void bind_local(Ctx *x, uint32_t n, const U32Vec *stored)
{
    const TNode *t = nd(x->L, n);
    uint32_t i = kid(x->L, n, 0);
    int a;
    size_t j;
    if (alloc_of_sym(x, t->sym) >= 0)
        return;
    for (j = 0; j < stored->len; j++)           /* a local that is stored to after its initialiser holds an offset: an entry, not a bind */
        if (stored->data[j] == bound_sym(x, t->sym))
            return;
    while (nd(x->L, i)->op == TO_CAST)
        i = kid(x->L, i, 0);
    if ((nd(x->L, i)->op == TO_LOAD || nd(x->L, i)->op == TO_ADDR || nd(x->L, i)->op == TO_CALL) && (a = ptr_root(x, i)) >= 0) {
        LBind b;
        b.sym = t->sym; b.al = a;
        vec_push(&x->lb, b);
    }
}

/* The allocation of a direct call's pointer result, keyed by the call node (one per call site).  Node i is the call, or a pointer cast
 * over one (through other casts): a void result takes the type of the first non-void cast above it (lowering makes every implicit
 * conversion a cast, and a kid precedes its parent), and with none above it there is no allocation.  The name tells two calls of one
 * callee apart in a witness. */
static void call_result(Ctx *x, uint32_t i)
{
    const TNode *t = nd(x->L, i);
    const TNode *k = t;
    uint32_t cn = i;
    TypeId pt;
    SrcFile *f;
    uint32_t line = 0, col = 0;
    char nm[48];
    while (k->op == TO_CAST) {
        cn = kid(x->L, cn, 0);
        k = nd(x->L, cn);
    }
    if (k->op != TO_CALL || !is_ptr(x->c, k->ty) || k->pun || k->width || node_alloc(x, PAR_LOCAL, cn) >= 0)
        return;
    pt = pointee(x->c, t->ty);
    if (tkind(x->c, pt) == TY_VOID || (t->op == TO_CAST && tkind(x->c, pointee(x->c, k->ty)) != TY_VOID))
        return;
    f = srcmgr_file_of(x->c->sm, k->loc);
    if (f)
        srcmgr_linecol(f, k->loc, &line, &col);
    snprintf(nm, sizeof nm, "%.30s()@%u:%u", cident(x->c, csym(x->c, k->sym)->name), line, col);
    size_t bl = strlen(nm);
    unsigned same = 0;
    for (unsigned ai = 0; ai < x->al.len; ai++)      /* two calls from one macro body share a position: number them so a witness names one */
        same += !strncmp(x->al.data[ai].name, nm, bl) && (!x->al.data[ai].name[bl] || x->al.data[ai].name[bl] == '#');
    if (same)
        snprintf(nm + bl, sizeof nm - bl, "#%u", same + 1);
    make_alloc(x, SYM_NONE, pt, PAR_LOCAL, cn, 0, nm);
}

/* The offset entries: a pointer local used but not bound (`unbound`) and a pointer register each get one allocation, the first that ptr_root
 * names among its initialiser and assignments (a worklist: `p = q` waits for q), and one 64-bit offset slot.  ptr_root is a hint, not the
 * argument: ev_store and do_stmt compare every value an entry is given with its allocation, so a wrong or missing one refuses, never proves.
 * An entry with no allocation is refused after the scan. */
static void resolve_ptrs(Ctx *x, const U32Vec *unbound, const U32Vec *pregs)
{
    El *e = x->L->e;
    size_t i, k, n = unbound->len + pregs->len;
    bool progress;
    if (x->pool)
        return;
    do {
        progress = false;
        for (k = 0; k < n; k++) {
            bool reg = k >= unbound->len;
            uint32_t sym = reg ? pregs->data[k - unbound->len] : unbound->data[k];
            int a = -1;
            if (pslot_of(x, sym, reg) >= 0 || (!reg && alloc_of_sym(x, sym) >= 0))
                continue;
            for (i = 0; i < e->nodes.len && a < 0; i++) {
                const TNode *t = &e->nodes.data[i];
                uint32_t rhs = TN;
                if (t->op == TO_LOCAL && !reg && t->nkids == 1 && bound_sym(x, t->sym) == sym) {
                    rhs = kid(x->L, (uint32_t)i, 0);
                } else if (t->op == TO_STORE) {
                    const TNode *lv = nd(x->L, kid(x->L, (uint32_t)i, 0));
                    if (reg ? lv->op == TO_REG && (uint32_t)lv->val == sym : lv->op == TO_SYM && bound_sym(x, lv->sym) == sym)
                        rhs = kid(x->L, (uint32_t)i, 1);
                }
                if (rhs != TN)
                    a = ptr_root(x, rhs);
            }
            if (a >= 0) {
                Slot sl;
                sl.sym = sym; sl.w = 64; sl.sgn = false; sl.param = false; sl.reg = reg; sl.ptr = true; sl.al = a;
                vec_push(&x->sl, sl);
                progress = true;
            }
        }
    } while (progress);
    for (k = 0; k < pregs->len; k++)
        if (pslot_of(x, pregs->data[k], true) < 0) {
            note(x, "a register of a type outside the subset");
            break;
        }
}

/* The parameters and locals the nodes of x->L name (a retained spec's, when x->pool is set: its parameters are this function's). */
static void scan_nodes(Ctx *x, const U32Vec *decl)
{
    El *e = x->L->e;
    Checker *c = x->c;
    size_t i, j;
    U32Vec unbound = {0};           /* the pointer locals declared or used (a use may precede its declaration in node order): a reason only if still unbound after the scan */
    U32Vec stored = {0};            /* the pointer locals stored to (assigned, incremented) */
    U32Vec pregs = {0};             /* the pointer-typed registers the lowering made */
    if (!x->pool)
        for (i = 0; i < e->nodes.len; i++) {
            const TNode *st = &e->nodes.data[i];
            const TNode *lv;
            if (st->op != TO_STORE || (lv = &e->nodes.data[e->kids.data[st->kid0]])->op != TO_SYM || !is_ptr(c, lv->ty))
                continue;
            vec_push(&stored, bound_sym(x, lv->sym));
        }
    for (i = 0; i < e->nodes.len; i++) {
        const TNode *t = &e->nodes.data[i];
        const CSym *s;
        uint32_t sym = bound_sym(x, t->sym);
        bool isdecl = false;
        unsigned w;
        bool sg;
        uint64_t ne;
        TypeId et;
        if (t->op == TO_ADDR && !x->pool && nd(x->L, kid(x->L, (uint32_t)i, 0))->op == TO_FIELD && tkind(c, nd(x->L, kid(x->L, (uint32_t)i, 0))->ty) == TY_ARRAY) {
            uint32_t fl = kid(x->L, (uint32_t)i, 0), d2, off2;
            const char *why2;
            int par;
            if (field_chain(x, fl, &d2, &off2, &why2) && (par = chain_alloc(x, d2)) >= 0 && x->al.data[par].rec == rec_of(x, nd(x->L, d2)->ty) && member_alone(x, fl) && path_find(x, par, off2) < 0 &&
                (ne = obj_shape(x, nd(x->L, fl)->ty, &et, true)) > 0)
                make_alloc(x, SYM_NONE, et, par, off2, ne, "an array member");
            continue;
        }
        if (t->op == TO_LOAD && is_ptr(c, t->ty) && (nd(x->L, kid(x->L, (uint32_t)i, 0))->op == TO_FIELD || nd(x->L, kid(x->L, (uint32_t)i, 0))->op == TO_DEREF)) {
            make_path(x, (uint32_t)i);
            continue;
        }
        if (t->op == TO_ADDR && !x->pool && nd(x->L, kid(x->L, (uint32_t)i, 0))->op == TO_STR) {      /* a string literal: an allocation of its length */
            uint32_t sn = kid(x->L, (uint32_t)i, 0);
            if (node_alloc(x, PAR_OBJ, sn) < 0 && (ne = obj_shape(x, nd(x->L, sn)->ty, &et, false)) > 0)
                make_alloc(x, SYM_NONE, et, PAR_OBJ, sn, ne, "a string literal");
            continue;
        }
        if (!x->pool && (t->op == TO_CALL || t->op == TO_CAST) && is_ptr(c, t->ty)) {      /* a call's pointer result: an allocation of its own */
            call_result(x, (uint32_t)i);
            continue;
        }
        if (t->op == TO_LOCAL && !x->pool && !x->nobind && t->nkids == 1 && is_ptr(c, t->ty)) {
            bind_local(x, (uint32_t)i, &stored);
            continue;
        }
        if (x->pool && t->op == TO_REG)
            continue;
        if (t->op == TO_REG && is_ptr(c, t->ty)) {      /* a pointer register: an offset entry, if an assignment names its allocation (resolve_ptrs) */
            size_t k;
            for (k = 0; k < pregs.len && pregs.data[k] != (uint32_t)t->val; k++)
                ;
            if (k == pregs.len)
                vec_push(&pregs, (uint32_t)t->val);
            continue;
        }
        if (t->op == TO_REG && slot_of(x, (uint32_t)t->val, true) < 0) {      /* a register the lowering made: an integer slot */
            Slot sl;
            if (!int_ty(x, t->ty, &w, &sg)) {
                note(x, "a register of a type outside the subset");
                continue;
            }
            sl.sym = (uint32_t)t->val; sl.w = (uint8_t)w; sl.sgn = sg; sl.param = false; sl.reg = true; sl.ptr = false; sl.al = -1;
            vec_push(&x->sl, sl);
            continue;
        }
        if (t->op != TO_SYM || slot_of(x, t->sym, false) >= 0 || alloc_of_sym(x, t->sym) >= 0)
            continue;
        if (sym == SYM_NONE) {
            note(x, "a spec of the prototype names something that is not a parameter");
            continue;
        }
        s = csym(c, sym);
        if (!(sym & SYM_LOCAL) || s->kind != CS_OBJ || s->sc == SC_STATIC || s->sc == SC_EXTERN) {
            note(x, "the global, static or function %s", cident(c, s->name));
            continue;
        }
        for (j = 0; j < decl->len; j++)
            isdecl |= decl->data[j] == sym;
        if (is_ptr(c, t->ty)) {
            if (isdecl) {
                vec_push(&unbound, sym);
                continue;
            }
            make_alloc(x, sym, pointee(c, t->ty), PAR_PARAM, 0, 0, cident(c, s->name));
        } else if (int_ty(x, t->ty, &w, &sg)) {
            Slot sl;
            sl.sym = sym; sl.w = (uint8_t)w; sl.sgn = sg; sl.param = !isdecl; sl.reg = false; sl.ptr = false; sl.al = -1;
            vec_push(&x->sl, sl);
        } else if (isdecl && !x->pool && (ne = obj_shape(x, t->ty, &et, false)) > 0) {      /* a local struct or array: an allocation of known length (a by-value struct parameter is not one) */
            make_alloc(x, sym, et, PAR_OBJ, 0, ne, cident(c, s->name));
        } else {
            note(x, "the object %s of a type outside the subset", cident(c, s->name));
        }
    }
    resolve_ptrs(x, &unbound, &pregs);
    for (j = 0; j < unbound.len; j++)
        if (alloc_of_sym(x, unbound.data[j]) < 0)
            note(x, "the pointer local %s", cident(c, csym(c, unbound.data[j])->name));
    vec_free(&unbound);
    vec_free(&stored);
    vec_free(&pregs);
}

/* The integer arrays of the struct allocations: one per field read or written in the nodes of x->L. */
static void scan_fields(Ctx *x)
{
    El *e = x->L->e;
    Checker *c = x->c;
    size_t i;
    for (i = 0; i < e->nodes.len; i++) {
        const TNode *t = &e->nodes.data[i];
        uint32_t d, off;
        const char *why;
        unsigned w;
        bool sg;
        int al;
        size_t k;
        if (t->op != TO_FIELD || !int_ty(x, t->ty, &w, &sg))
            continue;
        if (!field_chain(x, (uint32_t)i, &d, &off, &why)) {
            note(x, "%s", why);
            continue;
        }
        al = chain_alloc(x, d);
        if (al < 0 || !x->al.data[al].rec) {
            note(x, al < 0 ? "a field of a pointer that is not a parameter plus an index" : "a field of the integer pointer %s",
                 al < 0 ? "" : x->al.data[al].sym == SYM_NONE ? x->al.data[al].name : sym_name(x, x->al.data[al].sym));
            continue;
        }
        if (x->al.data[al].rec != type_record(&c->tt, nd(x->L, d)->ty)->ty) {
            note(x, "a field through a pointer of another struct type");
            continue;
        }
        for (k = 0; k < x->fa.len; k++)
            if (x->fa.data[k].al == al && x->fa.data[k].off == off)
                break;
        if (k == x->fa.len) {
            FArr f;
            memset(&f, 0, sizeof f);
            f.al = al; f.off = off; f.w = (uint8_t)w; f.sgn = sg;
            vec_push(&x->fa, f);
        }
    }
}

/* Does the subtree of n hold a statement expression (which the lowering splits into statements ahead of the node holding it)? */
static bool has_stmtexpr(const Ctx *x, uint32_t n)
{
    const TNode *t;
    uint32_t j;
    if (n == TN)                    /* an absent kid */
        return false;
    t = &x->L->e->nodes.data[n];
    if (t->op == TO_STMTEXPR)
        return true;
    for (j = 0; j < t->nkids; j++)
        if (has_stmtexpr(x, x->L->e->kids.data[t->kid0 + j]))
            return true;
    return false;
}

/* Finds the parameters and locals, and which allocations are stored to.  A symbol outside the subset is noted and skipped, so
 * the refusal lists every one; the run ends after the scan.  A contract inherited from a prototype is scanned too: a parameter
 * only it names still gets its slot or allocation. */
void scan_syms(Ctx *x)
{
    El *e = x->L->e;
    size_t i;
    bool hasreg = false;
    U32Vec decl = {0};
    x->refs[0] = 0;
    for (i = 0; i < e->nodes.len; i++) {
        int op = e->nodes.data[i].op;
        if (op == TO_LOCAL)
            vec_push(&decl, e->nodes.data[i].sym);
        else if (op == TO_LABEL || op == TO_CASE || op == TO_DEFAULT)      /* control may enter past a declaration: a bound local would be read unset */
            x->nobind = true;
    }
    scan_nodes(x, &decl);
    scan_fields(x);
    if (x->inh) {
        Cfg *L = x->L;
        x->L = (Cfg *)&x->inh->stub;
        x->pool = x->inh;
        scan_nodes(x, &decl);
        scan_fields(x);
        x->L = L;
        x->pool = NULL;
    }
    vec_free(&decl);
    if (x->refs[0]) {
        snprintf(x->why, sizeof x->why, "%s", x->refs);
        longjmp(x->jb, 1);
    }
    for (i = 0; i < e->nodes.len; i++) {
        const TNode *t = &e->nodes.data[i];
        uint32_t tg, d, off;
        const char *why;
        if (t->op == TO_CALL)
            x->hascall = true;
        if (t->op == TO_REG)
            hasreg = true;
        if (t->op != TO_STORE)
            continue;
        tg = e->kids.data[t->kid0];
        if (e->nodes.data[tg].op == TO_DEREF)
            x->fa.data[farr_of(x, ptr_alloc(x, tg), 0)].stored = true;
        else if (e->nodes.data[tg].op == TO_FIELD && field_chain(x, tg, &d, &off, &why)) {
            int al = chain_alloc(x, d);
            if (al < 0)
                unsup(x, "a pointer that is not a parameter plus an index");
            x->fa.data[farr_of(x, al, off)].stored = true;
        }
    }
    if (x->hascall) {               /* a call may store to any of them: a loop region starts them havoced */
        for (i = 0; i < x->fa.len; i++)
            x->fa.data[i].stored = true;
        for (i = 0; i < e->nodes.len; i++)      /* the lowering runs a statement expression's statements ahead of the operation holding it: check the order on the tree as written too */
            if (has_stmtexpr(x, (uint32_t)i))
                unseq_node(x, (uint32_t)i);
    }
    if (x->hascall && hasreg && x->fa.len)   /* a ?:, && or || splits its operands over blocks, where no operand order can be checked */
        unsup(x, "a call in a function with a conditional expression value (?:, && or ||) and memory");
}

/* ---- the state ---- */

void push_hy(St *s, PsT t) { vec_push(&s->hy, t); }

/* A state's cells are one block (slots, then field arrays), so a copy and a join are one loop each; a region added after the field arrays is counted here. */
size_t st_cells(const Ctx *x) { return x->sl.len + x->fa.len; }

St *st_init(Ctx *x, unsigned rg)
{
    size_t i;
    char nm[48];
    St *s = xa(x, sizeof *s);
    vec_push(&x->sts, s);
    s->loc = xa(x, st_cells(x) * sizeof(PsT));
    s->mem = s->loc + x->sl.len;
    for (i = 0; i < x->sl.len; i++) {
        const Slot *sl = &x->sl.data[i];
        if (sl->param)
            snprintf(nm, sizeof nm, "p%zu_%.14s", i, sym_name(x, sl->sym));
        else if (sl->reg)
            snprintf(nm, sizeof nm, "t%zu_r%u", i, rg);
        else
            snprintf(nm, sizeof nm, "v%zu_%.14s_r%u", i, sym_name(x, sl->sym), rg);
        s->loc[i] = ps_var(&x->ps, nm, PS_BV, sl->w);
    }
    for (i = 0; i < x->fa.len; i++) {
        const FArr *a = &x->fa.data[i];
        if (rg == 0 || !a->stored)
            s->mem[i] = a->mem0;
        else {
            snprintf(nm, sizeof nm, "M%zu_r%u", i, rg);
            s->mem[i] = ps_var(&x->ps, nm, PS_ARR, a->w);
        }
    }
    return s;
}

St *st_copy(Ctx *x, const St *s)
{
    St *r = xa(x, sizeof *r);
    vec_push(&x->sts, r);
    r->loc = xa(x, st_cells(x) * sizeof(PsT));
    r->mem = r->loc + x->sl.len;
    memcpy(r->loc, s->loc, st_cells(x) * sizeof(PsT));
    r->hy.data = NULL;
    r->hy.len = 0;
    r->hy.cap = 0;
    r->next = NULL;
    {
        size_t i;
        for (i = 0; i < s->hy.len; i++)
            vec_push(&r->hy, s->hy.data[i]);
    }
    return r;
}

/* ---- goals ---- */

void add_goal(Ctx *x, St *s, SrcLoc loc, const char *label, PsT g)
{
    PsT pc = and_all(x, s->hy.data, s->hy.len), term = pc ? op2(x, PS_IMP, pc, g) : g;
    size_t i;
    Goal n;
    for (i = 0; i < x->goals.len; i++) {
        Goal *o = &x->goals.data[i];
        if (o->region == x->cur && o->loc == loc && !strcmp(o->label, label)) {
            o->conj = op2(x, PS_AND, o->conj, term);
            return;
        }
    }
    n.loc = loc; n.label = label; n.region = x->cur; n.conj = term;
    vec_push(&x->goals, n);
}


/* The states that reached one block, as one: after the hypotheses they share, each path's own are R_i, and the join assumes
 * their disjunction; a slot or allocation that differs is `ite(R_0, v_0, ite(R_1, v_1, ... v_n))` (the R_i exclude each other:
 * two paths part at a branch, whose condition or its negation is among their own hypotheses). */
St *merge(Ctx *x, St *list)
{
    size_t n = 0, p, i, k;
    St *q, **v, *r;
    PsT *R, dis;
    for (q = list; q; q = q->next)
        n++;
    if (n == 1)
        return list;
    v = xa(x, n * sizeof *v);
    R = xa(x, n * sizeof *R);
    for (q = list, i = 0; q; q = q->next)
        v[i++] = q;
    for (p = 0; p < v[0]->hy.len; p++) {
        bool same = true;
        for (i = 1; i < n; i++)
            same &= p < v[i]->hy.len && v[i]->hy.data[p] == v[0]->hy.data[p];
        if (!same)
            break;
    }
    for (i = 0; i < n; i++) {
        R[i] = and_all(x, v[i]->hy.data + p, v[i]->hy.len - p);
        if (!R[i])
            unsup(x, "a join of paths with nothing between them");
    }
    dis = R[0];
    for (i = 1; i < n; i++)
        dis = op2(x, PS_OR, dis, R[i]);
    r = st_copy(x, v[0]);
    r->hy.len = p;
    push_hy(r, dis);
    for (k = 0; k < st_cells(x); k++) {     /* every cell: a slot, a field array */
        PsT val = v[n - 1]->loc[k];
        bool same = true;
        for (i = 0; i + 1 < n; i++)
            same &= v[i]->loc[k] == val;
        if (!same)
            for (i = n - 1; i-- > 0;)
                val = ps_ite(&x->ps, R[i], v[i]->loc[k], val);
        r->loc[k] = val;
    }
    return r;
}
