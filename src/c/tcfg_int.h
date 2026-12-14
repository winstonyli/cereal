/* tcfg_int.h - the control-flow graph of one function (tcfg.c), as the code
 * generator (cgx86.c) reads it. */
#ifndef CEREAL_TCFG_INT_H
#define CEREAL_TCFG_INT_H

#include "c/tast_int.h"

enum { TK_NONE, TK_JMP, TK_BR, TK_SWTCH, TK_IJMP, TK_RET };

typedef struct CCase {
    int64_t v;
    uint32_t to;
} CCase;

typedef struct CBlk {
    U32Vec st;              /* the statement nodes, in order */
    VEC(CCase) cases;       /* swtch: the case values and their blocks */
    uint32_t val;           /* br, swtch, ijmp, ret: the value node, TN: none */
    uint32_t a, b;          /* jmp: a; br: a if true, else b; swtch: a = default */
    uint32_t pos;           /* placement order (the printed number), TN: unplaced */
    uint8_t term;
    bool used;              /* some edge leads here */
    bool reach;
} CBlk;

typedef struct LabEnt {
    uint32_t id, blk;
} LabEnt;

typedef struct Tgt {
    uint32_t brk, cont, sw; /* sw: the switch's dispatch block, TN: a loop */
    uint32_t creg;          /* L->creg where the loop or switch is lowered: a break or continue under another leaves a value */
} Tgt;

typedef struct Cfg {
    El *e;
    VEC(CBlk) b;
    VEC(LabEnt) labs;
    VEC(Tgt) tg;
    uint32_t cur;           /* the block being filled, TN: none (dead code) */
    uint32_t npl;
    uint8_t *hs;            /* per original node: control flow hides in its subtree */
    uint32_t n0;            /* the original nodes are 0 .. n0 - 1 */
    uint32_t nreg;          /* registers made so far (reg N, N < nreg) */
    uint32_t creg;          /* register + 1 of the value being lowered (a root made meanwhile feeds it), 0: none */
    bool disc;              /* the next lx's value is discarded (an expression statement's): a comma or statement expression fills no register */
    bool jout;              /* a jump leaves a value being lowered (L->creg), or a label lies inside one: --prove refuses (prove_run.c) */
    U32Vec rtag;            /* per node, a root's tag: (register + 1) << 1 | 1 if a sequence point follows it before its consumer; 0: none */
    long adj;               /* statements added (spill stores) less dropped */
    size_t nstruct;         /* statement nodes of the structured tree (counted before the unplaced nodes are overwritten) */
    char why[96];
} Cfg;

/* The register (+ 1) root feeds, 0: none; *seq: a sequence point follows root before the register is read (tcfg.c). */
static inline uint32_t cfg_root_reg(const Cfg *L, uint32_t root, bool *seq)
{
    uint32_t v = root < L->rtag.len ? L->rtag.data[root] : 0;
    *seq = v & 1;
    return v >> 1;
}


static inline const TNode *nd(Cfg *L, uint32_t n)
{
    return &L->e->nodes.data[n];
}

static inline uint32_t kid(Cfg *L, uint32_t n, uint32_t j)
{
    return L->e->kids.data[nd(L, n)->kid0 + j];
}

/* tcfg.c: the node and root-tag makers the lowering uses, and a pass over the built graph (prove_split.c) shares. */
void cfg_tag(Cfg *L, uint32_t n, uint32_t r1, bool seq);
uint32_t cfg_clone(Cfg *L, TNode proto, const uint32_t *k, uint32_t nk);
uint32_t cfg_newn(Cfg *L, int op, TypeId ty, SrcLoc loc, int64_t val, const uint32_t *k, uint32_t nk);
uint32_t cfg_reg_load(Cfg *L, uint32_t r, TypeId ty, SrcLoc loc);
uint32_t cfg_set_stmt(Cfg *L, uint32_t r, TypeId ty, uint32_t v);

/* prove_split.c: each record store statement over the placed blocks ord becomes one store per leaf (first step of run_prove). */
void prove_split(Cfg *L, const uint32_t *ord);

/* cgx86.c: the function as x86-64 assembly (AT&T syntax) on out, or a
 * comment line saying why not.  ord lists the placed blocks in order. */
void x86_func(Cfg *L, const uint32_t *ord, FILE *out);

/* prove_run.c: --prove, the function's proof obligations and their status on out. */
void prove_func(Cfg *L, const uint32_t *ord, FILE *out);

#endif
