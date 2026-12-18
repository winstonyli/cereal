/* prove_int.h - the shared types and entry points of the --prove obligation generator (prove_state.c: state and
 * helpers; prove_vc.c: the evaluator; prove_call.c: a call; prove_seq.c: unsequenced accesses; prove_run.c: the graph walk and the report). */
#ifndef CEREAL_PROVE_INT_H
#define CEREAL_PROVE_INT_H

#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "c/cexpr_int.h"
#include "c/prove_smt.h"
#include "c/prove_sum.h"
#include "c/tcfg_int.h"

/* z3's rlimit per query: 2.5x the most any proved goal used (7.8 M, a golden; the corpus at most 0.33 M; run 2026-12-06-r2-rlimit2,
 * t3).  It was 100 M, which only made each `unknown` (m61_mul's, re-proved per includer) five times dearer. */
#define RLIMIT 20000000UL

enum { V_BV, V_BOOL, V_PTR, V_INT, V_VOID };

typedef struct Val {
    uint8_t k, w;
    bool sgn;
    int al;                 /* V_PTR: the allocation */
    PsT t;                  /* V_PTR: the offset in elements, 64 bits; V_INT: an Int term (a spec value that left 64 bits) */
} Val;

/* A state slot, by kind: an integer local or parameter (SK_INT, sym; param: a parameter), an integer register of the lowering (SK_REG:
 * sym is the register number), or the offset of a pointer local (SK_PTR) or pointer register (SK_PREG) that holds allocation al (an
 * integer slot has al -1), or a pointer cell (SK_CELL): the pointers at byte offset off of each element of allocation al, or, when a
 * free object may hold them, at offset off of every object of the record or pointer type sym (al -1; cell_key), which the function stores to.  A cell's term is only present or absent (stale, 0): a store makes it stale and a stale cell refuses to load
 * (docs/PROVE_POINTEE_C1_PLAN.md, W), except a fresh store, which leaves it present; or an attribute of path allocation al (SK_LEN; off 0: its length, else its slot or base in one class, obj_slot), which
 * a fresh store re-makes (docs/PROVE_READBACK_PLAN.md). */
enum { SK_INT, SK_REG, SK_PTR, SK_PREG, SK_CELL, SK_LEN };
typedef struct Slot { uint32_t sym; uint8_t w, kind; bool sgn, param; int al; uint32_t off; } Slot;
/* An allocation: what a pointer parameter points to, with its length in elements ($len of a pointer of another pointee size scales it: prove_vc.c, TO_LEN).  Its contents are one or more FArr: an integer array per
 * integer field (one, at offset 0, for an integer pointer). */
typedef struct Alloc { uint32_t sym; uint32_t elem_bytes; TypeId rec, mty; PsT len0; uint64_t nelem; int parent; uint32_t poff; uint32_t align; uint8_t win; char name[48]; } Alloc;   /* rec: the canonical record type of a struct pointer, else 0; nelem: the constant length of a local object (> 0), else 0 (len0 is a free variable); len0: the length at entry, read only through alen; parent: PAR_PARAM for a parameter, PAR_LOCAL for the object a call returns (keyed by its call node in poff, no sym), PAR_OBJ for a local struct or array (sym) or a string literal (node in poff), else the allocation whose pointer field at byte offset poff this is (for a window, the allocation whose inline member at poff it is); mty: for a window, the member's canonical type, for an allocation of pointer elements their ptr_canon (unqualified at every depth); win: WIN_MEM or WIN_ARR for a window; name: for a witness; align: the alignment of the pointee type in bytes (a window: its home's), which bounds where a free base can put it */
enum { PAR_PARAM = -1, PAR_LOCAL = -2, PAR_OBJ = -3 };
#define AFREE(a) ((a)->parent != PAR_PARAM && (a)->parent != PAR_OBJ)   /* an allocation whose place among the others is unknown: a call result or a path */
static inline unsigned wix(unsigned w) { return w == 8 ? 0 : w == 16 ? 1 : w == 32 ? 2 : 3; }   /* the index of an integer width among 8, 16, 32, 64 */
/* Alloc.win: a window owns no storage; its contents are the home allocation's integer arrays and path allocations.  WIN_MEM: the address of one inline member,
 * indexed by its parent's element index (one of an integer or a record the model holds, else a value only: win_opq).  WIN_ARR: a decayed array member of the
 * parent's element 0, nelem elements indexed by the array index. */
enum { WIN_NONE, WIN_MEM, WIN_ARR };
/* A pointer local bound once to an allocation (an alias of a parameter, a path, a call's result or another alias): it holds that allocation at offset 0 and has no state. */
typedef struct LBind { uint32_t sym; int al; } LBind;
/* One integer array of an allocation: the field at byte offset off of each element (its width and sign), the state a store changes. */
typedef struct FArr { int al; uint32_t off; uint8_t w; bool sgn; } FArr;
/* One state cell (Ctx.cell, in st_cells order: slots, then field arrays): its entry term (0: fresh in region 0). */
typedef struct Cell { PsT entry; } Cell;

typedef struct Addr { PsT slot, idx; } Addr;      /* an integer of a field array: its slot (0 outside a class) and its unit index (0: the whole cell) */
/* A loop head's saved start state (E5, docs/PROVE_LOOP_ENTRY_PLAN.md): its cell values, and which of them its back edges must keep.
 * v is NULL until the head's region has started; keep is KEEP_TERM (the back edge holds the same term), KEEP_FRAME (a field array given a
 * frame at region start: back edges may only store at the frame addresses fr, nfr of them) or 0. */
enum { KEEP_TERM = 1, KEEP_FRAME = 2 };
typedef struct HeadRef { PsT *v; uint8_t *keep; Addr **fr; size_t *nfr; } HeadRef;

typedef struct St {
    PsT *loc, *mem;         /* one block of cells: loc is its start, per slot; mem follows it, per FArr (a later region goes after mem: st_cells counts them all) */
    VEC(PsT) hy;            /* the path condition and the accesses assumed in bounds */
    struct St *next;        /* the states waiting at one block (Ctx.pend) */
} St;

/* One access of a state cell by code, in Ctx.acc (prove_seq.c): cell is slot i or sl.len + f for field array f (in Ctx.kills, a
 * noreturn call's kill cell, prove_pois.c); idx the index term on a field array, else 0; its guard is the first nhy hypotheses of
 * state st (a state's hy only grows and every state lives to the function's end, so this is the path condition where it ran, built
 * only when read from another state); settled: sequenced before what follows its operation (a call's arguments); rgn, blk: the
 * region and block it was logged in; orig: the entry it copies (a register's replay, T3), itself if none. */
typedef struct Acc { int cell; Addr ad; St *st; uint32_t nhy, rgn, blk, orig; bool w, settled; } Acc;
#define ACCN(x) ((uint32_t)(x)->acc.len)

typedef struct Goal { SrcLoc loc; const char *label; uint32_t region; PsT conj; } Goal;
typedef struct Region { uint32_t blk; PsT *base; size_t nbase; } Region;     /* base: the head's invariants on its start state, set once it starts */
typedef struct SpecAt { uint32_t cut, node; } SpecAt;

typedef struct Ctx {
    Cfg *L;
    Checker *c;
    Ps ps;
    const uint32_t *ord;
    jmp_buf jb;
    char why[400];
    char refs[400];         /* scan_syms: the distinct symbol refusals so far, "; "-joined */
    VEC(Slot) sl;
    VEC(Alloc) al;
    VEC(FArr) fa;
    Cell *cell;             /* st_cells entries, made by scan_syms once the slots and field arrays are known */
    VEC(LBind) lb;
    bool nobind;            /* the body has a label: a declaration may be skipped, so no pointer local is bound */
    uint32_t assume;       /* the report banner's assumptions table: bit i set = entry i of assume_txt is stated */
    uint32_t nblk;
    uint8_t *cut;           /* per block id */
    uint8_t *body;          /* nblk x nblk: body[c * nblk + b], b in c's natural loop */
    uint8_t *queued;
    VEC(SpecAt) inv;
    VEC(uint32_t) ens, req;
    VEC(PsT) reqt;
    VEC(Goal) goals;
    VEC(Region) regs;
    VEC(void *) blobs;
    VEC(struct St *) sts;
    VEC(uint32_t) es, et;
    VEC(PsT) base;
    St **pend;              /* per block: the states that arrived and wait for the block to run */
    St **arr;               /* per loop head: the forward arrivals, a list through next, kept for its region's start (E1) */
    HeadRef *ref;           /* per loop head: its region's saved start, set once the region has started (E2, E5) */
    unsigned cur;
    bool inspec;
    const Contract *inh;    /* the prototype contract this function inherits: its specs are evaluated in its own pool (T6) */
    const Contract *pool;   /* set while one of them is: a local symbol of that pool means the parameter of the same position here */
    const Val *args;        /* set with pool while a callee's contract is evaluated at a call (T7): its parameters are these values, by position */
    bool atens;             /* ... and it is the callee's ensures */
    uint8_t *eff;           /* per node of the body: the EF_ bits of its subtree (scan_syms, one forward pass) */
    VEC(Acc) acc;           /* every cell access the evaluator has logged in this function (prove_seq.c) */
    U32Vec *racc;           /* per lowering register: (root, acc index) pairs of the accesses the roots feeding it logged (prove_seq.c) */
    uint8_t *rwalked;       /* per node: a root feeding a register that was walked before (its racc pairs are replaced) */
    uint32_t curblk;        /* the block run_block is running */
    struct Pq *pq;          /* what answers seq_sib and seq_under (prove_pois.c); NULL: no sibling is indeterminately sequenced */
    uint32_t *kcell;        /* per node: a noreturn call's kill cell (after the slots and field arrays), 0: none */
    VEC(Acc) kills;         /* the noreturn calls run and not yet applied at a full expression's end (seq_die, seq_kill) */
    uint32_t gnode;         /* the node ev is evaluating, whose goals a kill may excuse (TN: none) */
    U32Vec psym;            /* this function's parameter symbols by position (SYM_NONE: unnamed) */
    unsigned cmask;         /* the widths (bit log2(w/8)) whose integer arrays are one SMT array: a class (class_build) */
    PsT *abase;             /* per allocation and width, its slot and base in that array (4 pairs each; 0: none), filled by aaddr */
    Val ret;
    unsigned proved, bad;       /* the report's counts (in Ctx: prove_func's locals would be clobbered by longjmp) */
} Ctx;

extern const char *const opn[TO_COUNT];

#ifdef __GNUC__
__attribute__((noreturn))       /* it leaves by longjmp: without this, a variable set past a refusing callee reads as maybe-uninitialised */
#endif
Val unsup(Ctx *x, const char *fmt, ...);
void note(Ctx *x, const char *fmt, ...);
void *xa(Ctx *x, size_t n);
const char *fmt_a(Ctx *x, const char *fmt, const char *a);
PsT op2(Ctx *x, int op, PsT a, PsT b);
PsT and_all(Ctx *x, const PsT *t, size_t n);   /* 0 for none */
PsT notq(Ctx *x, PsT a);
PsT andq(Ctx *x, PsT a, PsT b);
Val mkv(int k, PsT t, unsigned w, bool sgn);
bool int_ty(Ctx *x, TypeId t, unsigned *w, bool *sgn);
bool ptr_compatible(Ctx *x, int al, TypeId ty, bool *sgn);
int farr_of(Ctx *x, int al, uint32_t off);
Addr aaddr(Ctx *x, const St *s, Val p, uint32_t off);
PsT class_fit(Ctx *x, int al);
PsT mem_sel(Ctx *x, PsT m, Addr a);
PsT mem_put(Ctx *x, PsT m, Addr a, PsT v);
bool mem_unput(Ctx *x, PsT m, PsT *b, Addr *a);
/* prove_frame.c */
PsT frame_mem(Ctx *x, const St *s, size_t c, const uint8_t *in, const uint8_t *st, size_t wm, HeadRef *h);
void aroot_all(Ctx *x);
bool frame_held(Ctx *x, const HeadRef *h, size_t c, PsT m);
void class_build(Ctx *x);
int farr_sort(Ctx *x, size_t i);
int farr_rep(Ctx *x, size_t i);
TypeId cell_key(Ctx *x, int *al, uint32_t *off);
TypeId ptr_canon(Ctx *x, TypeId ty);
bool field_chain(Ctx *x, uint32_t fld, uint32_t *deref, uint32_t *off, const char **why);
const char *qual_why(Ctx *x, TypeId ty, bool field);
bool is_const0(Ctx *x, PsT t);
uint32_t bound_sym(Ctx *x, uint32_t sym);
int ptr_root(Ctx *x, uint32_t n);
int ptr_alloc(Ctx *x, uint32_t n);
bool ptr_elems(Ctx *x, int al);
int slot_of(Ctx *x, uint32_t sym, bool reg);
int pslot_of(Ctx *x, uint32_t sym, bool reg);
int alloc_of_sym(Ctx *x, uint32_t sym);
int obj_base(Ctx *x, uint32_t n);
int node_alloc(Ctx *x, int parent, uint32_t sn);
int chain_alloc(Ctx *x, uint32_t d);
bool under_obj(Ctx *x, int al);
bool param_rec(Ctx *x, int al);
int path_find(Ctx *x, int parent, uint32_t poff);
int path_at(Ctx *x, int parent, uint32_t poff);   /* home, then path_find */
void home(Ctx *x, int *al, uint32_t *off);
int bnd(Ctx *x, int al);   /* the allocation whose length bounds an index into al (al, past member windows) */
int win_find(Ctx *x, int parent, uint32_t poff, TypeId mty, bool arr);
bool win_opq(Ctx *x, int al);   /* a value-only window: the address of a member the model holds neither as a record nor as an integer */
int cell_find(Ctx *x, int al, uint32_t off);
int obj_slot(Ctx *x, int al, uint32_t at);
void obj_remake(Ctx *x, St *s, int al, PsT len);
PsT alen(Ctx *x, const struct St *s, int al);
bool path_under(Ctx *x, int al, int anc);
bool path_key(Ctx *x, uint32_t fld, int *parent, uint32_t *poff, const char **why);
const char *sym_name(Ctx *x, uint32_t sym);
void scan_syms(Ctx *x);
void push_hy(St *s, PsT t);
size_t st_cells(const Ctx *x);
void st_entries(Ctx *x);
St *st_init(Ctx *x);
PsT cell_fresh(Ctx *x, size_t i, unsigned rg);
St *st_copy(Ctx *x, const St *s);
void add_goal(Ctx *x, St *s, SrcLoc loc, const char *label, PsT g);
St *merge(Ctx *x, St *list);

/* prove_vc.c */
Val ev(Ctx *x, St *s, uint32_t n);
Val store_ptr(Ctx *x, St *s, uint32_t lv, uint32_t *d, uint32_t *off);
PsT spec_expr_term(Ctx *x, St *s, uint32_t expr, const Contract *k);   /* prove_run.c */
PsT spec_term(Ctx *x, St *s, uint32_t spec, const Contract *k);   /* prove_run.c */
void mark_block(Ctx *x, uint8_t *in, uint32_t b);   /* prove_run.c: the nodes the walk evaluates in block b */
PsT cnd(Ctx *x, const struct St *s, Val v);
PsT ptr_isnull(Ctx *x, const struct St *s, Val v);   /* prove_state.c */
Val bv(Ctx *x, Val v);
PsT zero64(Ctx *x);
void check(Ctx *x, St *s, SrcLoc loc, const char *label, PsT g);   /* a goal owed at loc, then assumed on the path */
void check_at(Ctx *x, St *s, SrcLoc loc, const char *label, PsT g, bool opord);   /* check; opord: g orders the operands' accesses */
bool in_object(Ctx *x, Val p);
bool known_elem(Ctx *x, Val p);
Val prove_call(Ctx *x, St *s, uint32_t n);   /* prove_call.c */
bool call_noret(Ctx *x, const TNode *t);   /* prove_call.c */
enum { EF_CALL = 1, EF_STORE = 2, EF_MEM = 4 };
unsigned effects(Ctx *x, uint32_t n);   /* the EF_ bits of a subtree: a call, a store, a load through a pointer */
/* prove_seq.c */
bool seqon(Ctx *x);
bool seq_unseen(Ctx *x, uint32_t n);
int logacc(Ctx *x, St *s, int cell, Addr ad, bool w);
void seq_check(Ctx *x, St *s, SrcLoc loc, const uint32_t *lo, const uint32_t *hi, unsigned nops, int own);
void seq_settle(Ctx *x, uint32_t lo);
void seq_end(Ctx *x, St *s, uint32_t root, uint32_t lo);
void seq_replay(Ctx *x, St *s, uint32_t r);
void seq_die(Ctx *x, St *s, uint32_t n);
PsT seq_dead(Ctx *x, St *s, uint32_t n, bool opord);
/* prove_pois.c */
void seq_mark(Ctx *x);
bool seq_sib(Ctx *x, uint32_t n, size_t c);
bool seq_under(Ctx *x, uint32_t n, size_t c);
bool seq_poisons(Ctx *x, uint32_t n, int c);
PsT seq_pois(Ctx *x, uint32_t n, int c, PsT cur);
void seq_hide(Ctx *x, St *s, uint32_t n, PsT *keep);
int store_cell(Ctx *x, uint32_t tg);     /* prove_scan.c */
int fresh_store(Ctx *x, uint32_t st);    /* prove_scan.c */
bool path_named(Ctx *x, int P);
int path_cell(Ctx *x, int al);
bool cell_remakable(Ctx *x, int c);

#endif
