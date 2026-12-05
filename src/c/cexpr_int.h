/* cexpr_int.h - helpers shared by the expression checker's translation
 * units (cexpr.c, cwarn_expr.c, cprint.c, cseqpt.c, casm.c, cformat.c, ...):
 * node and type accessors, small enough to
 * inline. */
#ifndef CEREAL_C_CEXPR_INT_H
#define CEREAL_C_CEXPR_INT_H

#include "c/check_int.h"
#include "c/fuzzy.h"
#include "fparith.h"
#include "intarith.h"

#define TT (&c->tt)
#define ERRT TYPE_B(ERROR)

/* A built-in function (c/builtin_tab.c): header, signature, gnu-ness. */
typedef struct BTab {
    const char *name, *hdr;
    unsigned char mismatch;
    const char *sig;
    unsigned char gnu;       /* 1: a built-in only outside -std=c99; 2, 3: only as __builtin_NAME (3: typed) */
    unsigned char pure;      /* a call has no side effects (const or pure) */
    unsigned char nonnull;   /* bit mask of 1-based nonnull argument positions */
    unsigned char fmt;       /* format argument position (bits 0-3), kind (bits 4-5: BTF_*); 0: none */
} BTab;
enum { BTF_PRINTF, BTF_SCANF, BTF_STRFMON, BTF_STRFTIME };
static inline unsigned bt_fmt_pos(const BTab *b) { return b->fmt & 15; }
static inline unsigned bt_fmt_kind(const BTab *b) { return b->fmt >> 4; }

/* An x86 target built-in (cbuiltin_x86.h): tast.c lowers a call to operations on the lanes of its
 * vector arguments.  kind says how, lane how the lanes of the operands are read (the signature's
 * element types only describe the C types), arg is the kind's parameter. */
enum { IAL_S8, IAL_U8, IAL_S16, IAL_U16, IAL_S32, IAL_U32, IAL_S64, IAL_U64, IAL_F32, IAL_F64 };
enum { IAK_LOAD, IAK_STORE, IAK_MOVMSK, IAK_ANDN, IAK_MINMAX, IAK_SHIFT, IAK_SHUF, IAK_BSHIFT,
       IAK_EXT, IAK_SET, IAK_MULW, IAK_MADD, IAK_MULH, IAK_AVG, IAK_SAT, IAK_PACK, IAK_SAD,
       IAK_UNPACK, IAK_MOVQ, IAK_BITOP, IAK_FSOP, IAK_FPMM, IAK_FCMP, IAK_SHUFP, IAK_MOVLOW, IAK_MOVHL,
       IAK_CVT, IAK_CVTS, IAK_FCOMI, IAK_SQRT, IAK_NODE, IAK_LOADHL, IAK_STOREHL, IAK_CVTPI, IAK_PCMPGT, IAK_MASKMOV, IAK_VINIT };
enum { IAF_VEC = 1,       /* SHIFT: the count is a vector (its low 64 bits), not a scalar */
       IAF_SCALAR = 2,    /* FCMP, SQRT: lane 0 only, the rest of the first argument stays */
       IAF_ROUND = 4 };   /* CVT, EXT: rounded as MXCSR says, not truncated */
typedef struct IaBt {
    BTab bt;
    unsigned char kind, lane, flags;
    short arg;              /* the kind's parameter: which operation, how many lanes, ... */
} IaBt;
const IaBt *ia32_find(const char *name);   /* name without "__builtin_" */

/* convert_for_assignment's working state (cexpr.c, cconv.c). */
typedef struct Conv {
    Checker *c;
    const ConvInfo *ci;
    uint32_t expr;
    SrcLoc loc;          /* gcc's `location` */
    SrcLoc eloc;         /* gcc's `expr_loc` */
    TypeId type;         /* the target type (top-level qualifiers dropped) */
    TypeId rhstype;      /* the value's type after lvalue conversion */
    bool npc;            /* the value is a null pointer constant */
} Conv;

/* ---- node accessors ------------------------------------------------------ */

static inline unsigned ntag(const Checker *c, uint32_t i)
{
    return c->nodes[i].tag;
}

static inline int npunct(const Checker *c, uint32_t i)
{
    return tpunct(c, c->nodes[i].tok);
}

/* The C keyword token tok spells (CK_NONE if none). */
static inline int tckw(const Checker *c, uint32_t tok)
{
    const Tok *t;
    if (tok >= c->u->ntoks)
        return CK_NONE;
    t = &c->u->toks[tok].t;
    if (t->kind != TK_IDENT)
        return CK_NONE;
    return ident_by_id(c->in, t->aux)->ckw & 0xFF;
}

static inline const char *ttext(const Checker *c, uint32_t tok, size_t *len)
{
    const Tok *t = &c->u->toks[tok].t;
    *len = t->kind == TK_IDENT ? ident_by_id(c->in, t->aux)->len : t->len;
    return tok_text_raw(c->sm, c->in, t);
}

/* Children of i: the first and the last. */
static inline uint32_t first_child(const Checker *c, uint32_t i)
{
    uint32_t k, f = cfirst(c, i);
    if (c->nodes[i].size <= 1)
        return NO_NODE;
    k = i - 1;
    while (cfirst(c, k) > f)
        k = cfirst(c, k) - 1;
    return k;
}

/* Is node i (an identifier or member access) the callee of a call,
 * parentheses aside?  The symbol index flags its event CIX_CALL. */
static inline bool call_callee(const Checker *c, uint32_t i)
{
    uint32_t p = c->par[i];
    while (p != NO_NODE && ntag(c, p) == N_PAREN)
        p = c->par[p];
    return p != NO_NODE && ntag(c, p) == N_CALL &&
           strip_paren(c, first_child(c, p)) == i;
}

static inline uint32_t nkids(const Checker *c, uint32_t i, uint32_t *out,
                      uint32_t max)
{
    return node_children(c->nodes, i, out, max);
}

/* gcc's input_location once the parser is past expression i. */
static inline SrcLoc after_loc(Checker *c, uint32_t i)
{
    return cinput_loc(c, last_tok(c, i) + 1);
}

static inline bool in_function(const Checker *c)
{
    return c->func_sym != SYM_NONE;
}

static inline void set_err(Checker *c, uint32_t i)
{
    c->ty[i] = ERRT;
    c->ck[i] = K_ERR;
}

static inline bool node_err(Checker *c, uint32_t i)
{
    return i == NO_NODE || is_err(c, c->ty[i]) || c->ck[i] == K_ERR;
}

static inline void copy_node(Checker *c, uint32_t to, uint32_t from)
{
    c->ty[to] = c->ty[from];
    c->ck[to] = c->ck[from];
    c->cv[to] = c->cv[from];
    c->cb[to] = c->cb[from];
    c->ef[to] = c->ef[from];
}

/* The operand of cast e (parentheses skipped), NO_NODE if e is not a cast
 * with one. */
static inline uint32_t cast_operand(const Checker *c, uint32_t e)
{
    uint32_t k[3], n;
    if (ntag(c, e) != N_CAST || (n = nkids(c, e, k, 3)) < 1)
        return NO_NODE;
    return strip_paren(c, k[n - 1]);
}

static inline uint32_t fpush(Checker *c, long double v)
{
    vec_push(&c->fv, v);
    return (uint32_t)c->fv.len - 1;
}

/* ---- types --------------------------------------------------------------- */

static inline bool is_int(Checker *c, TypeId t) { return type_is_integer(TT, t); }

static inline bool is_flt(Checker *c, TypeId t) { return type_is_float(TT, t); }

static inline bool is_arith(Checker *c, TypeId t) { return type_is_arith(TT, t); }

static inline bool is_ptr(Checker *c, TypeId t) { return tkind(c, t) == TY_PTR; }

static inline bool is_scalar(Checker *c, TypeId t) { return type_is_scalar(TT, t); }

static inline bool is_record(Checker *c, TypeId t) { return type_is_record(TT, t); }

static inline bool is_array(Checker *c, TypeId t)
{
    TypeKind k = tkind(c, t);
    return k == TY_ARRAY || k == TY_VLA;
}

static inline bool is_complex(Checker *c, TypeId t)
{
    return tkind(c, t) == TY_COMPLEX;
}

static inline bool is_signed(Checker *c, TypeId t)
{
    return type_is_signed(TT, t);
}

/* The qualifiers t has, typedefs looked through. */
static inline unsigned tquals(Checker *c, TypeId t)
{
    return TYPE_QUALS(type_canon(TT, t));
}

/* The pointed-to type of a pointer (qualified). */
static inline TypeId pointee(Checker *c, TypeId t)
{
    return type_base(TT, t);
}

/* t without its top-level qualifiers, the typedef spelling kept when the
 * typedef does not itself add qualifiers. */
static inline TypeId unqual(Checker *c, TypeId t)
{
    t = TYPE_UNQUAL(t);
    if (type_ent(TT, t)->kind == TY_TYPEDEF && TYPE_QUALS(type_canon(TT, t)))
        t = TYPE_UNQUAL(type_canon(TT, t));
    return t;
}

/* gcc's TYPE_MAIN_VARIANT: the canonical type without qualifiers. */
static inline TypeId mainv(Checker *c, TypeId t)
{
    return TYPE_UNQUAL(type_canon(TT, t));
}

static inline unsigned int_bits(Checker *c, TypeId t)
{
    if (is_ptr(c, t))
        return c->tgt->ptr_size * 8u;
    return type_int_bits(TT, t);
}

static inline TypeId size_type(Checker *c)
{
    return TYPE_MK(c->tgt->size_type, 0);
}

TypeId cexpr_rvalue_type(Checker *c, uint32_t i);

static inline TypeId rvt(Checker *c, uint32_t i)
{
    return cexpr_rvalue_type(c, i);
}

/* The type after the integer promotions (bit-fields included). */
static inline TypeId promoted(Checker *c, uint32_t i)
{
    TypeId t = rvt(c, i);
    if (!is_int(c, t))
        return t;
    if (c->ef[i] & EF_BFPROMOTE)
        return TYPE_B(INT);
    t = type_int_promote(TT, t);
    if (tkind(c, t) == TY_ENUM)
        t = TYPE_B(UINT);
    return TYPE_UNQUAL(type_canon(TT, t));
}

/* Floating types by precision (gcc's c_common_type). */
static inline int float_prec(Checker *c, TypeKind k)
{
    switch (k) {
    case TY_BF16: return 8;
    case TY_FLOAT16: return 11;
    case TY_FLOAT: case TY_FLOAT32: return 24;
    case TY_DOUBLE: case TY_FLOAT64: case TY_FLOAT32X: return 53;
    case TY_LDOUBLE:
        switch (c->tgt->long_double) {
        case LD_X87: return 64;
        case LD_IEEE64: return 53;
        case LD_IEEE128: return 113;
        default: return 106;
        }
    case TY_FLOAT64X: return 64;
    case TY_IBM128: return 106;
    case TY_FLOAT128: return 113;
    case TY_DEC32: return 7;
    case TY_DEC64: return 16;
    case TY_DEC128: return 34;
    default: return 0;
    }
}

void check_format_literal(Checker *c, const uint32_t *kv, uint32_t nk, const
                          CSym *sy, const char *name, SrcLoc loc);
void check_strlen(Checker *c, const uint32_t *kv, uint32_t nk);
bool const_strlen(Checker *c, uint32_t a, uint64_t *out);
void check_spn(Checker *c, const uint32_t *kv, uint32_t nk, const char *name,
               SrcLoc call);

void addr_rvalue(Checker *c, uint32_t i);
void alias_deref(Checker *c, uint32_t p, bool use_loc, SrcLoc loc);
size_t asm_string(Checker *c, uint32_t n, char *out, size_t cap);
const BTab *bt_find(Checker *c, const char *name, bool any);
/* The row whose attribute columns (pure, nonnull, fmt) apply to NAME, plain or __builtin_: the
 * mode does not hide a row, a declaration of the name carries the attributes anywhere. */
const BTab *bt_attr(const char *name);
TypeId bt_func_type(Checker *c, const BTab *b);
SrcLoc call_loc(Checker *c, uint32_t f);
SrcLoc callee_err_loc(Checker *c, uint32_t f);
void check_restrict(Checker *c, const uint32_t *kv, uint32_t nk, uint32_t
                    parms, uint32_t nparm, SrcLoc loc, bool builtin, bool is_bt);
bool complete(Checker *c, TypeId t);
void cplx_set(Checker *c, uint32_t i, long double re, long double im);
void double_promo(Checker *c, uint32_t at, SrcLoc loc, TypeId from, TypeId to,
                  const char *what);
TypeId elem_of(Checker *c, TypeId t);
uint64_t elem_size(Checker *c, TypeId pt);
const char *estr(Checker *c, uint32_t i);
bool extra_on(Checker *c);
const Field *find_field(Checker *c, TypeId rec, uint32_t name, uint64_t *off,
                        unsigned *quals);
void fuzzy_fields(Checker *c, Best *b, TypeId rec);
bool gcc_integer(Checker *c, TypeId t);
bool has_ival(Checker *c, uint32_t i);
void incomplete_error(Checker *c, SrcLoc loc, uint32_t value, TypeId t);
bool inhibited(Checker *c, uint32_t i, bool fold);
bool is_const(Checker *c, uint32_t i);
bool is_decimal_flt(Checker *c, TypeId t);
/* gcc: an INTEGER_CST once C_MAYBE_CONST_EXPRs are removed. */
static inline bool is_intcst(Checker *c, uint32_t i)
{
    return c->ck[i] == K_ICE || (c->ck[i] == K_FOLD && (c->ef[i] & EF_CST));
}
bool ival_neg(Checker *c, TypeId t, uint64_t v);
TypeId mvt(Checker *c, TypeId t);
SrcLoc param_loc(Checker *c, uint32_t ref, uint32_t idx, uint32_t at, SrcLoc
                 dflt);
Diagnostic *ped(Checker *c, uint32_t i, SrcLoc loc, const char *fmt, ...);
bool ptr_arith_ok(Checker *c, uint32_t i, SrcLoc loc, TypeId pt);
bool readonly_check(Checker *c, uint32_t a, SrcLoc loc, int use);
bool rvalue_ok(Checker *c, uint32_t i);
/* Whether node i varies at run time: not a constant (a complex constant keeps ck K_NONE), or one that keeps an operand
 * (EF_KEEP).  A fold that drops an operand for which this holds sets EF_KEEP. */
static inline bool varies(Checker *c, uint32_t i)
{
    return (c->ef[i] & EF_KEEP) || !(c->ck[i] == K_ICE || c->ck[i] == K_FOLD || c->ck[i] == K_FLOAT || c->ck[i] == K_ADDR ||
                                     (c->ef[i] & EF_CPLXCST));
}
bool rvalue_ok_at(Checker *c, uint32_t i, SrcLoc loc);
void memset_args(Checker *c, const uint32_t *kv, uint32_t nk, const char *name);
void sizeof_memaccess(Checker *c, const uint32_t *kv, uint32_t nk, const char
                      *name);
TypeId vec_elem(Checker *c, TypeId vt);
unsigned vec_esize(Checker *c, TypeId el);
bool zero_size_ok(const char *name);
void e_call(Checker *c, uint32_t i);
void e_index(Checker *c, uint32_t i);
void e_member(Checker *c, uint32_t i);
bool same_addr_const(Checker *c, uint32_t a, uint32_t b);

unsigned bf_width(Checker *c, uint32_t n);
TypeId cplx_comp(Checker *c, TypeId t);
bool cplx_get(Checker *c, uint32_t n, long double *re, long double *im, TypeId
              *ct);
uint64_t cplx_u(long double v);
bool float_to_int_bits(Checker *c, long double f, TypeId t, unsigned bits,
                       uint64_t *out);
bool opeq(Checker *c, uint32_t x, uint32_t y);
bool part_conv(Checker *c, TypeId from, TypeId to, long double v, long double
               *out);
void sign_map(Checker *c, TypeId t, TypeId *uns, TypeId *sgn);
const char *vstr(Checker *c, TypeId t, uint64_t v);
bool const_fits(Checker *c, uint32_t n, TypeId as, TypeId t);
void conv_arith(Conv *x);
void conv_operand(Checker *c, SrcLoc l, TypeId lt, uint32_t a, bool prom);
bool dec_mix(Checker *c, uint32_t i, TypeId ta, TypeId tb);
bool float_ovf(Checker *c, long double f, TypeId lt, uint64_t *r);
bool gcc_real(Checker *c, TypeId t);
TypeId orig_type(Checker *c, uint32_t e);
unsigned uc_prec(Checker *c, TypeId t);
bool vector_truth_node(Checker *c, uint32_t e);

void e_logical(Checker *c, uint32_t i, uint32_t a, uint32_t b, int op);

/* cspecform.c: the forms only a spec has */
void e_spec_result(Checker *c, uint32_t i);
void e_spec_len(Checker *c, uint32_t i);
void e_slice(Checker *c, uint32_t i);
bool is_npc(Checker *c, uint32_t n);
bool is_boolish(Checker *c, uint32_t n);
bool nonneg(Checker *c, uint32_t n);
const char *bf_tstr(Checker *c, TypeId t, unsigned w);
const char *cmp_tstr(Checker *c, uint32_t n);
void tauto_warn(Checker *c, uint32_t i, uint32_t a, uint32_t b, int op);
void parens_warn(Checker *c, uint32_t i, uint32_t a, uint32_t b, int op);
void lognot_warn(Checker *c, uint32_t i, uint32_t a, uint32_t b, int op);
void array_compare(Checker *c, uint32_t i, uint32_t a, uint32_t b, int op);
void sizeof_div(Checker *c, uint32_t i, uint32_t a, uint32_t b);
void e_compare(Checker *c, uint32_t i, uint32_t a, uint32_t b, int op);
unsigned min_prec_signed(uint64_t v);
TypeId common_type(Checker *c, TypeId a, TypeId b);
bool fval(Checker *c, uint32_t i, long double *out);
bool intops(Checker *c, uint32_t i);
int truth(Checker *c, uint32_t i, bool fold);
bool prints_value(Checker *c, uint32_t i);
void pexpr(Checker *c, StrBuf *sb, uint32_t i, int prec);
bool targets_compat(Checker *c, SrcLoc loc, TypeId pa, TypeId pb);
uint32_t stmt_expr_value(Checker *c, uint32_t i);
void bin_value(Checker *c, uint32_t i, uint32_t a, uint32_t b,
    uint64_t v, bool ovf, bool int_const, SrcLoc loc);
void invalid_operands(Checker *c, uint32_t i, uint32_t a, uint32_t b,
    int op);
bool truth_ok(Checker *c, uint32_t a);
int vec_scalar(Checker *c, uint32_t i, uint32_t sn, TypeId st, TypeId vt,
    bool strict_int);
void vec_invalid(Checker *c, uint32_t i, uint32_t a, uint32_t b, int op,
    TypeId la, TypeId lb);
SrcLoc colon_loc(Checker *c, uint32_t i, uint32_t mid, uint32_t els);

extern __thread bool no_int_bool;   /* set by the ?: check while its condition is checked */

/* -Wparentheses */
#define PW(l, ...) cwarn(c, (l), DW_PARENTHESES, __VA_ARGS__)



bool sq_for_cond(Checker *c, uint32_t p, uint32_t i);
void sq_check(Checker *c, uint32_t e, bool cond);



/* Shared by the cexpr*.c files (the split of the expression checker). */
enum { RK_PED, RK_WARN };
bool float_to_int(Checker *c, long double f, TypeId t, uint64_t *out);
const Field *member_field_of(Checker *c, uint32_t x, TypeId *recp);
const char *fqual_str(char *b, unsigned q);
const char *qual_str(char *b, unsigned q);
const char *fnref_builtin(Checker *c, uint32_t e, TypeId *pt, char *buf, size_t n);
void alias_cast(Checker *c, uint32_t a, TypeId pt);
void builtin_noproto_arg(Conv *x);
int comp_target(Conv *x, TypeId lt, TypeId rt);
void constexpr_read(Checker *c, uint32_t i, const CSym *s);
bool constvar_in(Checker *c, uint32_t i);
void conv_const(Checker *c, uint32_t i, uint32_t a, TypeId to);
void conv_diag(Conv *x, int rk, DiagOpt opt, char (*m)[640], bool near);
SrcLoc conv_note_loc(const Conv *x);
bool cplx_arith(Checker *c, int op, TypeId tc, long double ar, long double ai, long double br, long double bi, long double *rr, long double *ri);
bool cplx_conv(Checker *c, uint32_t a, TypeId to, long double *re, long double *im);
long double cplx_ld(Checker *c, TypeId t, uint64_t u);
void e_addr_label(Checker *c, uint32_t i);
void e_assign(Checker *c, uint32_t i);
void e_binary(Checker *c, uint32_t i);
void e_cast(Checker *c, uint32_t i);
void e_char(Checker *c, uint32_t i);
void e_complit(Checker *c, uint32_t i);
void e_cond(Checker *c, uint32_t i);
void e_convertvector(Checker *c, uint32_t i);
void e_generic(Checker *c, uint32_t i);
void e_generic_assoc(Checker *c, uint32_t i);
void e_has_attr(Checker *c, uint32_t i);
void e_ident(Checker *c, uint32_t i);
void e_number(Checker *c, uint32_t i);
void e_offsetof(Checker *c, uint32_t i);
void e_paren(Checker *c, uint32_t i);
void e_postfix(Checker *c, uint32_t i);
void e_sizeof(Checker *c, uint32_t i, bool align);
void e_stmt_expr(Checker *c, uint32_t i);
void e_string(Checker *c, uint32_t i);
void e_types_compat(Checker *c, uint32_t i);
void e_unary(Checker *c, uint32_t i);
void e_va_arg(Checker *c, uint32_t i);
FpTy fp_ty(Checker *c, TypeId t);
long double fround(Checker *c, TypeId t, long double v);
unsigned gq(Checker *c, TypeId t);
IaTy cx_ia_ty(Checker *c, TypeId t);
bool noop_ptr_cast(Checker *c, TypeId to, uint32_t operand);
void packed_ptr_check_x(Checker *c, TypeId to, uint32_t e, int mode, SrcLoc castloc, bool arg);
void ped_arith(Checker *c, uint32_t i, SrcLoc loc, const char *msg);
void set_ice(Checker *c, uint32_t i, TypeId t, uint64_t v);
uint32_t sizeof_outer(const Checker *c, uint32_t i);
void sp(char *b, const char *fmt, ...);
void sso_decay(Checker *c, uint32_t i);
TypeId strip_arr(Checker *c, TypeId t);
void undeclared(Checker *c, uint32_t i, uint32_t id);
bool value_use(Checker *c, uint32_t i);
bool var_size(Checker *c, TypeId t);

#endif
