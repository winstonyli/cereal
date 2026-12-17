/* prove_scan.c - what --prove finds before it runs: the allocations, integer arrays and offset slots a function's nodes name
 * (docs/PROVE_OBLIGATIONS_DESIGN.md, docs/PROVE_POINTEE_PLAN.md). */
#include "c/prove_int.h"

/* Why an access of type ty (a field when field) has no one value per state: a volatile or atomic object may change between two
 * reads with nothing in the function writing it (p1 probe round 6).  NULL when it has. */
const char *qual_why(Ctx *x, TypeId ty, bool field)
{
    unsigned q = tquals(x->c, ty);
    if (q & TQ_VOLATILE)
        return field ? "a volatile field" : "an access through a volatile pointer";
    if (q & TQ_ATOMIC)
        return field ? "an atomic field" : "an access through an atomic pointer";
    return NULL;
}

/* The named members of record r (at byte offset base of the outer record) that lie over bytes [lo, hi): the members of an unnamed
 * struct or union are the outer record's own (lookup flattens them into one field node), so they are counted at their summed
 * offsets; an unnamed field of any other type is padding. */
static unsigned leaves_over(Ctx *x, const Record *r, uint64_t base, uint64_t lo, uint64_t hi)
{
    TypeTable *tt = &x->c->tt;
    unsigned n = 0;
    uint32_t i;
    bool ok;
    for (i = 0; i < r->nfields; i++) {
        const Field *f = &tt->fields.data[r->fields + i];
        uint64_t flo = base + f->off_bits / 8, fhi;
        if (!f->name) {
            if (!f->width && type_is_record(tt, f->ty))
                n += leaves_over(x, type_record(tt, f->ty), flo, lo, hi);
            continue;
        }
        fhi = f->width ? base + (f->off_bits + f->width + 7) / 8 : flo + type_size(tt, f->ty, &ok);
        n += flo < hi && lo < fhi;
    }
    return n;
}

/* Is the member the field node fl names the only one over its bytes?  Two members of an anonymous union would be two models of the
 * same memory (docs/PROVE_POINTEE_C1_PLAN.md, U).  A member of unknown or no size (a flexible array) shares nothing. */
static bool member_alone(Ctx *x, uint32_t fl)
{
    TypeTable *tt = &x->c->tt;
    uint64_t lo = (uint64_t)nd(x->L, fl)->val, sz;
    bool ok;
    TypeId bty = nd(x->L, kid(x->L, fl, 0))->ty;
    if (!type_is_record(tt, bty))
        return false;
    sz = type_size(tt, nd(x->L, fl)->ty, &ok);
    return !ok || !sz || leaves_over(x, type_record(tt, bty), 0, lo, lo + sz) == 1;
}

/* A field access `f1.f2...fn` ending at a DEREF or at a local object itself: that base node and the byte offset summed along the chain.  False, with the reason,
 * for what the integer arrays of an allocation cannot hold: a bit-field, a volatile or atomic field (qual_why), a union, or a chain not
 * rooted at a dereference; or a member that shares its bytes with another. */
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
        if ((*why = qual_why(x, t->ty, true)))
            return false;
        if (bty && type_is_record(tt, bty) && (type_record(tt, bty)->flags & RF_UNION)) {
            *why = "a union member";
            return false;
        }
        if (!member_alone(x, n)) {
            *why = "a member that shares its bytes with another member";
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

/* Can the address of an inline member of type ty be a window: a complete non-union record, or an integer?  Its record (0 for an integer) and size. */
static bool win_shape(Ctx *x, TypeId ty, TypeId *rec, uint32_t *bytes)
{
    TypeId et;
    bool ok;
    if (!ty || tkind(x->c, ty) == TY_ARRAY || is_ptr(x->c, ty) || obj_shape(x, ty, &et, false) != 1)
        return false;
    *rec = rec_of(x, et);
    *bytes = (uint32_t)type_size(&x->c->tt, et, &ok);
    return ok;
}

/* The integer array of the leaf at byte offset off of allocation al, made once: the only place one is made.  A window owns none, so it is the home's. */
static void fa_ensure(Ctx *x, int al, uint32_t off, unsigned w, bool sgn)
{
    size_t k;
    FArr f;
    home(x, &al, &off);
    for (k = 0; k < x->fa.len; k++)
        if (x->fa.data[k].al == al && x->fa.data[k].off == off)
            return;
    memset(&f, 0, sizeof f);
    f.al = al; f.off = off; f.w = (uint8_t)w; f.sgn = sgn;
    vec_push(&x->fa, f);
}

/* An allocation for a pointer to pt: sym names a parameter (parent PAR_PARAM) or a local object of nelem elements of type pt (PAR_OBJ);
 * a call's pointer result (PAR_LOCAL) has no sym and its call node in poff, a string literal (PAR_OBJ, no sym) its node; else it is
 * the array a pointer field of allocation parent holds at byte offset poff.  A pointee of pointer type is an allocation of pointer
 * elements with no contents of its own (docs/PROVE_POINTEE_C1_PLAN.md, L).
 * nm names it in a refusal and a witness.  A struct's integer arrays are made by scan_fields; an integer pointee's one array here.  A
 * pointee outside the subset is noted and makes no allocation (an object's shape was checked by obj_shape). */
static void make_alloc(Ctx *x, uint32_t sym, TypeId pt, int parent, uint32_t poff, uint64_t nelem, const char *nm)
{
    Alloc a;
    unsigned w;
    bool sg;
    memset(&a, 0, sizeof a);
    a.sym = sym; a.parent = parent; a.poff = poff; a.nelem = nelem;
    a.align = type_align(&x->c->tt, pt);
    snprintf(a.name, sizeof a.name, "%s", nm);
    if (parent != PAR_PARAM && parent != PAR_OBJ)
        x->assume |= 64;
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
    if (is_ptr(x->c, pt)) {                     /* pointers (a `T **`'s pointee, or an inline array of them): no integer array; an element is loaded as its load site's path */
        bool ok;
        a.elem_bytes = (uint32_t)type_size(&x->c->tt, pt, &ok);
        a.mty = ptr_canon(x, pt);
        vec_push(&x->al, a);
        return;
    }
    if (!int_ty(x, pt, &w, &sg)) {
        note(x, "the pointer %s to a non-integer", nm);
        return;
    }
    a.elem_bytes = w / 8u;
    vec_push(&x->al, a);
    fa_ensure(x, (int)x->al.len - 1, 0, w, sg);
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

/* The declaration n of a pointer local with an initialiser (`T *p = e;`): bound, when p is never stored to after it (`stored`), to the
 * allocation e names: a load of a parameter, a path or an earlier bound alias, an address, or a call's result (its node's own allocation,
 * made by scan_nodes before this declaration), all an LBind at offset 0.  A local that is stored to, or copies a stored local or a pointer
 * register, binds nothing: resolve_ptrs makes it an offset entry, and one that finds no allocation is noted "the pointer local p" and
 * refused after the scan. */
static bool at_zero(Ctx *x, uint32_t fl);
static void bind_local(Ctx *x, uint32_t n, const U32Vec *stored)
{
    const TNode *t = nd(x->L, n);
    uint32_t i = kid(x->L, n, 0);
    int a;
    size_t j;
    for (j = 0; j < stored->len; j++)           /* a local that is stored to after its initialiser holds an offset: an entry, not a bind */
        if (stored->data[j] == bound_sym(x, t->sym))
            return;
    while (nd(x->L, i)->op == TO_CAST)
        i = kid(x->L, i, 0);
    if (nd(x->L, i)->op == TO_LOAD) {           /* a copy of an entry (a stored local or a pointer register) holds an offset: an entry too, never a bind */
        const TNode *s = nd(x->L, kid(x->L, i, 0));
        if (s->op == TO_REG)
            return;
        for (j = 0; s->op == TO_SYM && j < stored->len; j++)
            if (stored->data[j] == bound_sym(x, s->sym))
                return;
    }
    if (nd(x->L, i)->op == TO_ADDR && nd(x->L, kid(x->L, i, 0))->op == TO_DEREF)       /* &p[k] has an offset: an entry */
        return;
    if (nd(x->L, i)->op == TO_ADDR && nd(x->L, kid(x->L, i, 0))->op == TO_FIELD && !at_zero(x, kid(x->L, i, 0)))      /* &p[k].m is a window at its parent's index k: an entry */
        return;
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
 * An entry with no allocation is refused after the scan, once the windows have been made (scan_nodes). */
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
                sl.sym = sym; sl.w = 64; sl.sgn = false; sl.param = false; sl.kind = reg ? SK_PREG : SK_PTR; sl.al = a;
                vec_push(&x->sl, sl);
                progress = true;
            }
        }
    } while (progress);
}

/* The address-of node n of a member of any type but a pointer (the operand is a field chain): the allocation that address names, made once.  The
 * address is a window over the member's bytes of the home allocation, which owns no storage (its contents are the parent's integer arrays) and is
 * indexed by the parent's element index.  A decayed array member the model holds also gets an array window (N elements indexed by the array index,
 * element 0 of the parent only); a member of anything but an integer or a record the model holds (a union, a packed record, a float, a flexible
 * array member) is a value only (win_opq).  True when it made one. */
static bool make_addr(Ctx *x, uint32_t n)
{
    uint32_t fl = kid(x->L, n, 0), d2, off2, wb = 0;
    const char *why2;
    TypeId mty = nd(x->L, fl)->ty, cty = type_canon(&x->c->tt, mty), et, wr = 0;
    uint64_t ne = 0;
    unsigned w;
    bool sg, ok = false, mem = false, arr = tkind(x->c, mty) == TY_ARRAY;
    int par;
    size_t before = x->al.len;
    if (is_ptr(x->c, mty) || !field_chain(x, fl, &d2, &off2, &why2) || (par = chain_alloc(x, d2)) < 0 || x->al.data[par].rec != rec_of(x, nd(x->L, d2)->ty) || !x->al.data[par].rec)
        return false;
    if (arr && (ne = obj_shape(x, mty, &et, true)) > 0) {
        if (win_find(x, par, off2, cty, true) < 0) {
            Alloc a;
            memset(&a, 0, sizeof a);
            a.sym = SYM_NONE; a.parent = par; a.poff = off2; a.nelem = ne; a.mty = cty; a.win = WIN_ARR;
            a.rec = rec_of(x, et);
            a.elem_bytes = (uint32_t)type_size(&x->c->tt, et, &ok);
            snprintf(a.name, sizeof a.name, "an array member");
            x->assume |= a.rec ? 64 | 2 : 64;
            vec_push(&x->al, a);
            if (!a.rec && int_ty(x, et, &w, &sg))      /* an integer array: the parent's one integer array at its offset */
                fa_ensure(x, par, off2, w, sg);
        }
        if (at_zero(x, fl))
            return x->al.len != before;     /* at another element it is a value only (below) */
    } else {
        mem = !arr && win_shape(x, mty, &wr, &wb);
    }
    wb = (uint32_t)type_size(&x->c->tt, mty, &ok);
    if (!ok)
        wb = 0;
    if (win_find(x, par, off2, cty, false) < 0) {
        Alloc a;
        memset(&a, 0, sizeof a);
        a.sym = SYM_NONE; a.parent = par; a.poff = off2; a.nelem = 1; a.rec = mem ? wr : 0; a.mty = cty; a.elem_bytes = wb; a.win = WIN_MEM;
        snprintf(a.name, sizeof a.name, mem ? "a member window" : "an opaque member");
        vec_push(&x->al, a);
        if (mem && !wr && int_ty(x, mty, &w, &sg))        /* an integer member: the parent keeps its one integer array (scan_fields makes the same one for a field access) */
            fa_ensure(x, par, off2, w, sg);
    }
    return x->al.len != before;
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
        if (t->op == TO_ADDR && !x->pool && nd(x->L, kid(x->L, (uint32_t)i, 0))->op == TO_FIELD) {
            make_addr(x, (uint32_t)i);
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
            sl.sym = (uint32_t)t->val; sl.w = (uint8_t)w; sl.sgn = sg; sl.param = false; sl.kind = SK_REG; sl.al = -1;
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
            sl.sym = sym; sl.w = (uint8_t)w; sl.sgn = sg; sl.param = !isdecl; sl.kind = SK_INT; sl.al = -1;
            vec_push(&x->sl, sl);
        } else if (isdecl && !x->pool && (ne = obj_shape(x, t->ty, &et, false)) > 0) {      /* a local struct or array: an allocation of known length (a by-value struct parameter is not one) */
            make_alloc(x, sym, et, PAR_OBJ, 0, ne, cident(c, s->name));
        } else {
            note(x, "the object %s of a type outside the subset", cident(c, s->name));
        }
    }
    resolve_ptrs(x, &unbound, &pregs);
    for (;;) {          /* an address through a pointer entry (`&n->m`, n = &p[i].n) names its base only once resolve_ptrs has: make what that made possible */
        bool more = false;
        for (i = 0; !x->pool && i < e->nodes.len; i++)
            if (e->nodes.data[i].op == TO_ADDR && nd(x->L, kid(x->L, (uint32_t)i, 0))->op == TO_FIELD)
                more |= make_addr(x, (uint32_t)i);
        if (!more)
            break;
        resolve_ptrs(x, &unbound, &pregs);
    }
    for (j = 0; j < pregs.len; j++)      /* only now: a window made above may be what a register waited for */
        if (pslot_of(x, pregs.data[j], true) < 0) {
            note(x, "a pointer register with no single allocation");
            break;
        }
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
        fa_ensure(x, al, off, w, sg);
    }
}

/* The body stores cell i (st_cells order): a loop region starts it fresh. */
static void mark(Ctx *x, size_t i) { x->cell[i].stored = true; }

static int fa_find(Ctx *x, int al, uint32_t off)
{
    size_t i;
    home(x, &al, &off);
    for (i = 0; al >= 0 && i < x->fa.len; i++)
        if (x->fa.data[i].al == al && x->fa.data[i].off == off)
            return (int)x->sl.len + farr_rep(x, i);
    return -1;
}

/* The cell (st_cells order) a store to target tg writes, from lookups that never refuse; -1 when it is not known. */
int store_cell(Ctx *x, uint32_t tg)
{
    const TNode *t = nd(x->L, tg);
    uint32_t d, off;
    const char *why;
    int k;
    switch (t->op) {
    case TO_SYM: return (k = slot_of(x, t->sym, false)) >= 0 ? k : pslot_of(x, t->sym, false);
    case TO_REG: return (k = slot_of(x, (uint32_t)t->val, true)) >= 0 ? k : pslot_of(x, (uint32_t)t->val, true);
    case TO_DEREF: return is_ptr(x->c, t->ty) ? cell_find(x, ptr_root(x, tg), 0) : fa_find(x, ptr_root(x, tg), 0);
    case TO_FIELD:
        if (!field_chain(x, tg, &d, &off, &why))
            return -1;
        return is_ptr(x->c, t->ty) ? cell_find(x, chain_alloc(x, d), off) : fa_find(x, chain_alloc(x, d), off);
    default: return -1;
    }
}

/* Is the field chain fl rooted at element 0 by construction: a local object or a dereference of its address, or a dereference of a loaded
 * parameter, bound alias or pointer field, or of the address of a member chain that is (a pointer sum, a pointer entry, a register or a call
 * may be at another element)? */
static bool at_zero(Ctx *x, uint32_t fl)
{
    uint32_t d, off, pn;
    const char *why;
    if (!field_chain(x, fl, &d, &off, &why))
        return false;
    if (nd(x->L, d)->op != TO_DEREF)
        return obj_base(x, d) >= 0;
    pn = kid(x->L, d, 0);
    if (nd(x->L, pn)->op == TO_ADDR)
        return obj_base(x, pn) >= 0 || (nd(x->L, kid(x->L, pn, 0))->op == TO_FIELD && at_zero(x, kid(x->L, pn, 0)));
    if (nd(x->L, pn)->op != TO_LOAD)
        return false;
    pn = kid(x->L, pn, 0);
    return nd(x->L, pn)->op == TO_SYM ? pslot_of(x, nd(x->L, pn)->sym, false) < 0 : nd(x->L, pn)->op == TO_FIELD;
}

/* Is store node st a fresh store (docs/PROVE_READBACK_PLAN.md, F1): a call's result put straight into a pointer field whose path
 * allocation nothing else in the function names?  That path allocation, else -1.  Read off the tree and the scan's tables, so the
 * scan, the evaluator and the loop-head rule agree on every node.  (a) the target is a pointer field with a path allocation; (b) the
 * value is a call, under casts.
 * (c) the holder is named at offset 0 by construction: a local object or a dereference of its address, or a dereference of a loaded
 * parameter, bound alias or pointer field (a pointer sum, a pointer entry, a register or a call may be at another element, where
 * there is no path allocation).
 * (d) nothing else names the path allocation: no child of it, no bound alias, no pointer entry.  A pointer to it held across the
 * store would name the old object in the code and the new one here. */
int fresh_store(Ctx *x, uint32_t st)
{
    uint32_t tg, vn, d, off;
    const char *why;
    uint32_t ho;
    TypeId hk;
    int h, hh, P;
    size_t i;
    if (nd(x->L, st)->op != TO_STORE)
        return -1;
    tg = kid(x->L, st, 0);
    vn = kid(x->L, st, 1);
    if (nd(x->L, tg)->op != TO_FIELD || !is_ptr(x->c, nd(x->L, tg)->ty))
        return -1;
    while (nd(x->L, vn)->op == TO_CAST)
        vn = kid(x->L, vn, 0);
    if (nd(x->L, vn)->op != TO_CALL || !field_chain(x, tg, &d, &off, &why))
        return -1;
    if (!at_zero(x, tg))
        return -1;
    h = chain_alloc(x, d);
    if (h < 0 || !x->al.data[h].rec || (P = path_at(x, h, off)) < 0)
        return -1;
    if (path_named(x, P))
        return -1;
    hh = h;
    ho = off;
    hk = cell_key(x, &hh, &ho);
    for (i = 0; i < x->al.len; i++) {
        int a = x->al.data[i].parent;
        uint32_t ao = x->al.data[i].poff;
        if (hk && (int)i != P && a >= 0 && !x->al.data[i].win && cell_key(x, &a, &ao) == hk && ao == ho)      /* (e) another path shares the holder's cell (its holder may be this one): the new object is not the only one */
            return -1;
    }
    return P;
}

/* Does anything but its holder's cell name path allocation P: a child of it, a bound alias, a pointer entry?  A pointer to it held
 * across a re-make would name the old object in the code and the new one after it (fresh_store's (d); a stale cell read, cell_read). */
bool path_named(Ctx *x, int P)
{
    size_t i;
    for (i = 0; i < x->al.len; i++)
        if (x->al.data[i].parent == P)
            return true;
    for (i = 0; i < x->lb.len; i++)
        if (x->lb.data[i].al == P)
            return true;
    for (i = 0; i < x->sl.len; i++)
        if ((x->sl.data[i].kind == SK_PTR || x->sl.data[i].kind == SK_PREG) && x->sl.data[i].al == P)
            return true;
    return false;
}

/* The pointer cell whose path allocation al is (a load through the cell reaches al), else -1.  A window is not one. */
int path_cell(Ctx *x, int al)
{
    const Alloc *a = &x->al.data[al];
    return a->parent < 0 || a->win ? -1 : cell_find(x, a->parent, a->poff);
}

/* May a read of stale cell c re-make its objects (cell_read): each path allocation of c has its length slot (scan_cells) and nothing
 * else names it (path_named)?  Then the read gives each a new object, which the function has not seen, instead of refusing. */
bool cell_remakable(Ctx *x, int c)
{
    size_t i;
    for (i = 0; i < x->al.len; i++)
        if (path_cell(x, (int)i) == c && (obj_slot(x, (int)i, 0) < 0 || path_named(x, (int)i)))
            return false;
    return true;
}

/* A length slot for path allocation P, and per class its slot and base (aaddr reads the pair as neighbours), unless it has them. */
static void len_slots(Ctx *x, int P)
{
    Slot sl;
    uint32_t at;
    if (obj_slot(x, P, 0) >= 0)
        return;
    memset(&sl, 0, sizeof sl);
    sl.sym = SYM_NONE; sl.w = 64; sl.kind = SK_LEN; sl.al = P;
    vec_push(&x->sl, sl);
    for (at = 1; at <= 8; at++)
        if (x->cmask >> (at - 1) / 2 & 1) {
            sl.off = at; sl.w = at % 2 ? PS_SLOTW : 64;
            vec_push(&x->sl, sl);
        }
}

/* A slot per pointer cell the function stores to (W1), and a length slot per path allocation a fresh store or a stale read may re-make.  The holder must be known, and neither be nor lie under an element of an array
 * of pointers: that allocation is one per load site, so another load of the same element would be another cell and read as present.
 * A pointer stored through an integer or struct allocation gets no cell: the store refuses (ev_store). */
static void scan_cells(Ctx *x)
{
    El *e = x->L->e;
    size_t i;
    for (i = 0; i < e->nodes.len; i++) {
        uint32_t tg, d, off = 0;
        const TNode *g;
        const char *why;
        int al, a;
        Slot sl;
        TypeId rec;
        if (e->nodes.data[i].op != TO_STORE)
            continue;
        tg = e->kids.data[e->nodes.data[i].kid0];
        g = &e->nodes.data[tg];
        if ((g->op != TO_DEREF && g->op != TO_FIELD) || !is_ptr(x->c, g->ty))
            continue;
        if (g->op == TO_DEREF) {
            al = ptr_root(x, tg);
            if (al >= 0 && !ptr_elems(x, al))
                continue;
        } else {
            if (!field_chain(x, tg, &d, &off, &why))
                unsup(x, "%s", why);
            al = chain_alloc(x, d);
        }
        if (al < 0)
            unsup(x, "a pointer stored through a pointer that is not a parameter plus an index");
        home(x, &al, &off);
        for (a = al; a >= 0; a = x->al.data[a].parent)
            if (x->al.data[a].parent >= 0 && ptr_elems(x, x->al.data[a].parent))
                unsup(x, "a pointer stored into an object that a pointer element holds");
        if (cell_find(x, al, off) >= 0)
            continue;
        memset(&sl, 0, sizeof sl);
        sl.w = 64; sl.kind = SK_CELL; sl.sym = (rec = cell_key(x, &al, &off)) ? rec : SYM_NONE; sl.al = al; sl.off = off;
        vec_push(&x->sl, sl);
    }
    for (i = 0; i < e->nodes.len; i++) {
        int P = fresh_store(x, (uint32_t)i);
        if (P >= 0)
            len_slots(x, P);
    }
    for (i = 0; i < x->al.len; i++)         /* a stale read of a cell may re-make its path objects (cell_remakable) */
        if (path_cell(x, (int)i) >= 0 && !ptr_elems(x, x->al.data[i].parent))
            len_slots(x, (int)i);
}

/* The integer arrays of one width are one SMT array (a class) when one of them belongs to a free allocation (a call result or a path:
 * it may be any object, so it may overlap any other).  The array is an array of arrays: an object's slot (aaddr: its own for a fixed
 * one, a variable for a free one) picks its array, and aaddr indexes it by a base (free objects only) plus the leaf's byte offset and the element
 * index scaled, all in units of the width, so two accesses of one width to the same bytes hit one (slot, index) whatever the record, field, sign
 * or window they came through.  Fixed objects alone (parameters, locals) are distinct by banner entry 0: they keep their own arrays, nothing to decide. */
void class_build(Ctx *x)
{
    size_t i;
    for (i = 0; i < x->fa.len; i++)
        if (AFREE(&x->al.data[x->fa.data[i].al]))
            x->cmask |= 1u << wix(x->fa.data[i].w);
    if (x->cmask)
        x->abase = xa(x, x->al.len * 8 * sizeof *x->abase);     /* filled by aaddr */
}

/* Finds the parameters and locals, and which allocations are stored to.  A symbol outside the subset is noted and skipped, so
 * the refusal lists every one; the run ends after the scan.  A contract inherited from a prototype is scanned too: a parameter
 * only it names still gets its slot or allocation. */
void scan_syms(Ctx *x)
{
    El *e = x->L->e;
    size_t i;
    U32Vec decl = {0};
    x->refs[0] = 0;
    for (i = 0; i < e->nodes.len; i++) {
        int op = e->nodes.data[i].op;
        if (op == TO_LOCAL)
            vec_push(&decl, e->nodes.data[i].sym);
    }
    x->nobind |= x->L->labs.len > 0;      /* control may enter past a declaration: a bound local would be read unset (a switch is refused by the prover) */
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
    class_build(x);
    scan_cells(x);
    x->cell = xa(x, st_cells(x) * sizeof *x->cell);
    x->eff = xa(x, e->nodes.len);
    for (i = 0; i < e->nodes.len; i++) {
        const TNode *t = &e->nodes.data[i];
        uint32_t tg, d, off, j;
        const char *why;
        int op, c;
        unsigned f = t->op == TO_CALL ? EF_CALL : t->op == TO_STORE ? EF_STORE : 0;
        if (t->op == TO_LOAD && (e->nodes.data[e->kids.data[t->kid0]].op == TO_DEREF || e->nodes.data[e->kids.data[t->kid0]].op == TO_FIELD))
            f |= EF_MEM;
        for (j = 0; j < t->nkids; j++) {    /* kids precede parents in the node array, so each kid's bits are final */
            uint32_t k = e->kids.data[t->kid0 + j];
            if (k >= i)
                unsup(x, "a lowered tree whose operand follows its operation");
            f |= x->eff[k];
        }
        x->eff[i] = (uint8_t)f;
        if (t->op == TO_CALL)
            x->hascall = true;
        if (t->op != TO_STORE)
            continue;
        tg = e->kids.data[t->kid0];
        op = e->nodes.data[tg].op;
        c = store_cell(x, tg);
        if (c < 0 && op == TO_DEREF)                /* an unknown target refuses, saying why */
            farr_of(x, ptr_alloc(x, tg), 0);
        else if (c < 0 && op == TO_FIELD && field_chain(x, tg, &d, &off, &why)) {
            if (chain_alloc(x, d) < 0)
                unsup(x, "a pointer that is not a parameter plus an index");
            farr_of(x, chain_alloc(x, d), off);
        } else if (c >= 0 && (op == TO_DEREF || op == TO_FIELD || (op == TO_SYM && x->sl.data[c].kind == SK_INT)))      /* a slot: only a parameter's (the one slot with an entry term) is read */
            mark(x, (size_t)c);
    }
    if (x->hascall)                 /* a call may store to any of them: a loop region starts them havoced */
        for (i = 0; i < x->fa.len; i++)
            mark(x, x->sl.len + i);
}
