/* prove_memo.h - the prover's memo (docs/PROVE_OBLIGATIONS_DESIGN.md section 5, "The memo").
 *
 * Every answer is keyed on the whole text the pipe was sent plus the solver's identity, and the same query is answered again
 * without the solver.  Two tiers behind one get and put: the run's tier holds every answer this process's solvers gave,
 * `unsat` included, in memory until exit; the disk tier holds only failures (`unknown`, or `sat` with the model fetched after
 * it), so a wrong or stale file can cost a proof, never claim one: an `unsat` is never written there, and never believed when
 * read.  Why, and what it rests on: the design doc. */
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
/* The value kept for key, or NULL: the run's tier first, then key's file, which holds exactly key, a NUL byte, then the
 * value (`unsat` there is a miss).  Caller frees. */
char *pm_get(const char *dir, const char *key);
/* Keeps val for key: in the run's tier, and unless val is `unsat` in dir too (a temporary file, then renamed; best effort). */
void pm_put(const char *dir, const char *key, const char *val);

#endif
