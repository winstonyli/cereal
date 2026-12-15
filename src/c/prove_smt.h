/* prove_smt.h - the prover's term DAG and its solver pipe (docs/PROVER_DESIGN.md, stage 2).
 *
 * Terms have four sorts: Bool, bit-vectors of 8, 16, 32 or 64 bits, unbounded Int and the array
 * (64-bit index, an element of 8, 16, 32 or 64 bits: the sort's w) that a per-allocation memory is made of.  Variables are
 * named, or fresh (no name finds one; it prints by its index); a quantifier binds one.  The rewrites the engine's tiers need are functions over the DAG
 * (substitution, the bit-vector-to-Int rewrite with its no-wrap obligations); printing is SMT-LIB2.
 * symx.h's DAG stays the evaluator's; the two share only the solver pipe. */
#ifndef CEREAL_PROVE_SMT_H
#define CEREAL_PROVE_SMT_H

#include "common.h"

typedef uint32_t PsT;                   /* a term: an index + 1; 0 is "no term" */

enum { PS_BOOL, PS_BV, PS_INT, PS_ARR, PS_ARR2 };      /* PS_ARR2: an array of PS_ARR by a PS_SLOTW-bit slot: the arrays of one class (prove_state.c aaddr) */
#define PS_SLOTW 32

enum {
    PS_TRUE, PS_FALSE,
    PS_BVC,                             /* k: the value; w bits */
    PS_INTC,                            /* k: the value */
    PS_P64,                             /* the Int 2^64 */
    PS_VAR,                             /* k: index into the variable table */
    PS_BVADD, PS_BVMUL, PS_BVAND, PS_BVOR, PS_BVXOR, PS_BVULT, PS_BVULE,
    PS_BVSHL, PS_BVLSHR, PS_BVASHR,     /* a shifted by b, both w bits; a count of w or more gives 0 (the arithmetic one: the sign) */
    PS_BVSUB, PS_BVSLT, PS_BVSLE,
    PS_BVUDIV, PS_BVSDIV, PS_BVUREM, PS_BVSREM,     /* a / b and a % b, both w bits; C's truncating signed ones (a % b has a's sign); a zero b is the solver's (all ones; a), which the code owes against */
    PS_RESIZE,                         /* a: the operand; k: target width, | PS_SIGNED to sign-extend (truncates when narrower) */
    PS_IADD, PS_IMUL, PS_ISUB, PS_ILT, PS_ILE,
    PS_EQ, PS_AND, PS_OR, PS_NOT, PS_IMP,
    PS_SEL, PS_STORE,                   /* array a, index b [, element c] */
    PS_ITE,                             /* Bool condition a, bit-vector arms b and c (exact tier only: the Int tier has no image) */
    PS_FORALL,                          /* a: the bound variable, b: the body */
    PS_B2I                              /* the Int a bit-vector a means: k = PS_SIGNED for the signed reading, else unsigned */
};

#define PS_SIGNED 0x100                 /* in a PS_RESIZE's k */

typedef struct PsNode {
    uint8_t op, sort, w;
    PsT a, b, c;
    uint64_t k;
} PsNode;

typedef struct PsVar {
    uint32_t name;                      /* the name's offset in Ps.names; 0 for a fresh variable: it prints as f<index> (ps_name) */
    uint8_t sort, w;
} PsVar;

typedef struct Ps {
    VEC(PsNode) n;
    VEC(PsVar) v;
    StrBuf names;           /* the named variables' names, each NUL-terminated, after one NUL (offset 0 names no variable) */
    uint32_t *vh;           /* v by name: open addressing, a slot holds index + 1 (0: empty), at most half full */
    size_t vhcap;           /* a power of two, or 0 before the first variable */
} Ps;

void ps_free(Ps *ps);
static inline const PsNode *ps_at(const Ps *ps, PsT t) { return &ps->n.data[t - 1]; }

PsT ps_true(Ps *ps);
PsT ps_bvc(Ps *ps, unsigned w, uint64_t v);
PsT ps_intc(Ps *ps, uint64_t v);
PsT ps_var(Ps *ps, const char *name, int sort, unsigned w);   /* the same name, the same variable */
PsT ps_fresh(Ps *ps, int sort, unsigned w);                   /* a new variable no name finds; ps_var refuses a name of the form f<digits> */
const char *ps_name(const Ps *ps, size_t i, char buf[24]);    /* variable i's name: its own, or f<i> formatted into buf */
PsT ps_op(Ps *ps, int op, PsT a, PsT b);                      /* the binary and unary operations (b: 0 for PS_NOT) */
PsT ps_resize(Ps *ps, PsT a, unsigned w, bool sign);          /* a bit-vector as w bits: zero- or sign-extended, or truncated */
PsT ps_b2i(Ps *ps, PsT a, bool sign);                         /* the number a bit-vector's bits mean (exact arithmetic over it is Int) */
PsT ps_store(Ps *ps, PsT arr, PsT idx, PsT val);
PsT ps_ite(Ps *ps, PsT c, PsT a, PsT b);                      /* a if the Bool c holds, else b (bit-vectors of one width, or arrays of one element width) */
PsT ps_forall(Ps *ps, PsT var, PsT body);

PsT ps_subst(Ps *ps, PsT t, PsT var, PsT repl);               /* t with variable var replaced */
bool ps_has(const Ps *ps, PsT t, int op);                     /* some node of t is op */
/* The values the 64-bit bit-vector term t can take, read as signed Int: true with [*lo, *hi] when every one of them is exact
 * (no operation wraps, no unknown leaf), false otherwise.  Variables and 64-bit leaves have no such range; a narrow variable
 * (or resize of one) has its width's. */
bool ps_range(const Ps *ps, PsT t, int64_t *lo, int64_t *hi);

void ps_print(const Ps *ps, PsT t, StrBuf *sb);

/* ---- the solver ---- */

typedef struct PsSolver PsSolver;
enum { PS_VALID, PS_INVALID, PS_UNKNOWN, PS_ERROR, PS_TIMEOUT };   /* PS_TIMEOUT: no reply within the wait (sx_wait) */

PsSolver *ps_open(const char *cmd, char *err, size_t errn);   /* cmd as symx's sx_open takes it (`z3 -in -smt2`) */
void ps_close(PsSolver *s);
void ps_wait(PsSolver *s, int ms);                            /* the hang guard of every pipe s opens (sx_wait) */
void ps_memo(PsSolver *s, const char *dir);                   /* keep and reuse answers (prove_memo.h): `unknown` and `sat` in dir, proofs in memory for the run; NULL: off */
/* Is goal true whenever all n hyps are?  One pipe serves many queries; each starts from a (reset), so
 * variables are declared again, and a pipe that broke or hung is replaced before the next query.  rlimit is z3's deterministic budget (0: none).  A term with PS_B2I (a spec's exact arithmetic)
 * is PS_UNKNOWN here: only the Int tier reads it. */
/* After a query answered PS_INVALID by the bit-vector tier: z3's `((name value) ...)` for that query's bit-vector variables, or
 * NULL (an Int-tier answer, or none).  Valid until the next query. */
const char *ps_model(const PsSolver *s);
int ps_valid(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit);
/* The same, by the Int tier (docs/PROVER_DESIGN.md S7, docs/NARROW_INT_PLAN.md): bit-vectors of any width become Int values
 * in a signed or unsigned view; each add, subtract or multiply owes that its result stays in its width's range, proved from
 * the hypotheses whose own obligations were proved (a fixpoint).  A hypothesis the tier cannot say, or cannot trust, is
 * left out, so only PS_VALID is a proof.  The goal's conjuncts are tried one by one and an implication's antecedent counts as
 * hypotheses.  A goal with a quantifier or an array is PS_UNKNOWN. */
int ps_valid_int(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit);

/* ps_valid, with the Int tier (ps_valid_int) tried first over a non-constant multiply and after an `unknown` otherwise; only a
 * proof is taken from it. */
int ps_prove(PsSolver *s, Ps *ps, const PsT *hyps, size_t n, PsT goal, unsigned long rlimit);

int prove_selftest(void);
/* prove_fuzz.c: random 8- and 16-bit goals decided by brute force and by the tiers; nonzero on a disagreement */
int prove_fuzz(PsSolver *s, unsigned n, uint64_t seed);
int prove_fuzz_main(unsigned n, uint64_t seed);       /* `cereal selftest prove-fuzz N SEED` */

#endif
