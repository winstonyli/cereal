/* prove_sum.h - the contracts --prove retains from the functions of a run (docs/PROVE_CALLS_FIELDS_PLAN.md, T5).
 *
 * A function's requires and ensures are lowered on their own into a heap El that the Checker keeps after the unit is done, so a
 * later unit's call site (T7) or prototype (T6) can read them.  The body's El is not retained: a contract does not depend on
 * whether the body lowers. */
#ifndef CEREAL_PROVE_SUM_H
#define CEREAL_PROVE_SUM_H

#include "c/tast_int.h"
#include "c/tcfg_int.h"

typedef struct Contract {
    El *e;                  /* the retained pool: the TO_SPEC trees of req and ens, and their strings */
    Cfg stub;               /* a Cfg over e and nothing else, so the evaluator's nd() and kid() read the pool */
    U32Vec req, ens;        /* TO_SPEC node ids in e (empty when unlowerable) */
    U32Vec psym;            /* the parameters' symbol refs in position order (SYM_NONE: unnamed); compared by equality only (lsyms is per unit) */
    uint32_t sym;           /* the function's symbol ref */
    bool proto;             /* written on a prototype (a definition without specs inherits it), not on a definition */
    bool unlowerable;       /* a requires or ensures did not lower: the contract is none */
    bool call_unusable;     /* a spec holds a TO_SLICEEQ: fine for a body proof, not for a call site */
} Contract;

/* Lowers and retains the contract of the function definition root, or of the prototype INIT_DECL root (a no-op when it has no specs, or
 * its signature does not lower; an error when the function would have two contracts). */
void sum_retain(Checker *c, uint32_t root);
/* The retained contract of the function with symbol ref sym, or NULL. */
const Contract *sum_find(Checker *c, uint32_t sym);
/* checker_finish: closes the run's solver, since a link run keeps the Checker to the end (a later goal opens a new one) */
void prove_end(Checker *c);
/* checker_free: the prover's per-run state (the retained contracts and the solver) */
void prove_free(Checker *c);

#endif
