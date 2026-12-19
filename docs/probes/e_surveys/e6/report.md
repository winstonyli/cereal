<!-- agent report, e6 rep, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/e at the time -->

HEADLINE (e6): Dropping the "a call with a pointer result" refusal for memcpy/memset/memmove (unsound upper bound, treated as a contract-free void call) turns 94 more corpus functions into translated ones. The corpus tuple goes from (3777,1577,1358,426,6385,8861) to (3777,1672,1440,448,6818,9534), a delta of (0,+95,+82,+22,+433,+673). Nothing is lost. 94 of the 95 are the functions whose only refusal is such a call; the 95th is a name collision (`asm_operand`, deduped by name). Recommendation: do it, but only as the record-shaped rewrite in prove_split.c. A bare "treat as a contract-free call" is not enough, because of the bounds obligation and the used result (details below).

All figures are MEASURED unless marked inferred. Counts are deduped by function name, as g4an.py does.

BUILD AND CONTROL
- Throwaway tree: ~/g2r4/x/e/e6/tree (a copy of ~/cereal-s1 with a patch to src/c/prove_call.c, patch.py beside it).
- Build A (tag only): no E6_DROP set. The refusal text for memcpy/memset/memmove becomes "a call with a pointer result [mem]". Its tuple equals out_c exactly (delta 0,0,0,0,0,0), so the tag changes no verdict and out_a is a valid control.
- Build B: the same binary run with E6_DROP=1. For those three callees the call gets a void result and is otherwise an ordinary contract-free call, which havocs every field array and applies assumption bit 32.
- Outputs: ~/g2r4/x/e/e6/out_a and out_b. Scripts: an.py (reason tally), st.py, st2.py, st3.py (body scan).
- The same 204 files ran under the corpus lock, with the same exit-code mix (19 exit=0, 185 exit=1) in both runs. No crashes.
- Only the libc call forms matter. The corpus has no `__builtin_mem*` in user code. The only "the intrin operation" refusals are the atomic_* functions (not memory calls).

COUNTS ON out_c / out_a
1. Functions whose reason list contains the mem-call refusal, in any position: 171. Of these:
   - 99 have it as their only reason. This matches the PARKED row's 92 once duplicate-name collapsing is allowed for.
   - 137 have it listed first.
   - The baseline has 176 functions with any "a call with a pointer result", so mem calls are 171 of those 176.
2. Body scan of every located function (3581 of 3777 located, 196 not found by name) for a `mem(cpy|set|move)(` call:
   - 395 functions have one. 394 of them are refused in the baseline and 1 translates.
   - Call sites: 375 memset, 164 memcpy, 20 memmove.
   - Only 1 call has its result used: `return memcpy(xmalloc(...), p, n)`.
   - Of the 395, 94 translate in B. The other 300 still refuse for other reasons. The reason list stops early, so the body scan is the "any position" count and the 171 undercounts it.
3. The 94 functions that start translating, by call kind used: memset 68, memcpy 26, memmove 2 (a function can use more than one kind).
   - 74 of them have a `sizeof` in a mem call.
   - 64 have `memset(..., 0, ...)`.
   - The shapes of their call sites by regex (inferred, not type-checked):
     - 41 memset through a pointer with sizeof-object
     - 23 memset on `&x` with sizeof-object
     - 8 memcpy through a pointer with sizeof-object
     - 2 memmove through a pointer with sizeof-object
     - 23 memcpy through a pointer with a byte count (`n`)
     - 11 memset through a pointer with a byte count
   - So about 72 of the 108 call sites have the sizeof-object form that a record or object rewrite could take. The byte-count forms are buffer fills, not records.

NEXT REFUSAL OF THOSE THAT STILL FAIL
Of the 171 [mem]-tagged functions, 94 translate in B and 77 still refuse. First reason in B:
- 16 a pointer field of an indexed element
- 13 the addr operation
- 12 a pointer that is assigned two allocations
- 12 a struct or array by value
- 5 a comparison or pointer used as a value
- 5 a pointer read after the function may have re-pointed it
- 3 a pointer local whose initializer is not its allocation
- 3 a pointer assigned a non-pointer (NULL or an integer)
- 2 a pointer put into a local object by its initializer
- 2 a dereference or view of a struct allocation
- 1 each of: a call with a result outside the subset, a pointer comparison, the ptrdiff operation, a constant of a non-integer type
Of the 99 "only mem" functions, 5 still refuse: 3 a pointer field of an indexed element, 2 the addr operation.
Of the wider 300 (body-scan mem callers that still refuse), the first reasons are 83 "global, static or function P", 41 "a field of a pointer that is not a parameter plus an index", 17 "a struct or array by value", 16 "the addr operation", 16 "a pointer field of an indexed element", 16 "X to a non-integer", 13 "a pointer that is assigned two allocations", then smaller ones. These are the usual corpus blockers, not mem-specific.

HOW FAR B IS FROM SOUND (mix of measured and inferred)
- The havoc is a sound over-approximation of what a mem call writes. Every leaf is a field array and a contract-free call refreshes all of them (inferred from the prove_call.c havoc loop, not independently tested).
- What B omits:
  1. The write-bounds obligation: the destination must be valid for the whole `sizeof T`, and for memcpy the source too. This only adds goals, so it can only add unproved goals and cannot remove translations.
  2. The zero-fill or copy facts. B only havocs, so reads after `memset(&t,0,sizeof t)` are fresh. B's new goals are 673, of which 433 proved. That is 64%, against 72% for the whole corpus (6385 of 8861). A real model would turn some of the 240 unproved goals into proved ones (inferred; I did not break these down by mem dependence).
  3. The result value. With E6_DROP it is V_VOID. That is wrong where the result is used (1 body site), so a real implementation must refuse a used result.
- So +94 translated and +22 fully proved are an upper bound for "contract-free void", and fully-proved is plausibly higher with real zero/copy facts.

SOUND MODEL SKETCH AND SIZE (inferred, from reading prove_split.c, 341 lines, and docs/PROVE_STRUCT_COPY_PLAN.md)
- Where: a new statement shape in prove_split.c's `sp_stmt`, beside the existing TO_STORE and TO_LOCAL record cases. It is purely a rewrite before the prover, so the prover gains no rule. This is the plan's "split before the prover" mechanism.
- Shape: statement `memcpy(d, s, N)`, `memset(d, 0, N)` or `memmove`, with the result discarded.
  - Strip casts from `d` and `s` to get pointer-to-record `T*` expressions.
  - Require N to be a constant equal to the record size (`sizeof(T)`, `sizeof *d`, `sizeof d_obj`). Anything else is left as the call and refuses as today.
- memcpy: rewrite to `*d = *s` as a record store. That reuses `sp_copy` and `sp_stores` unchanged, giving one store per leaf, pointer leaves included. Overlap is UB for memcpy, so the copy is exact-overlap-or-none, the same as a struct assignment. Padding is ignored, as it already is for struct copy.
- memset to 0: one store of the zero constant per leaf, typed by `sp_leaves`. A pointer leaf gets a 0 NULL store; if the pointer-store rule refuses a NULL store, that is the same existing refusal as for `p->ptr = 0`.
- memset to a non-zero value: leave refused. A byte pattern is not a leaf value except for 0 and -1.
- memmove: exclude, or only when `d` and `s` are the same cast-free expression. The two memmove-only functions are not worth it.
- Obligations come free from the leaf stores (valid element, bounds, poison, dead stores, sequencing). The `sizeof` is checked syntactically at rewrite time.
- Unions, packed records, VLA, volatile and atomic records are refused by `sp_leaves`/`sp_q`, as for struct copy.
- Size: about 60 to 90 lines of C in prove_split.c (a matcher plus a leaf-fill variant of `sp_stores`), a call-statement case in `sp_stmt`, and a tests/prove/ file with true and false cases (a size not equal to the record, a used result, a non-zero memset, and a false-proof twin as the struct-copy plan did). Roughly a few hundred lines with tests and goldens, plus a PARKED and docs update. The same mechanism lets the PARKED "libc prelude" row drop its mem case.
- Coverage ceiling (inferred): about 70 of the 94 functions, i.e. the sizeof-object shapes. The byte-count shapes (23 memcpy and 11 memset call sites with `n`) need an array or buffer fill model (a fill of an integer array window, i.e. a quantified fresh or zero array). That is the "libc prelude" work and is separate and bigger.
- Check before building: after the rewrite, re-run the corpus and compare with B. B (+94 translated) is the ceiling, and the real gain is whatever fraction of the 94 are record-shaped.

RECOMMENDATION
1. Unpark the row "`memset` and `memcpy` of a record, in `--prove`". Its trigger (20 or more functions whose only refusal is this) is met: 99 only-reason functions, 94 of which translate when the refusal is dropped.
2. Implement the record-shaped rewrite in prove_split.c (above). Do not add a "contract-free libc call" special case in prove_call.c, because it would miss the bounds obligation and the used-result case.
3. Park the byte-count buffer forms (about 34 of 108 call sites) under the libc prelude row, with this measurement as evidence.

DEVIATIONS AND NOTES
- No git, no edits to the Windows checkout or ~/cereal-s1.
- The corpus ran twice under the lock (about 95 s each, waited behind another session's run).
- No processes left running. Throwaway files remain in ~/g2r4/x/e/e6 (tree, out_a, out_b and the scripts).
- The 196 unlocated functions are not covered by the body scan. The 94 and 171 figures come from the prover output and do not depend on the scan.
- The shape counts (sizeof-object versus byte count) are regex-based on source lines, not type-checked, so treat them as approximate.
- This run did not test the sketch's soundness. The model and its size are inferred from the code and the plan.