/* prove_smt.c - the prover's term DAG, its rewrites and its solver queries (see prove_smt.h). */
#include "prove_smt.h"

#include <stdio.h>
#include <string.h>

#include "hash.h"
#include "prove_memo.h"
#include "symx.h"

typedef VEC(PsT) PsVec;

/* ---- the DAG ---- */

void ps_free(Ps *ps) { vec_free(&ps->n); vec_free(&ps->v); sb_free(&ps->names); free(ps->vh); ps->vh = NULL; ps->vhcap = 0; }

static PsT mk(Ps *ps, int op, int sort, unsigned w, PsT a, PsT b, PsT c, uint64_t k)
{
    PsNode n;
    n.op = (uint8_t)op; n.sort = (uint8_t)sort; n.w = (uint8_t)w; n.a = a; n.b = b; n.c = c; n.k = k;
    vec_push(&ps->n, n);
    return (PsT)ps->n.len;
}

PsT ps_true(Ps *ps) { return mk(ps, PS_TRUE, PS_BOOL, 0, 0, 0, 0, 0); }
PsT ps_bvc(Ps *ps, unsigned w, uint64_t v) { return mk(ps, PS_BVC, PS_BV, w, 0, 0, 0, v); }
PsT ps_intc(Ps *ps, uint64_t v) { return mk(ps, PS_INTC, PS_INT, 0, 0, 0, 0, v); }

static const char *vname(const Ps *ps, size_t i) { return ps->names.data + ps->v.data[i].name; }

/* The slot of name in the index: the one holding it, or the empty one where it would go. */
static size_t var_slot(const Ps *ps, const char *name, size_t len)
{
    size_t m = ps->vhcap - 1, h = (size_t)hash64(name, len, 0) & m;
    while (ps->vh[h] && strcmp(vname(ps, ps->vh[h] - 1), name))
        h = (h + 1) & m;
    return h;
}

PsT ps_var(Ps *ps, const char *name, int sort, unsigned w)
{
    size_t h, i, len = strlen(name);
    if (!len || (name[0] == 'f' && strspn(name + 1, "0123456789") == len - 1))
        fatal("internal: ps_var name '%s' is empty or a fresh variable's", name);
    if (2 *(ps->v.len + 1) > ps->vhcap) {          /* grow, and put every variable back */
        free(ps->vh);
        ps->vhcap = ps->vhcap ? 2 * ps->vhcap : 64;
        ps->vh = xcalloc(ps->vhcap, sizeof *ps->vh);
        for (i = 0; i < ps->v.len; i++)
            if (ps->v.data[i].name)
                ps->vh[var_slot(ps, vname(ps, i), strlen(vname(ps, i)))] = (uint32_t)i + 1;
    }
    h = var_slot(ps, name, len);
    if (ps->vh[h]) {
        i = ps->vh[h] - 1;
    } else {
        PsVar v = { 0, (uint8_t)sort, (uint8_t)w };
        if (!ps->names.len) sb_putc(&ps->names, 0);
        v.name = (uint32_t)ps->names.len;
        sb_putn(&ps->names, name, len + 1);
        i = ps->v.len;
        vec_push(&ps->v, v);
        ps->vh[h] = (uint32_t)i + 1;
    }
    return mk(ps, PS_VAR, ps->v.data[i].sort, ps->v.data[i].w, 0, 0, 0, i);
}

PsT ps_fresh(Ps *ps, int sort, unsigned w)
{
    PsVar v = { 0, (uint8_t)sort, (uint8_t)w };
    vec_push(&ps->v, v);
    return mk(ps, PS_VAR, v.sort, v.w, 0, 0, 0, ps->v.len - 1);
}

const char *ps_name(const Ps *ps, size_t i, char buf[24])
{
    if (ps->v.data[i].name) return vname(ps, i);
    snprintf(buf, 24, "f%zu", i);
    return buf;
}

PsT ps_op(Ps *ps, int op, PsT a, PsT b)
{
    int sort = PS_BOOL;
    unsigned w = 0;
    switch (op) {
    case PS_BVADD: case PS_BVMUL: case PS_BVAND: case PS_BVOR: case PS_BVXOR: case PS_BVSUB: case PS_BVSHL: case PS_BVLSHR: case PS_BVASHR:
    case PS_BVUDIV: case PS_BVSDIV: case PS_BVUREM: case PS_BVSREM: sort = PS_BV; w = ps_at(ps, a)->w; break;
    case PS_IADD: case PS_IMUL: case PS_ISUB: sort = PS_INT; break;
    case PS_SEL: sort = PS_BV; w = ps_at(ps, a)->w; break;      /* the array's element width */
    default: break;
    }
    return mk(ps, op, sort, w, a, b, 0, 0);
}

PsT ps_resize(Ps *ps, PsT a, unsigned w, bool sign) { return mk(ps, PS_RESIZE, PS_BV, w, a, 0, 0, w | (sign ? PS_SIGNED : 0)); }
PsT ps_b2i(Ps *ps, PsT a, bool sign) { return mk(ps, PS_B2I, PS_INT, 0, a, 0, 0, sign ? PS_SIGNED : 0); }
PsT ps_store(Ps *ps, PsT arr, PsT idx, PsT val) { return mk(ps, PS_STORE, PS_ARR, ps_at(ps, arr)->w, arr, idx, val, 0); }
PsT ps_forall(Ps *ps, PsT var, PsT body) { return mk(ps, PS_FORALL, PS_BOOL, 0, var, body, 0, 0); }
PsT ps_ite(Ps *ps, PsT c, PsT a, PsT b) { return mk(ps, PS_ITE, ps_at(ps, a)->sort, ps_at(ps, a)->w, c, a, b, 0); }

PsT ps_subst(Ps *ps, PsT t, PsT var, PsT repl)
{
    PsNode n = *ps_at(ps, t);               /* a copy: building nodes may move the arena */
    PsT a, b, c;
    uint64_t vk = ps_at(ps, var)->k;
    if (n.op == PS_VAR) return n.k == vk ? repl : t;
    if (!n.a) return t;                     /* a constant */
    if (n.op == PS_FORALL) {
        if (ps_at(ps, n.a)->k == vk) return t;      /* shadowed; repl must not mention the bound variable */
        b = ps_subst(ps, n.b, var, repl);
        return b == n.b ? t : ps_forall(ps, n.a, b);
    }
    a = ps_subst(ps, n.a, var, repl);
    b = n.b ? ps_subst(ps, n.b, var, repl) : 0;
    c = n.c ? ps_subst(ps, n.c, var, repl) : 0;
    if (a == n.a && b == n.b && c == n.c) return t;
    return mk(ps, n.op, n.sort, n.w, a, b, c, n.k);
}

bool ps_has(const Ps *ps, PsT t, int op)
{
    const PsNode *n = ps_at(ps, t);
    if (n->op == op) return true;
    return (n->a && ps_has(ps, n->a, op)) || (n->b && ps_has(ps, n->b, op)) || (n->c && ps_has(ps, n->c, op));
}

/* ---- value ranges ---- */

bool ps_range(const Ps *ps, PsT t, int64_t *lo, int64_t *hi)
{
    const PsNode *n = ps_at(ps, t);
    int64_t al, ah, bl, bh, c[4];
    unsigned i, wo;
    if (n->sort != PS_BV)
        return false;
    switch (n->op) {
    case PS_BVC:
        if (n->w == 64 && n->k > (uint64_t)INT64_MAX) return false;
        *lo = *hi = (int64_t)n->k;
        return true;
    case PS_VAR:
        if (n->w >= 64) return false;
        *lo = 0; *hi = (int64_t)((UINT64_C(1) << n->w) - 1);
        return true;
    case PS_RESIZE: {                       /* the operand's bits, read signed or unsigned: its own range does not matter */
        const PsNode *o = ps_at(ps, n->a);
        bool sg = (n->k & PS_SIGNED) != 0;
        wo = o->w;
        if (wo >= n->w || wo >= 64) return false;           /* truncation, or no narrower operand */
        if (o->op == PS_BVC) {
            *lo = *hi = sg && (o->k >> (wo - 1) & 1) ? (int64_t)(o->k - (UINT64_C(1) << wo)) : (int64_t)o->k;
            return true;
        }
        if (sg) { *lo = -(int64_t)(UINT64_C(1) << (wo - 1)); *hi = (int64_t)(UINT64_C(1) << (wo - 1)) - 1; }
        else { *lo = 0; *hi = (int64_t)((UINT64_C(1) << wo) - 1); }
        return true;
    }
    case PS_BVADD: case PS_BVSUB: case PS_BVMUL:
        if (n->w != 64 || !ps_range(ps, n->a, &al, &ah) || !ps_range(ps, n->b, &bl, &bh))
            return false;
        if (n->op == PS_BVADD)
            return !__builtin_add_overflow(al, bl, lo) && !__builtin_add_overflow(ah, bh, hi);
        if (n->op == PS_BVSUB)
            return !__builtin_sub_overflow(al, bh, lo) && !__builtin_sub_overflow(ah, bl, hi);
        if (__builtin_mul_overflow(al, bl, &c[0]) || __builtin_mul_overflow(al, bh, &c[1]) ||
            __builtin_mul_overflow(ah, bl, &c[2]) || __builtin_mul_overflow(ah, bh, &c[3]))
            return false;
        *lo = *hi = c[0];
        for (i = 1; i < 4; i++) { if (c[i] < *lo) *lo = c[i]; if (c[i] > *hi) *hi = c[i]; }
        return true;
    default:
        return false;
    }
}

/* ---- bit-vectors to Int ---- */

/* The Int image of a bit-vector term is the number its bits mean, read signed or unsigned (its "view").  Every node has
 * one view (a leaf its first consumer's, an operation its first operand's, a resize its flag's); a consumer that wants
 * the other one gets a fresh Int variable defined from it (a "view change").  An add, subtract or multiply is the Int
 * operation plus an obligation that the result lies in the width's range, so that the image equals the bit-vector result. */

enum { V_NONE, V_S, V_U };

typedef struct PsImg {
    Ps *ps;
    VEC(PsT) facts;                     /* true of the real values whatever the hypotheses: leaf ranges, view changes */
    VEC(PsT) obl;                       /* obligations: an operation's Int result lies in its width's range */
    VEC(uint8_t) lv;                    /* per bit-vector variable: its view (V_NONE until a consumer asks) */
    unsigned fresh;
} PsImg;

static PsT pw2(Ps *ps, unsigned e) { return e == 64 ? mk(ps, PS_P64, PS_INT, 0, 0, 0, 0, 0) : ps_intc(ps, UINT64_C(1) << e); }
static PsT ineg(Ps *ps, PsT m) { return ps_op(ps, PS_ISUB, ps_intc(ps, 0), m); }
static PsT icmp(Ps *ps, int op, PsT a, PsT b) { return ps_op(ps, op, a, b); }

/* the value of w bits k in a view, as an Int constant */
static PsT img_const(Ps *ps, unsigned w, uint64_t k, int view)
{
    bool neg = view == V_S && (k >> (w - 1) & 1);
    return neg ? ineg(ps, ps_intc(ps, w == 64 ? 0 - k : (UINT64_C(1) << w) - k)) : ps_intc(ps, k);
}

static PsT in_range(Ps *ps, PsT r, unsigned w, int view)
{
    PsT lo = view == V_S ? ineg(ps, pw2(ps, w - 1)) : ps_intc(ps, 0), hi = pw2(ps, view == V_S ? w - 1 : w);
    return ps_op(ps, PS_AND, icmp(ps, PS_ILE, lo, r), icmp(ps, PS_ILT, r, hi));
}

/* an Int variable of the tier's own naming; 0 when ps_var (which matches by name alone) returns a variable of another sort */
static PsT int_var(Ps *ps, const char *nm)
{
    PsT t = ps_var(ps, nm, PS_INT, 0);
    return ps_at(ps, t)->sort == PS_INT ? t : 0;
}

/* v, read in view from at width w, as the value read in view to (a fresh variable, defined, when the views differ; 0 on a name clash) */
static PsT view_change(PsImg *c, PsT v, unsigned w, int from, int to)
{
    Ps *ps = c->ps;
    char nm[24];
    PsT u, zero = ps_intc(ps, 0), keep, wrap;
    if (from == to) return v;
    snprintf(nm, sizeof nm, "_n%u", c->fresh++);
    if (!(u = int_var(ps, nm))) return 0;
    if (from == V_S) {          /* v >= 0: u = v, else u = v + 2^w */
        keep = ps_op(ps, PS_AND, icmp(ps, PS_ILE, zero, v), ps_op(ps, PS_EQ, u, v));
        wrap = ps_op(ps, PS_AND, icmp(ps, PS_ILT, v, zero), ps_op(ps, PS_EQ, u, ps_op(ps, PS_IADD, v, pw2(ps, w))));
    } else {                    /* v < 2^(w-1): u = v, else u = v - 2^w */
        keep = ps_op(ps, PS_AND, icmp(ps, PS_ILT, v, pw2(ps, w - 1)), ps_op(ps, PS_EQ, u, v));
        wrap = ps_op(ps, PS_AND, icmp(ps, PS_ILE, pw2(ps, w - 1), v), ps_op(ps, PS_EQ, u, ps_op(ps, PS_ISUB, v, pw2(ps, w))));
    }
    vec_push(&c->facts, ps_op(ps, PS_OR, keep, wrap));
    return u;
}

/* t's Int image and its view; a constant takes hint's view (0: unsigned).  0 when the tier does not apply. */
static PsT img_bv(PsImg *c, PsT t, int hint, int *view);

/* the images of two operands of width w in one view (a constant follows the other operand) */
static bool img_pair(PsImg *c, PsT x, PsT y, unsigned w, int hint, PsT *ta, PsT *tb, int *view)
{
    int va, vb;
    if (ps_at(c->ps, x)->op == PS_BVC) {
        if (!(*tb = img_bv(c, y, hint, &vb)) || !(*ta = img_bv(c, x, vb, &va))) return false;
    } else {
        if (!(*ta = img_bv(c, x, hint, &va)) || !(*tb = img_bv(c, y, va, &vb))) return false;
    }
    if (!(*tb = view_change(c, *tb, w, vb, va))) return false;
    *view = va;
    return true;
}

static PsT img_bv(PsImg *c, PsT t, int hint, int *view)
{
    Ps *ps = c->ps;
    PsNode n = *ps_at(ps, t);
    PsT a, b, r;
    int v;
    if (!hint) hint = V_U;
    switch (n.op) {
    case PS_BVC:
        *view = hint;
        return img_const(ps, n.w, n.k, hint);
    case PS_VAR: {
        StrBuf nm = {0};
        char fb[24];
        if (n.sort != PS_BV) return 0;
        sb_printf(&nm, "%s.i", ps_name(ps, n.k, fb));
        a = int_var(ps, sb_cstr(&nm));
        sb_free(&nm);
        if (!a) return 0;
        while (c->lv.len <= n.k) vec_push(&c->lv, V_NONE);
        if (c->lv.data[n.k] == V_NONE) {            /* the first consumer picks the view; the range is a fact of the leaf */
            c->lv.data[n.k] = (uint8_t)hint;
            vec_push(&c->facts, in_range(ps, a, n.w, hint));
        }
        *view = c->lv.data[n.k];
        return a;
    }
    case PS_RESIZE: {
        unsigned to = (unsigned)(n.k & 0xff), from = ps_at(ps, n.a)->w;
        int want = n.k & PS_SIGNED ? V_S : V_U;
        if (to < from) return 0;                    /* truncation */
        if (to == from) return img_bv(c, n.a, hint, view);
        if (!(a = img_bv(c, n.a, want, &v))) return 0;
        *view = want;                               /* widening keeps the value */
        return view_change(c, a, from, v, want);
    }
    case PS_BVADD: case PS_BVSUB: case PS_BVMUL: {
        int64_t lo, hi;
        if (!img_pair(c, n.a, n.b, n.w, hint, &a, &b, &v)) return 0;
        r = ps_op(ps, n.op == PS_BVADD ? PS_IADD : n.op == PS_BVSUB ? PS_ISUB : PS_IMUL, a, b);
        /* a signed 64-bit term with an exact range cannot wrap; every other result owes its range */
        if (!(v == V_S && n.w == 64 && ps_range(ps, t, &lo, &hi))) vec_push(&c->obl, in_range(ps, r, n.w, v));
        *view = v;
        return r;
    }
    default:
        return 0;
    }
}

/* an Int-sorted term of the spec's exact arithmetic: no obligations, since it never wraps; a PS_B2I reads its operand's image
 * in the view it asks for; 0 when the tier does not apply */
static PsT img_int(PsImg *c, PsT t)
{
    Ps *ps = c->ps;
    PsNode n = *ps_at(ps, t);
    PsT a, b;
    int v, want;
    switch (n.op) {
    case PS_INTC: case PS_P64: return t;
    case PS_B2I:
        want = n.k & PS_SIGNED ? V_S : V_U;
        if (!(a = img_bv(c, n.a, want, &v))) return 0;
        return view_change(c, a, ps_at(ps, n.a)->w, v, want);
    case PS_IADD: case PS_ISUB: case PS_IMUL:
        if (!(a = img_int(c, n.a)) || !(b = img_int(c, n.b))) return 0;
        return ps_op(ps, n.op, a, b);
    default:
        return 0;
    }
}

/* a formula's Int image; 0 when the tier does not apply */
static PsT img_fm(PsImg *c, PsT t)
{
    Ps *ps = c->ps;
    PsNode n = *ps_at(ps, t);
    PsT a, b;
    int v;
    switch (n.op) {
    case PS_ILT: case PS_ILE:
        if (!(a = img_int(c, n.a)) || !(b = img_int(c, n.b))) return 0;
        return ps_op(ps, n.op, a, b);
    case PS_TRUE: case PS_FALSE: return t;
    case PS_VAR: return n.sort == PS_BOOL ? t : 0;
    case PS_BVULT: case PS_BVULE: case PS_BVSLT: case PS_BVSLE: {
        int want = n.op == PS_BVULT || n.op == PS_BVULE ? V_U : V_S;
        unsigned w = ps_at(ps, n.a)->w;
        if (!img_pair(c, n.a, n.b, w, want, &a, &b, &v)) return 0;
        if (!(a = view_change(c, a, w, v, want)) || !(b = view_change(c, b, w, v, want))) return 0;
        return ps_op(ps, n.op == PS_BVULT || n.op == PS_BVSLT ? PS_ILT : PS_ILE, a, b);
    }
    case PS_EQ:
        if (ps_at(ps, n.a)->sort == PS_BV) {
            if (!img_pair(c, n.a, n.b, ps_at(ps, n.a)->w, V_U, &a, &b, &v)) return 0;
            return ps_op(ps, PS_EQ, a, b);
        }
        if (ps_at(ps, n.a)->sort == PS_INT) {
            if (!(a = img_int(c, n.a)) || !(b = img_int(c, n.b))) return 0;
            return ps_op(ps, PS_EQ, a, b);
        }
        if (ps_at(ps, n.a)->sort != PS_BOOL) return 0;
        /* fall through */
    case PS_AND: case PS_OR: case PS_IMP:
        if (!(a = img_fm(c, n.a)) || !(b = img_fm(c, n.b))) return 0;
        return ps_op(ps, n.op, a, b);
    case PS_NOT:
        return (a = img_fm(c, n.a)) ? ps_op(ps, PS_NOT, a, 0) : 0;
    default:
        return 0;
    }
}

/* ---- printing ---- */

static const char *const op_name[] = {
    [PS_BVADD] = "bvadd", [PS_BVMUL] = "bvmul", [PS_BVAND] = "bvand", [PS_BVOR] = "bvor", [PS_BVXOR] = "bvxor", [PS_BVSHL] = "bvshl", [PS_BVLSHR] = "bvlshr", [PS_BVASHR] = "bvashr", [PS_BVULT] = "bvult", [PS_BVULE] = "bvule",
    [PS_BVSUB] = "bvsub", [PS_BVSLT] = "bvslt", [PS_BVSLE] = "bvsle",
    [PS_BVUDIV] = "bvudiv", [PS_BVSDIV] = "bvsdiv", [PS_BVUREM] = "bvurem", [PS_BVSREM] = "bvsrem",
    [PS_IADD] = "+", [PS_IMUL] = "*", [PS_ISUB] = "-", [PS_ILT] = "<", [PS_ILE] = "<=",
    [PS_EQ] = "=", [PS_AND] = "and", [PS_OR] = "or", [PS_NOT] = "not", [PS_IMP] = "=>",
    [PS_SEL] = "select", [PS_STORE] = "store", [PS_ITE] = "ite"
};

static void put_sort(StrBuf *sb, int sort, unsigned w)
{
    switch (sort) {
    case PS_BOOL: sb_puts(sb, "Bool"); break;
    case PS_INT: sb_puts(sb, "Int"); break;
    case PS_BV: sb_printf(sb, "(_ BitVec %u)", w); break;
    default: sb_printf(sb, "(Array (_ BitVec 64) (_ BitVec %u))", w); break;
    }
}

void ps_print(const Ps *ps, PsT t, StrBuf *sb)
{
    const PsNode *n = ps_at(ps, t);
    char fb[24];
    switch (n->op) {
    case PS_TRUE: sb_puts(sb, "true"); return;
    case PS_FALSE: sb_puts(sb, "false"); return;
    case PS_BVC: sb_printf(sb, "(_ bv%llu %u)", (unsigned long long)n->k, (unsigned)n->w); return;
    case PS_INTC: sb_printf(sb, "%llu", (unsigned long long)n->k); return;
    case PS_P64: sb_puts(sb, "18446744073709551616"); return;
    case PS_VAR: sb_puts(sb, ps_name(ps, n->k, fb)); return;
    case PS_FORALL:
        sb_puts(sb, "(forall ((");
        sb_puts(sb, ps_name(ps, ps_at(ps, n->a)->k, fb));
        sb_putc(sb, ' ');
        put_sort(sb, ps_at(ps, n->a)->sort, ps_at(ps, n->a)->w);
        sb_puts(sb, ")) ");
        ps_print(ps, n->b, sb);
        sb_putc(sb, ')');
        return;
    case PS_B2I:                    /* not SMT-LIB: only the Int tier reads it (ps_valid answers `unknown`) */
        sb_puts(sb, n->k & PS_SIGNED ? "(b2i_s " : "(b2i_u ");
        ps_print(ps, n->a, sb);
        sb_putc(sb, ')');
        return;
    case PS_RESIZE: {
        unsigned from = ps_at(ps, n->a)->w, to = (unsigned)(n->k & 0xff);
        if (to == from) { ps_print(ps, n->a, sb); return; }
        if (to < from) sb_printf(sb, "((_ extract %u 0) ", to - 1);
        else sb_printf(sb, "((_ %s %u) ", n->k & PS_SIGNED ? "sign_extend" : "zero_extend", to - from);
        ps_print(ps, n->a, sb);
        sb_putc(sb, ')');
        return;
    }
    default: break;
    }
    sb_putc(sb, '(');
    sb_puts(sb, op_name[n->op]);
    sb_putc(sb, ' ');
    ps_print(ps, n->a, sb);
    if (n->b) { sb_putc(sb, ' '); ps_print(ps, n->b, sb); }
    if (n->c) { sb_putc(sb, ' '); ps_print(ps, n->c, sb); }
    sb_putc(sb, ')');
}

/* ---- the solver ---- */

struct PsSolver {
    SxSolver *sx;
    bool hung;                  /* a query of the current call (ps_valid, ps_valid_int, ps_prove) timed out: the rest answer PS_TIMEOUT */
    const Ps *ps;               /* the DAG whose variables are declared on the pipe */
    VEC(uint8_t) declared;      /* per variable of ps */
    char *model;                /* z3's reply to get-value for the last query's bit-vector variables when it was `sat`, else NULL */
    char *memo_dir, *memo_id;   /* the memo (prove_memo.h), both NULL when off */
};

PsSolver *ps_open(const char *cmd, char *err, size_t errn)
{
    PsSolver *s;
    SxSolver *x = sx_open(cmd, err, errn);
    if (!x) return NULL;
    s = xcalloc(1, sizeof *s);
    s->sx = x;
    return s;
}

void ps_close(PsSolver *s)
{
    if (!s) return;
    sx_close(s->sx);
    vec_free(&s->declared);
    free(s->model);
    ps_memo(s, NULL);
    free(s);
}

void ps_wait(PsSolver *s, int ms) { sx_wait(s->sx, ms); }

void ps_memo(PsSolver *s, const char *dir)
{
    free(s->memo_dir); free(s->memo_id);
    s->memo_dir = s->memo_id = NULL;
    if (dir && (s->memo_id = pm_solver_id(sx_cmd(s->sx))) != NULL) s->memo_dir = xstrdup(dir);
}

/* A working pipe for the next query: one that broke or hung (its solver killed) is restarted.  A hang would otherwise make
 * every later goal of the function a solver error. */
static bool live(PsSolver *s)
{
    char err[200];
    return !sx_broken(s->sx) || sx_restart(s->sx, err, sizeof err);
}

/* The verdict when a round trip returned nothing; a timeout ends the current call's other queries (one wait per goal). */
static int lost(PsSolver *s)
{
    if (sx_broken(s->sx) != SX_HUNG) return PS_ERROR;
    s->hung = true;
    return PS_TIMEOUT;
}

const char *ps_model(const PsSolver *s) { return s->model; }

/* After a `sat` answer: the values of the query's bit-vector variables (arrays and Ints are left out), kept for ps_model.
 * False when there were some and the solver did not give them. */
static bool fetch_model(PsSolver *s, const Ps *ps)
{
    StrBuf q = {0};
    const char *a;
    char fb[24];
    size_t i;
    bool ok = true;
    for (i = 0; i < s->declared.len && i < ps->v.len; i++)
        if (s->declared.data[i] && ps->v.data[i].sort == PS_BV)
            sb_printf(&q, "%s%s", q.len ? " " : "(get-value (", ps_name(ps, i, fb));
    if (q.len) {
        sb_puts(&q, "))\n");
        a = sx_raw(s->sx, sb_cstr(&q));
        ok = a && !strstr(a, "(error");
        if (ok) s->model = xstrdup(a);
    }
    sb_free(&q);
    return ok;
}

/* Declares, in text, the free variables of t that the pipe has not seen.  A variable a quantifier binds is not free. */
static void declare(PsSolver *s, const Ps *ps, PsT t, StrBuf *sb)
{
    const PsNode *n = ps_at(ps, t);
    if (n->op == PS_VAR) {
        while (s->declared.len < ps->v.len) vec_push(&s->declared, 0);
        if (!s->declared.data[n->k]) {
            s->declared.data[n->k] = 1;
            char fb[24];
            sb_printf(sb, "(declare-const %s ", ps_name(ps, n->k, fb));
            put_sort(sb, n->sort, n->w);
            sb_puts(sb, ")\n");
        }
        return;
    }
    if (n->op == PS_FORALL) { declare(s, ps, n->b, sb); return; }
    if (n->a) declare(s, ps, n->a, sb);
    if (n->b) declare(s, ps, n->b, sb);
    if (n->c) declare(s, ps, n->c, sb);
}

/* A bound variable is declared by the pass above too (it is a PS_VAR in the body); undeclare it by never emitting a
 * declaration that a quantifier shadows: the declaration is harmless, so the caller marks quantified names up front. */
static void mark_bound(PsSolver *s, const Ps *ps, PsT t)
{
    const PsNode *n = ps_at(ps, t);
    if (n->op == PS_FORALL) {
        while (s->declared.len < ps->v.len) vec_push(&s->declared, 0);
        s->declared.data[ps_at(ps, n->a)->k] = 1;       /* never declared as a constant */
        mark_bound(s, ps, n->b);
        return;
    }
    if (n->a) mark_bound(s, ps, n->a);
    if (n->b) mark_bound(s, ps, n->b);
    if (n->c) mark_bound(s, ps, n->c);
}

/* ---- the instantiation tier ----
 * A quantifier the goal proves is replaced by its body at a fresh constant (valid iff the body is, for any value);
 * a quantifier assumed is replaced by its body at each of those constants (a consequence, so a weaker hypothesis).
 * What the result proves, the original proves; the solver then needs no quantifier instantiation of its own, which
 * it does slowly over wide array elements (the int copy loop's "preserved" goal: 5.5 s against 0.1 s). */
typedef struct PsSk { VEC(PsT) v; unsigned next; bool bad; } PsSk;

static bool ps_conn(int op) { return op == PS_AND || op == PS_OR || op == PS_NOT || op == PS_IMP; }

/* pass 1: positive quantifiers become fresh constants (collected in sk) */
static PsT skolem(Ps *ps, PsSk *sk, PsT t, bool pos)
{
    PsNode n = *ps_at(ps, t);
    PsT a, b;
    if (n.op == PS_FORALL) {
        const PsVar *bv = &ps->v.data[ps_at(ps, n.a)->k];
        char nm[48];
        PsT c;
        if (!pos) return t;
        snprintf(nm, sizeof nm, "sk%u_%u_%u", sk->next++, (unsigned)bv->sort, (unsigned)bv->w);
        c = ps_var(ps, nm, bv->sort, bv->w);
        vec_push(&sk->v, c);
        return skolem(ps, sk, ps_subst(ps, n.b, n.a, c), pos);
    }
    if (!ps_conn(n.op)) return t;
    a = skolem(ps, sk, n.a, n.op == PS_NOT || n.op == PS_IMP ? !pos : pos);
    b = n.b ? skolem(ps, sk, n.b, pos) : 0;
    return a == n.a && b == n.b ? t : mk(ps, n.op, n.sort, n.w, a, b, 0, 0);
}

/* pass 2: the quantifiers that remain are assumed, whatever their place */
static PsT weaken(Ps *ps, PsSk *sk, PsT t, bool pos)
{
    PsNode n = *ps_at(ps, t);
    PsT a, b, r = 0;
    size_t i;
    if (n.op == PS_FORALL) {
        if (pos) { sk->bad = true; return t; }     /* a quantifier to prove inside an assumed one: no tier */
        for (i = 0; i < sk->v.len; i++) {
            PsT inst = weaken(ps, sk, ps_subst(ps, n.b, n.a, sk->v.data[i]), pos);
            r = r ? ps_op(ps, PS_AND, r, inst) : inst;
        }
        return r ? r : ps_true(ps);
    }
    if (!ps_conn(n.op)) return t;
    a = weaken(ps, sk, n.a, n.op == PS_NOT || n.op == PS_IMP ? !pos : pos);
    b = n.b ? weaken(ps, sk, n.b, pos) : 0;
    return a == n.a && b == n.b ? t : mk(ps, n.op, n.sort, n.w, a, b, 0, 0);
}

static int valid_q(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit);

static int valid_inst(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit)
{
    PsSk sk = {{0}, 0, false};
    PsVec h = {0};
    size_t i;
    int r;
    goal = weaken(ps, &sk, skolem(ps, &sk, goal, true), true);
    for (i = 0; i < n; i++) vec_push(&h, weaken(ps, &sk, hyps[i], false));
    r = sk.bad ? PS_UNKNOWN : valid_q(s, ps, h.data, h.len, goal, rlimit);
    vec_free(&h); vec_free(&sk.v);
    return r;
}

/* Does t need more than quantifier-free arrays of bit-vectors: a quantifier, or an Int term? */
static bool beyond_abv(const Ps *ps, PsT t)
{
    const PsNode *n = ps_at(ps, t);
    if (n->op == PS_FORALL || n->sort == PS_INT) return true;
    return (n->a && beyond_abv(ps, n->a)) || (n->b && beyond_abv(ps, n->b)) || (n->c && beyond_abv(ps, n->c));
}

static int valid_q(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit)
{
    StrBuf q = {0}, key = {0};
    bool full, pure_int;
    const char *a;
    size_t i;
    int r;
    /* Every query starts from a reset: z3's incremental mode (after a push) answers `unknown` on quantified array
     * queries that a fresh state proves (checked on the int copy loop's "preserved" goal), and the variable numbers
     * of another DAG mean other things. */
    /* The logic picks z3's solver: QF_ABV answered the instantiated copy-loop goal in 0.09 s where ALL took 16 s. */
    free(s->model);
    s->model = NULL;
    if (s->hung) return PS_TIMEOUT;
    full = beyond_abv(ps, goal);
    for (i = 0; i < n && !full; i++) full = beyond_abv(ps, hyps[i]);
    sb_puts(&q, full ? "(reset)\n(set-option :produce-models true)\n(set-logic ALL)\n"
                     : "(reset)\n(set-option :produce-models true)\n(set-logic QF_ABV)\n");
    s->ps = ps;
    s->declared.len = 0;
    for (i = 0; i < n; i++) mark_bound(s, ps, hyps[i]);
    mark_bound(s, ps, goal);
    for (i = 0; i < n; i++) declare(s, ps, hyps[i], &q);
    declare(s, ps, goal, &q);
    sb_printf(&q, "(set-option :rlimit %lu)\n", rlimit);
    for (i = 0; i < n; i++) {
        sb_puts(&q, "(assert ");
        ps_print(ps, hyps[i], &q);
        sb_puts(&q, ")\n");
    }
    sb_puts(&q, "(assert (not ");
    ps_print(ps, goal, &q);
    /* Over Int alone (the Int tier's queries) z3's default tactic for ALL spends ~1.5 s on a nonlinear goal that its plain
     * smt core answers in 0.05 s (r*c <= len, i < r, j < c |- i*c + j < len; z3 4.13); arrays and quantifiers keep the default. */
    pure_int = full;
    for (i = 0; i < n && pure_int; i++) pure_int = !ps_has(ps, hyps[i], PS_FORALL) && !ps_has(ps, hyps[i], PS_SEL) && !ps_has(ps, hyps[i], PS_STORE);
    pure_int = pure_int && !ps_has(ps, goal, PS_FORALL) && !ps_has(ps, goal, PS_SEL) && !ps_has(ps, goal, PS_STORE);
    sb_puts(&q, pure_int ? "))\n(check-sat-using smt)\n" : "))\n(check-sat)\n");
    if (s->memo_id) {
        char *v;
        sb_printf(&key, "%s\n%s", s->memo_id, sb_cstr(&q));
        if ((v = pm_get(s->memo_dir, sb_cstr(&key))) != NULL) {   /* `unknown`, `sat` then the model, or (this run's) `unsat` */
            r = !strcmp(v, "unknown") ? PS_UNKNOWN : !strncmp(v, "sat\n", 4) ? PS_INVALID : !strcmp(v, "unsat") ? PS_VALID : PS_ERROR;
            if (r == PS_INVALID && v[4]) s->model = xstrdup(v + 4);
            free(v);
            if (r != PS_ERROR) { sb_free(&q); sb_free(&key); return r; }
        }
    }
    a = live(s) ? sx_raw(s->sx, sb_cstr(&q)) : NULL;
    sb_free(&q);
    if (!a) r = lost(s);
    else if (strstr(a, "(error")) r = PS_ERROR;
    else {
        while (*a == ' ' || *a == '\n' || *a == '\r') a++;
        r = !strncmp(a, "unsat", 5) ? PS_VALID : !strncmp(a, "sat", 3) ? PS_INVALID : !strncmp(a, "unknown", 7) ? PS_UNKNOWN : PS_ERROR;
    }
    if (r == PS_VALID && s->memo_id) pm_put(s->memo_dir, sb_cstr(&key), "unsat");     /* kept in memory only */
    if (r == PS_UNKNOWN && s->memo_id) pm_put(s->memo_dir, sb_cstr(&key), "unknown");
    if (r == PS_INVALID && fetch_model(s, ps) && s->memo_id) {
        StrBuf v = {0};
        sb_printf(&v, "sat\n%s", s->model ? s->model : "");
        pm_put(s->memo_dir, sb_cstr(&key), sb_cstr(&v));
        sb_free(&v);
    }
    sb_free(&key);
    return r;
}

static int valid(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit)
{
    bool q =ps_has(ps, goal, PS_FORALL), b2i = ps_has(ps, goal, PS_B2I);
    size_t i;
    for (i = 0; i < n && !q; i++) q = ps_has(ps, hyps[i], PS_FORALL);
    for (i = 0; i < n && !b2i; i++) b2i = ps_has(ps, hyps[i], PS_B2I);
    /* A spec's exact arithmetic (PS_B2I) is for the Int tier: z3's bv2nat has no sound, stable spelling here (an equality of two
     * bv2nat terms of different widths is rejected at parse time, z3 4.13). */
    if (b2i) return PS_UNKNOWN;
    /* The instantiation tier proves or says nothing, and gets a tenth of the budget: its proved goals peak at 1.57 M (run
     * 2026-12-06-r2-rlimit2, under a 10 M tier; 2 M since t3 cut RLIMIT to 20 M, goldens unchanged), while the nodstlen
     * golden's "preserved" goal ran 25 s to `unknown` at a 100 M budget and the full query proved it in 0.7 s. */
    if (q && valid_inst(s, ps, hyps, n, goal, rlimit / 10) == PS_VALID) return PS_VALID;
    return valid_q(s, ps, hyps, n, goal, rlimit);
}

int ps_valid(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit)
{
    s->hung = false;
    return valid(s, ps, hyps, n, goal, rlimit);
}

/* One goal over some hypotheses.  A hypothesis's image is faithful only when its own obligations hold, and proving them
 * from an unfaithful image is circular (x + y <= z with x = y = INT_MAX, z = 0 holds in bit-vectors and is false over
 * Int), so the images join a set S one at a time, each once its obligations follow from the facts and the set so far
 * (a least fixpoint).  A hypothesis that never joins, or cannot be translated, is left out: a weaker assumption, still
 * sound, though an `invalid` then means only "not from S".
 *
 * One PsQ serves a whole goal.  Its hypotheses are a stack (the base ones, then an implication's antecedent while its
 * consequent is proved); the facts, leaf views and obligations only grow, and an obligation proved from a set prefix
 * stays proved while that prefix does, so the base hypotheses' obligations are proved once, not once per conjunct. */
typedef struct PsQ {
    PsSolver *s;
    PsImg c;
    VEC(PsT) set, args;                 /* the joined images; facts + set, as one query's hypotheses */
    VEC(size_t) setk;                   /* per joined image: its hypothesis */
    VEC(PsT) himg;                      /* per hypothesis: its image (0: not translatable) */
    VEC(size_t) o0, o1;                 /* per hypothesis: its obligations are c.obl[o0, o1) */
    VEC(uint8_t) in;                    /* per hypothesis: joined */
    VEC(size_t) proved;                 /* per obligation: 1 + the set size it was proved from (0: not proved) */
    VEC(size_t) failed;                 /* per obligation: 1 + the set size at its last failed attempt (0: none) */
    unsigned long rlimit;
} PsQ;

static void pq_sync(PsQ *q)            /* proved and failed track the obligations, new ones empty */
{
    while (q->proved.len < q->c.obl.len) { vec_push(&q->proved, 0); vec_push(&q->failed, 0); }
}

static void pq_args(PsQ *q)            /* the facts and the joined set, as a query's hypotheses */
{
    size_t i;
    q->args.len = 0;
    for (i = 0; i < q->c.facts.len; i++) vec_push(&q->args, q->c.facts.data[i]);
    for (i = 0; i < q->set.len; i++) vec_push(&q->args, q->set.data[i]);
}

static bool pq_hold(PsQ *q, size_t k)
{
    if (q->proved.data[k]) return true;
    if (q->failed.data[k] == q->set.len + 1) return false;
    pq_args(q);
    if (valid(q->s, q->c.ps, q->args.data, q->args.len, q->c.obl.data[k], q->rlimit) == PS_VALID) q->proved.data[k] = q->set.len + 1;
    else q->failed.data[k] = q->set.len + 1;
    return q->proved.data[k] != 0;
}

static void pq_push(PsQ *q, PsT hyp)
{
    size_t m = q->c.obl.len;
    PsT h = img_fm(&q->c, hyp);         /* a hypothesis that fails to translate leaves orphan obligations; it never joins */
    pq_sync(q);
    vec_push(&q->himg, h); vec_push(&q->o0, m); vec_push(&q->o1, q->c.obl.len); vec_push(&q->in, 0);
}

static void pq_close(PsQ *q)           /* the least fixpoint over the current hypotheses */
{
    bool changed, ok;
    size_t i, k;
    do {
        changed = false;
        for (i = 0; i < q->himg.len; i++) {
            if (!q->himg.data[i] || q->in.data[i]) continue;
            for (ok = true, k = q->o0.data[i]; k < q->o1.data[i] && ok; k++) ok = pq_hold(q, k);
            if (ok) { q->in.data[i] = 1; vec_push(&q->set, q->himg.data[i]); vec_push(&q->setk, i); changed = true; }
        }
    } while (changed);
}

/* back to nh hypotheses and a set of ns: what joined because of the removed ones leaves, and so do the proofs from it */
static void pq_pop(PsQ *q, size_t nh, size_t ns)
{
    size_t k;
    for (k = ns; k < q->set.len; k++) if (q->setk.data[k] < nh) q->in.data[q->setk.data[k]] = 0;
    q->himg.len = q->o0.len = q->o1.len = q->in.len = nh;
    q->set.len = q->setk.len = ns;
    for (k = 0; k < q->proved.len; k++) {
        if (q->proved.data[k] > ns + 1) q->proved.data[k] = 0;
        if (q->failed.data[k] > ns + 1) q->failed.data[k] = 0;
    }
}

static void flatten_and(const Ps *ps, PsT t, PsVec *out)
{
    const PsNode *n = ps_at(ps, t);
    if (n->op == PS_AND) { PsT a = n->a, b = n->b; flatten_and(ps, a, out); flatten_and(ps, b, out); }
    else vec_push(out, t);
}

/* the goal's conjuncts one by one; the antecedent of an implication (the path condition) is more hypotheses */
static int valid_int_goal(PsQ *q, PsT goal)
{
    PsNode n = *ps_at(q->c.ps, goal);
    size_t i, m;
    int r;
    PsT g;
    if (n.op == PS_AND) {
        r = valid_int_goal(q, n.a);
        return r != PS_VALID ? r : valid_int_goal(q, n.b);
    }
    if (n.op == PS_IMP) {
        PsVec ante = {0};
        size_t nh = q->himg.len, ns = q->set.len;
        flatten_and(q->c.ps, n.a, &ante);
        for (i = 0; i < ante.len; i++) pq_push(q, ante.data[i]);
        vec_free(&ante);
        pq_close(q);
        r = valid_int_goal(q, n.b);
        pq_pop(q, nh, ns);
        return r;
    }
    m = q->c.obl.len;
    g = img_fm(&q->c, goal);
    pq_sync(q);
    if (!g) return PS_UNKNOWN;
    for (i = m; i < q->c.obl.len; i++)
        if (!pq_hold(q, i)) return PS_UNKNOWN;
    pq_args(q);
    return valid(q->s, q->c.ps, q->args.data, q->args.len, g, q->rlimit);
}

static int valid_int(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit)
{
    PsQ q = {0};
    PsVec h = {0};
    size_t i;
    int r;
    q.s = s; q.c.ps = ps; q.rlimit = rlimit;
    for (i = 0; i < n; i++) flatten_and(ps, hyps[i], &h);
    for (i = 0; i < h.len; i++) pq_push(&q, h.data[i]);
    pq_close(&q);
    r = valid_int_goal(&q, goal);
    vec_free(&h);
    vec_free(&q.c.facts); vec_free(&q.c.obl); vec_free(&q.c.lv); vec_free(&q.set); vec_free(&q.args); vec_free(&q.setk);
    vec_free(&q.himg); vec_free(&q.o0); vec_free(&q.o1); vec_free(&q.in); vec_free(&q.proved); vec_free(&q.failed);
    return r;
}

int ps_valid_int(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit)
{
    s->hung = false;
    return valid_int(s, ps, hyps, n, goal, rlimit);
}

/* Does t multiply two things neither of which is a constant?  Those are the goals bit-vectors cannot answer (S8). */
static bool var_mul(const Ps *ps, PsT t)
{
    const PsNode *n = ps_at(ps, t);
    if ((n->op == PS_BVMUL && ps_at(ps, n->a)->op != PS_BVC && ps_at(ps, n->b)->op != PS_BVC) ||
        (n->op == PS_IMUL && ps_at(ps, n->a)->op != PS_INTC && ps_at(ps, n->b)->op != PS_INTC)) return true;
    return (n->a && var_mul(ps, n->a)) || (n->b && var_mul(ps, n->b)) || (n->c && var_mul(ps, n->c));
}

int ps_prove(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit)
{
    bool mul = var_mul(ps, goal);
    size_t i;
    int r;
    for (i = 0; i < n && !mul; i++) mul = var_mul(ps, hyps[i]);
    s->hung = false;
    /* Over a multiply the bit-vector query spends its whole budget to no answer, so the Int tier goes first. */
    if (mul && valid_int(s, ps, hyps, n, goal, rlimit) == PS_VALID) return PS_VALID;
    r = valid(s, ps, hyps, n, goal, rlimit);
    /* Only a proof is taken from the Int tier: with a hypothesis left out, its `sat` proves nothing. */
    if (!mul && r == PS_UNKNOWN && valid_int(s, ps, hyps, n, goal, rlimit) == PS_VALID) return PS_VALID;
    return r;
}
