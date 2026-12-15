/* prove_walk.h - walks over the prover's term DAG (prove_smt.h) and its printing.
 *
 * Terms share subterms: the array a store builds on is also read by the value it stores, so a write chain through one array
 * is 2^n nodes as a tree and n as a DAG.  A walk that does not remember what it saw costs the tree, so every walk over a
 * term takes a PsSet, and the printer let-binds a node several others use (ps_print). */
#ifndef CEREAL_PROVE_WALK_H
#define CEREAL_PROVE_WALK_H

#include "prove_smt.h"

typedef struct PsSet { PsT *k; uint32_t *n; size_t cap, len; } PsSet;    /* node -> number, open addressing, at most half full; {0} is empty */

void ps_set_free(PsSet *s);
uint32_t *ps_set_at(PsSet *s, PsT t);       /* t's number, a new one (0) if t is not in the set; the pointer holds until the next insertion */

/* fn(u, node, t) on the first arrival at each node reachable from t, parents before children; false: leave its children out.
 * The set counts the arrivals, so after the walk it holds how many nodes of the walk use each node. */
void ps_walk(const Ps *ps, PsSet *seen, PsT t, bool (*fn)(void *, const PsNode *, PsT), void *u);

/* Does a node of t, one the walk (seen) has not been to, satisfy is(ps, node, arg)? */
bool ps_any(const Ps *ps, PsSet *seen, PsT t, bool (*is)(const Ps *, const PsNode *, int), int arg);

void ps_put_sort(StrBuf *sb, int sort, unsigned w);     /* an SMT-LIB sort */

#endif
