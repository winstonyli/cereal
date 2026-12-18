/* prove_state.c - the symbolic state of --prove: values, slots, allocations, the per-path state, goals and the join
 * (docs/PROVE_OBLIGATIONS_DESIGN.md); the scan that finds them is prove_scan.c. */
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

PsT and_all(Ctx *x, const PsT *t, size_t n)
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
    if (win_opq(x, al))                  /* a pointer value of the member's own type, nothing to read */
        return type_canon(&x->c->tt, ty) == a->mty;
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

/* A window owns no storage: a lookup keyed (allocation, byte offset) goes to the allocation it lies in, at the summed offset. */
void home(Ctx *x, int *al, uint32_t *off)
{
    while (*al >= 0 && x->al.data[*al].win) {
        *off += x->al.data[*al].poff;
        *al = x->al.data[*al].parent;
    }
}

/* The integer array of allocation al at byte offset off (every pointer parameter has one at 0 for now). */
int farr_of(Ctx *x, int al, uint32_t off)
{
    size_t i;
    if (al >= 0 && win_opq(x, al))
        unsup(x, "an access through the address of a member the model does not hold");
    home(x, &al, &off);
    for (i = 0; i < x->fa.len; i++)
        if (x->fa.data[i].al == al && x->fa.data[i].off == off)
            return farr_rep(x, i);
    unsup(x, "a field that is not one of the pointer's integer arrays");
    return -1;
}

/* The sort of field array i: the arrays of a class (a width shared by all its arrays) are one array of arrays, slot -> unit offset -> integer. */
int farr_sort(Ctx *x, size_t i)
{
    return x->cmask >> wix(x->fa.data[i].w) & 1 ? PS_ARR2 : PS_ARR;
}

/* The field array whose SMT array holds field array i's contents: the first of its width when that width is a class, else itself. */
int farr_rep(Ctx *x, size_t i)
{
    size_t j = i;
    if (x->cmask >> wix(x->fa.data[i].w) & 1)
        for (j = 0; x->fa.data[j].w != x->fa.data[i].w; j++)
            ;
    return (int)j;
}

/* Where the integer at byte offset off of the element pointer p names lives: in a class (a width shared by all its arrays) the slot is
 * the object's own array (a fixed one's allocation number; a free one's variable) and the index is the integer's address in the object
 * in units of the width (the leaf's offset, a window's included, plus the element index times the element size, each divided by the width,
 * which the alignment check makes exact) plus a free object's base, all 64-bit mod 2^64.  Two accesses of one width to the same bytes
 * then reach one (slot, index), and two to different bytes of real objects never do (equal widths cannot half-overlap, and a real
 * object's bytes span under 2^64 units), so only different widths over one memory stay out of reach.  Outside a class it is the element
 * index (slot 0), the array being the field's alone. */
/* The slot and base of allocation al in the class of width w, as the function is entered: made on first use. */
static PsT *aroot(Ctx *x, int al, unsigned w)
{
    PsT *b = &x->abase[((size_t)al * 4 + wix(w)) * 2];
    char nm[48];
    if (b[0])
        return b;
    if (AFREE(&x->al.data[al])) {       /* it may be any element of any slot: a part of one fixed object or of a free one (a base below 0 is a place before the other's start), but one object, so one spanning two fixed ones is not modelled (banner entry 0) */
        snprintf(nm, sizeof nm, "as%d_%u", al, w);
        b[0] = ps_var(&x->ps, nm, PS_BV, PS_SLOTW);
        snprintf(nm, sizeof nm, "ab%d_%u", al, w);
        b[1] = ps_var(&x->ps, nm, PS_BV, 64);
    } else                              /* a parameter, local object or string literal: its own slot and no base, so no two share an element and nothing is assumed of them */
        b[0] = ps_bvc(&x->ps, PS_SLOTW, (uint64_t)al);
    return b;
}

/* Makes every allocation's slot and base in every class width now (aroot makes them on first use): a loop region's frame addresses must
 * be over variables older than the region (prove_frame.c), and these are one value for the whole function, whenever first made. */
void aroot_all(Ctx *x)
{
    size_t al;
    unsigned wi;
    for (al = 0; x->abase && al < x->al.len; al++)
        for (wi = 0; wi < 4; wi++)
            if (x->cmask >> wi & 1)
                (void)aroot(x, (int)al, 8u << wi);
}

/* A fresh store puts a new object behind path allocation al: its length is len, and where it lies is unknown again (the old object's slot
 * and base, and whatever the path learned of them, are not the new one's). */
void obj_remake(Ctx *x, St *s, int al, PsT len)
{
    size_t i;
    for (i = 0; i < x->sl.len; i++)
        if (x->sl.data[i].kind == SK_LEN && x->sl.data[i].al == al)
            s->loc[i] = x->sl.data[i].off ? ps_fresh(&x->ps, PS_BV, x->sl.data[i].w) : len;
}

Addr aaddr(Ctx *x, const St *s, Val p, uint32_t off)
{
    const FArr *f;
    int al = p.al, h, at;
    uint32_t o = off, wb;
    uint64_t k;
    PsT *b, t;
    Addr a = {0, p.t};
    if (!x->cmask || al < 0)
        return a;
    f = &x->fa.data[farr_of(x, al, off)];
    if (!(x->cmask >> wix(f->w) & 1))
        return a;
    home(x, &al, &o);
    wb = f->w / 8u;
    for (h = p.al; x->al.data[h].win == WIN_MEM; h = x->al.data[h].parent)      /* a member window carries its parent's element index */
        ;
    k = x->al.data[h].elem_bytes;       /* the bytes one step of p's index spans */
    if (o % wb || k % wb || x->al.data[al].align % wb)      /* natural alignment gives none: a field packed by pragma or attribute, an array of packed records, a pointee type aligned below the width (the object may start mid-unit of another allocation's) */
        unsup(x, "an integer not aligned to its width");
    at = obj_slot(x, al, 1 + 2 * wix(f->w));
    b = at >= 0 ? &s->loc[at] : aroot(x, al, f->w);         /* the object's slot and base in this class: the state's when a fresh store may re-make it */
    a.slot = b[0];
    t = p.t;
    if (k / wb != 1)
        t = op2(x, PS_BVMUL, t, ps_bvc(&x->ps, 64, k / wb));
    if (o / wb)
        t = op2(x, PS_BVADD, t, ps_bvc(&x->ps, 64, o / wb));
    a.idx = b[1] ? op2(x, PS_BVADD, t, b[1]) : t;
    return a;
}

/* The integer at a in class array (or plain array) m, and m with it replaced by v. */
PsT mem_sel(Ctx *x, PsT m, Addr a)
{
    return op2(x, PS_SEL, a.slot ? op2(x, PS_SEL, m, a.slot) : m, a.idx);
}

PsT mem_put(Ctx *x, PsT m, Addr a, PsT v)
{
    if (!a.slot)
        return ps_store(&x->ps, m, a.idx, v);
    return ps_store(&x->ps, m, a.slot, ps_store(&x->ps, op2(x, PS_SEL, m, a.slot), a.idx, v));
}

/* The inverse of mem_put: whether memory term m is mem_put(b, a, v) for some v, and then its base memory b and address a (a class's shape
 * first, so a class store is not read as a store at its slot). */
bool mem_unput(Ctx *x, PsT m, PsT *b, Addr *a)
{
    PsNode n = *ps_at(&x->ps, m), v;
    if (n.op != PS_STORE)
        return false;
    v = *ps_at(&x->ps, n.c);
    if (v.op == PS_STORE && ps_at(&x->ps, v.a)->op == PS_SEL && ps_at(&x->ps, v.a)->a == n.a && ps_at(&x->ps, v.a)->b == n.b) {
        a->slot = n.b;
        a->idx = v.b;
    } else {
        a->slot = 0;
        a->idx = n.b;
    }
    *b = n.a;
    return true;
}

/* Fact b2, for a class: an object fits the address space, so its length times its element size in units of the narrowest class width it has is
 * below 2^64.  Then the element index's scaled product cannot wrap inside the object, and two elements of one object stay two indices.  0: no fact owed. */
PsT class_fit(Ctx *x, int al)
{
    const Alloc *a = &x->al.data[al];
    uint64_t k = 0;
    size_t i;
    if (!x->cmask || a->win || a->nelem)
        return 0;
    for (i = 0; i < x->fa.len; i++) {
        const FArr *f = &x->fa.data[i];
        if (f->al == al && x->cmask >> wix(f->w) & 1 && a->elem_bytes % (f->w / 8u) == 0 && a->elem_bytes / (f->w / 8u) > k)
            k = a->elem_bytes / (f->w / 8u);
    }
    return k > 1 ? op2(x, PS_BVULE, a->len0, ps_bvc(&x->ps, 64, UINT64_MAX / k)) : 0;
}

/* A symbol read off a retained spec stands for this function's parameter at the same position; its other locals mean nothing here
 * (their ids can equal this body's own). */
uint32_t bound_sym(Ctx *x, uint32_t sym)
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
        if (x->sl.data[i].sym == sym && x->sl.data[i].kind == (reg ? SK_REG : SK_INT))      /* an integer slot: a pointer entry is found by its own lookup */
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
        if (x->sl.data[i].kind == (reg ? SK_PREG : SK_PTR) && x->sl.data[i].sym == sym)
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
        if (x->sl.data[i].kind == SK_PTR && x->sl.data[i].sym == sym)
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
 * memory a call changes: every query is a Bool of its own, so the Bool alone proves nothing.  Any other
 * allocation has one variable, which nothing changes.  Null only if it has no elements (the Bool is ANDed with `len == 0`: a NULL has none, so a pointer known to have one is not null, even past a call: that rests on the banner's "a call does not re-point a pointer field"; a non-null pointer may have none). */
PsT ptr_isnull(Ctx *x, const St *s, Val v)
{
    char nm[48];
    PsT b;
    if (x->al.data[v.al].nelem || param_rec(x, v.al))
        return notq(x, ps_true(&x->ps));
    if (x->al.data[v.al].parent >= 0) {
        b = ps_fresh(&x->ps, PS_BOOL, 0);
    } else {
        snprintf(nm, sizeof nm, "nul%d", v.al);
        b = ps_var(&x->ps, nm, PS_BOOL, 0);
    }
    return op2(x, PS_AND, b, op2(x, PS_EQ, alen(x, s, v.al), ps_bvc(&x->ps, 64, 0)));      /* a NULL has no elements: $len(p) >= 1 makes p non-null */
}

/* The path allocation of the pointer field at byte offset poff of allocation parent; -1 when there is none. */
int path_find(Ctx *x, int parent, uint32_t poff)
{
    size_t i;
    for (i = 0; i < x->al.len; i++)
        if (x->al.data[i].parent == parent && x->al.data[i].poff == poff && parent >= 0 && !x->al.data[i].win)
            return (int)i;
    return -1;
}

/* The path allocation of the pointer field at byte offset poff of allocation parent, through its windows. */
int path_at(Ctx *x, int parent, uint32_t poff)
{
    home(x, &parent, &poff);
    return path_find(x, parent, poff);
}

/* The window (an array member's with arr, else a member's) over the member of type mty at byte offset poff of the element of allocation parent; -1 when there is none. */
int win_find(Ctx *x, int parent, uint32_t poff, TypeId mty, bool arr)
{
    size_t i;
    for (i = 0; i < x->al.len; i++) {
        const Alloc *a = &x->al.data[i];
        if (a->win && (a->win == WIN_ARR) == arr && a->parent == parent && a->poff == poff && a->mty == mty)
            return (int)i;
    }
    return -1;
}

/* The canonical type ty with its qualifiers dropped at every pointer depth: two pointer types are one level when these are equal.
 * Interns the unqualified pointer types it builds (lowering does too, tcfg.c). */
TypeId ptr_canon(Ctx *x, TypeId ty)
{
    TypeTable *tt = &x->c->tt;
    ty = TYPE_UNQUAL(type_canon(tt, ty));
    return is_ptr(x->c, ty) ? type_ptr(tt, ptr_canon(x, pointee(x->c, ty))) : ty;
}

/* The level of a pointer of type ty: its ptr_canon when some object has elements of that type (Alloc.mty: a `T **`'s pointee or an
 * array of pointers; a window's bytes are its home's), 0 when none has. */
static TypeId ptr_level(Ctx *x, TypeId ty)
{
    size_t j;
    ty = ptr_canon(x, ty);
    for (j = 0; j < x->al.len; j++)
        if (!x->al.data[j].win && !x->al.data[j].rec && x->al.data[j].mty == ty)
            return ty;
    return 0;
}

/* The innermost level on the way from record rec down to the pointer member at byte offset *off that is some object's own type (a
 * parameter's, a local's, a result's or a path's: only such an object can lie at that level of another), with *off made the offset
 * there; 0 when none is.  The last level is the pointer itself, the type of an object of pointer elements (ptr_level; offset 0), the
 * ones above it are records.  An array member counts by its element; an unnamed struct is walked through like any member (it is no
 * object's record, so it never names a cell). */
static TypeId cell_rec(Ctx *x, TypeId rec, uint32_t *off)
{
    TypeTable *tt = &x->c->tt;
    const Record *r = type_record(tt, rec);
    uint32_t i;
    size_t j;
    bool ok;
    for (i = 0; r && i < r->nfields; i++) {
        const Field *f = &tt->fields.data[r->fields + i];
        TypeId ty = type_canon(tt, f->ty), in;
        uint64_t lo = f->off_bits / 8, esz;
        uint32_t o;
        if (f->width || *off < lo || *off >= lo + type_size(tt, ty, &ok))
            continue;
        while (tkind(x->c, ty) == TY_ARRAY)
            ty = type_canon(tt, type_base(tt, ty));
        if (is_ptr(x->c, ty) && (in = ptr_level(x, ty)) != 0) {
            *off = 0;
            return in;
        }
        if (!type_is_record(tt, ty) || !(esz = type_size(tt, ty, &ok)))
            continue;
        o = (uint32_t)((*off - lo) % esz);
        if ((in = cell_rec(x, type_record(tt, ty)->ty, &o)) != 0) {
            *off = o;
            return in;
        }
    }
    for (j = 0; j < x->al.len; j++)
        if (x->al.data[j].rec == rec && !x->al.data[j].win)
            return rec;
    return 0;
}

/* Does an object of record outer hold one of level rec (a record: itself or an inline member at any depth; a pointer type: a member
 * of it)?  seen: the records already found not to (each is walked once, however often it is a member). */
static bool rec_holds(Ctx *x, TypeId outer, TypeId rec, U32Vec *seen)
{
    TypeTable *tt = &x->c->tt;
    const Record *r = type_record(tt, outer);
    uint32_t i;
    size_t j;
    if (outer == rec)
        return true;
    for (j = 0; j < seen->len; j++)
        if (seen->data[j] == outer)
            return false;
    vec_push(seen, outer);
    for (i = 0; r && i < r->nfields; i++) {
        TypeId ty = type_canon(tt, tt->fields.data[r->fields + i].ty);
        while (tkind(x->c, ty) == TY_ARRAY)
            ty = type_canon(tt, type_base(tt, ty));
        if (is_ptr(x->c, ty) && ptr_canon(x, ty) == rec)
            return true;
        if (type_is_record(tt, ty) && rec_holds(x, type_record(tt, ty)->ty, rec, seen))
            return true;
    }
    return false;
}

/* The key of the pointer cell at byte offset *off of allocation *al, home first.  A pointer cell is a flag (present or stale), not an
 * array, so it cannot take a symbolic base: objects that may be one share a cell.  Typed objects overlap only when one is the other or
 * its inline member, so two accesses of one pointer's bytes pass through the innermost level that is some object's own type (cell_rec;
 * an object of pointer elements is its own level, its mty) at one offset.  When a free object (a result or a path: it may be any
 * other, or lie in or around it) holds that level, the key is its type (returned, with *al -1 and *off the offset in it), whatever
 * object or window the access came through; else 0 and the home allocation's own offset. */
TypeId cell_key(Ctx *x, int *al, uint32_t *off)
{
    U32Vec seen = {0};
    uint32_t ro;
    TypeId rec;
    size_t j;
    home(x, al, off);
    if (*al < 0 || (!x->al.data[*al].rec && !x->al.data[*al].mty))
        return 0;
    ro = 0;
    if (x->al.data[*al].rec) {
        ro = *off;
        rec = cell_rec(x, x->al.data[*al].rec, &ro);
    } else
        rec = x->al.data[*al].mty;
    for (j = 0; rec && j < x->al.len; j++) {
        const Alloc *c = &x->al.data[j];
        if (c->win || !AFREE(c))
            continue;
        if (c->rec ? rec_holds(x, c->rec, rec, &seen) : c->mty == rec)
            break;
    }
    vec_free(&seen);
    if (!rec || j == x->al.len)
        return 0;
    *al = -1;
    *off = ro;
    return rec;
}

/* The slot of the pointer cell at byte offset off of allocation al; -1 when the function stores no pointer there. */
int cell_find(Ctx *x, int al, uint32_t off)
{
    size_t i;
    TypeId rec;
    if (al < 0)
        return -1;
    rec = cell_key(x, &al, &off);
    for (i = 0; i < x->sl.len; i++)
        if (x->sl.data[i].kind == SK_CELL && x->sl.data[i].al == al && x->sl.data[i].off == off && (!rec || x->sl.data[i].sym == rec))
            return (int)i;
    return -1;
}

/* The slot of attribute at of path allocation al, an object a fresh store re-makes: its length (0), or its slot (1 + 2 * wix) and base (2 + 2 * wix)
 * in the class of one width; -1 when it has none. */
int obj_slot(Ctx *x, int al, uint32_t at)
{
    size_t i;
    for (i = 0; i < x->sl.len; i++)
        if (x->sl.data[i].kind == SK_LEN && x->sl.data[i].al == al && x->sl.data[i].off == at)
            return (int)i;
    return -1;
}

/* The allocation whose length bounds an index into al: a member window is indexed by its parent's element index. */
int bnd(Ctx *x, int al)
{
    while (al >= 0 && x->al.data[al].win == WIN_MEM)
        al = x->al.data[al].parent;
    return al;
}

/* The length of allocation al in state s: every reader's one way in (docs/PROVE_READBACK_PLAN.md, F2).  Its slot's term when a fresh
 * store may re-make it, else the entry length. */
PsT alen(Ctx *x, const St *s, int al)
{
    int i;
    al = bnd(x, al);
    i = obj_slot(x, al, 0);
    return i >= 0 ? s->loc[i] : x->al.data[al].len0;
}

/* Is anc a proper ancestor of path allocation al, or a window whose bytes al lies in (a window beside its home, two windows that meet, a
 * window beside a pointer field under it)? */
bool path_under(Ctx *x, int al, int anc)
{
    const Alloc *w = &x->al.data[anc];
    int a;
    for (a = x->al.data[al].parent; a >= 0; a = x->al.data[a].parent)
        if (a == anc)
            return true;
    if (w->win) {
        uint32_t wlo = 0, whi;
        int wh = anc;
        home(x, &wh, &wlo);
        whi = w->elem_bytes ? wlo + w->elem_bytes * (w->win == WIN_ARR ? (uint32_t)w->nelem : 1) : UINT32_MAX;
        for (a = al; a >= 0; a = x->al.data[a].parent) {
            const Alloc *c = &x->al.data[a];
            int ch = a;
            uint32_t co = 0;
            if (a == anc)
                continue;
            if (c->win) {
                home(x, &ch, &co);
            } else if (c->parent >= 0) {
                ch = c->parent;
                co = c->poff;
                home(x, &ch, &co);
            } else {
                continue;
            }
            if (ch == wh && co >= wlo && co < whi)
                return true;
        }
    }
    return false;
}


/* Is allocation al an array of pointers: neither a record nor an integer array (make_alloc gives every other allocation one)? */
bool ptr_elems(Ctx *x, int al)
{
    size_t i;
    int h = al;
    uint32_t o = 0;
    if (x->al.data[al].rec || x->al.data[al].win == WIN_MEM)
        return false;
    home(x, &h, &o);        /* an array window's integer array is its home's, at its offset */
    for (i = 0; i < x->fa.len; i++)
        if (x->fa.data[i].al == h && x->fa.data[i].off == o)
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
    home(x, parent, poff);
    return true;
}

/* The allocation a pointer expression walks from, read off its tree; -1 when it walks from none. */
int ptr_root(Ctx *x, uint32_t n)
{
    const TNode *t = nd(x->L, n);
    int a, parent;
    uint32_t poff;
    const char *why;
    switch (t->op) {
    case TO_PTRADD: case TO_CAST: case TO_DEREF: return ptr_root(x, kid(x->L, n, 0));
    case TO_ADDR:
        if (nd(x->L, kid(x->L, n, 0))->op == TO_FIELD) {      /* a decayed array member: its array window; else the window over the member's bytes */
            uint32_t d2, off2;
            TypeId mty = type_canon(&x->c->tt, nd(x->L, kid(x->L, n, 0))->ty);
            if (field_chain(x, kid(x->L, n, 0), &d2, &off2, &why) && (parent = chain_alloc(x, d2)) >= 0) {
                a = tkind(x->c, mty) == TY_ARRAY ? win_find(x, parent, off2, mty, true) : -1;
                return a >= 0 ? a : win_find(x, parent, off2, mty, false);
            }
            return -1;
        }
        if (nd(x->L, kid(x->L, n, 0))->op == TO_DEREF)       /* &*e is e (so &p[k] names p's allocation) */
            return ptr_root(x, kid(x->L, kid(x->L, n, 0), 0));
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

int ptr_alloc(Ctx *x, uint32_t n)
{
    int a = ptr_root(x, n);
    if (a < 0)
        unsup(x, "a pointer that is not a parameter plus an index");
    return a;
}

/* Is t the constant 0 (a pointer offset that owes no bounds goal)? */
bool is_const0(Ctx *x, PsT t) { return ps_at(&x->ps, t)->op == PS_BVC && !ps_at(&x->ps, t)->k; }


/* ---- the state ---- */

void push_hy(St *s, PsT t) { vec_push(&s->hy, t); }

/* A state's cells are one block (slots, then field arrays), so a copy and a join are one loop each; a region added after the field arrays is counted here. */
size_t st_cells(const Ctx *x) { return x->sl.len + x->fa.len; }

/* The entry terms: a parameter's value as the caller passed it (p<slot>_<name>, the name put_model parses back) and a field array's
 * contents at entry (M<i>), a length slot's entry length.  Other cells start fresh in region 0; a loop region starts from its arrivals. */
void st_entries(Ctx *x)
{
    size_t i;
    char nm[48];
    for (i = 0; i < x->fa.len; i++) {
        snprintf(nm, sizeof nm, "M%zu", i);
        x->cell[x->sl.len + i].entry = ps_var(&x->ps, nm, farr_sort(x, i), x->fa.data[i].w);
    }
    for (i = 0; i < x->sl.len; i++) {
        const Slot *sl = &x->sl.data[i];
        if (sl->kind == SK_LEN)         /* the entry length; a fresh store makes it fresh at the loops that run it (loop_stores) */
            x->cell[i].entry = sl->off ? aroot(x, sl->al, 8u << (sl->off - 1) / 2)[(sl->off - 1) % 2] : x->al.data[sl->al].len0;
        if (!sl->param)
            continue;
        snprintf(nm, sizeof nm, "p%zu_%.14s", i, sym_name(x, sl->sym));
        x->cell[i].entry = ps_var(&x->ps, nm, PS_BV, sl->w);
    }
}

/* A fresh variable for cell i in region rg. */
PsT cell_fresh(Ctx *x, size_t i, unsigned rg)
{
    char nm[48];
    const Slot *sl = i < x->sl.len ? &x->sl.data[i] : NULL;
    if (!sl)
        snprintf(nm, sizeof nm, "M%zu_r%u", i - x->sl.len, rg);
    else if (sl->kind != SK_INT && sl->kind != SK_PTR)      /* a register or a pointer cell: no symbol */
        snprintf(nm, sizeof nm, "t%zu_r%u", i, rg);
    else
        snprintf(nm, sizeof nm, "v%zu_%.14s_r%u", i, sym_name(x, sl->sym), rg);
    return ps_var(&x->ps, nm, sl ? PS_BV : farr_sort(x, i - x->sl.len), sl ? sl->w : x->fa.data[i - x->sl.len].w);
}

/* Region 0's state: every cell with an entry term holds it, the others are free. */
St *st_init(Ctx *x)
{
    size_t i;
    St *s = xa(x, sizeof *s);
    vec_push(&x->sts, s);
    s->loc = xa(x, st_cells(x) * sizeof(PsT));
    s->mem = s->loc + x->sl.len;
    for (i = 0; i < st_cells(x); i++)
        s->loc[i] = x->cell[i].entry ? x->cell[i].entry : cell_fresh(x, i, 0);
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
    for (k = 0; k < st_cells(x); k++) {     /* every cell: a slot, a field array; a stale entry (no term) on any path stays stale */
        PsT val = v[n - 1]->loc[k];
        bool same = true, stale = !val;
        for (i = 0; i + 1 < n; i++) {
            same &= v[i]->loc[k] == val;
            stale |= !v[i]->loc[k];
        }
        if (stale)
            val = 0;
        else if (!same)
            for (i = n - 1; i-- > 0;)
                val = ps_ite(&x->ps, R[i], v[i]->loc[k], val);
        r->loc[k] = val;
    }
    return r;
}

/* A value-only window: the address of a member the model holds neither as a record nor as an integer. */
bool win_opq(Ctx *x, int al)
{
    const Alloc *a = &x->al.data[al];
    unsigned w;
    bool sg;
    return a->win == WIN_MEM && !a->rec && !int_ty(x, a->mty, &w, &sg);
}
