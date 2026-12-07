/* prove_memo.h - the prover's memo of failed queries (docs/PROVE_OBLIGATIONS_DESIGN.md section 5, "The failure memo").
 *
 * A query z3 answered `unknown`, or `sat` with the model fetched after it, is kept on disk, keyed on the whole text the pipe
 * was sent plus the solver's identity, and the same query is answered again without the solver.  Only failures are kept: a
 * wrong or stale entry can cost a proof, never claim one.  Why, and what it rests on: the design doc. */
#ifndef CEREAL_PROVE_MEMO_H
#define CEREAL_PROVE_MEMO_H

#include "common.h"

#if defined(__unix__) || defined(__APPLE__)
#define PM_POSIX 1
#endif

/* The memo directory: $CEREAL_PROVE_MEMO when set (empty: none, the memo is off; tests and timing runs), else
 * $XDG_CACHE_HOME/cereal/prove-memo, else $HOME/.cache/cereal/prove-memo; NULL when off or there is no home.  Caller frees. */
char *pm_dir(void);
/* The solver's identity: cmd, and the device, inode, size and modification time of the program its first word names (found
 * on PATH unless it holds a '/').  NULL when the program is not found or there is no POSIX: no memo.  Caller frees. */
char *pm_solver_id(const char *cmd);
char *pm_path(const char *dir, const char *key);       /* the entry's file: dir/<64-bit hash of key, hex>.  Caller frees. */
/* The value kept for key, or NULL: key's file holds exactly key, a NUL byte, then the value.  Caller frees. */
char *pm_get(const char *dir, const char *key);
void pm_put(const char *dir, const char *key, const char *val);  /* keeps val for key (a temporary file, then renamed); best effort */

#endif
