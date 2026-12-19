# --prove on real code: what it refuses (run 2026-11-22-n1-corpus)

`cereal check --prove` over 166 files (`src/*.c`, `src/c/`, `src/lsp/`, `src/analysis/`, `tests/eval/`), commit 0d69ff6, no contracts, 343 s in all
(slowest file 7.3 s). Raw output: `%LOCALAPPDATA%\claude-runs\cereal\2026-11-22-n1-corpus` (`all.txt`, `files.tsv`); script `~/n1.sh` in WSL.
The corpus is the compiler itself plus small eval programs: struct-heavy, so it overstates the struct share for typical array code.

Result: 10663 functions. 10639 are refused at their first out-of-subset construct, 24 reach obligations (7 proved, 19 not proved
(sat): all are bounds writes or reads on pointer parameters with no `requires`, so the lengths are unconstrained; expected).

First refusal reason per function (top of the list):

| count | reason | home |
|---|---|---|
| 7645 | the pointer to a non-integer (struct and pointer-to-pointer parameters) | `PARKED.md` chunk heap row |
| 483 | an object of a type outside the subset | same |
| 473 | the intrin operation (atomics, builtins) | none |
| 461 | binary `&` (bit and); with `\|` 60, `^` 40, `~` 7: 568 bitwise | none |
| 344 | a load of a field | chunk heap |
| 194 | a store to a reg | none |
| 178 | a comparison or pointer used as a value | built (v1, 2026-11-23); the PARKED `?:` row keeps the spec and pointer cases |
| 126 | a call | none |
| 104 | a switch, computed goto or open block | none |

None of the refusals is index arithmetic: the Int tier's gaps (conversions, path facts into loops; the second built 2026-12-17, entry "After a loop starts from what reaches it" below) do not show up here.
Next steps by count: see the correction below (the counts are per translation unit).

## Correction (2026-11-22, o1 survey)

The counts above are per translation unit: a `static inline` function in a header is listed once per file that includes it.
The 568 bitwise rows are 39 distinct functions (544 rows are header functions: `punct_is_*` 344, `cindex_rename_blocker` 53,
`type_qual` 42, hash.h helpers 15 each). The same inflation applies to the 10663 total, so read the table as a ranking, not a
count of functions. With `& | ^ ~` supported, 6 of the 39 functions (52 of 568 rows) translate; the next refusals are a call (15 functions,
67% of rows, mostly `punct_ent()` and glibc's ctype macros), a shift (13) and an assignment to a parameter (4); this is from
reading the bodies, not a run.

## After bitwise operators (run `2026-11-22-t1-corpus-bitwise`, commit 7f3ac9d)

Distinct functions with a proof report: 18 -> 22 (`line_vcol`, `ref_file_scope`, `round_up`, `type_qual`; `line_vcol` has 1 not proved).
No first refusal names `& | ^ ~` any more (568 rows -> 0). The survey predicted 6: `is_pow2` and `observed_edge` instead stop at
"a store to a reg" (a local assigned in a way the evaluator refuses). Calls are now 165 rows, 51 distinct functions (the top refusal
behind the bitwise ones), then `>>` 60, then `addr` 60. Raw: `~/n1b` in WSL (before: `~/n1`).

## Calls (t2 survey, 2026-11-22; supersedes the call figures above)

Call-first functions after bitwise support: 48 distinct in `src/` (62 with 14 test programs), not "15 functions, 67% of rows" and not
"51" (the n1 figure). 111 of the 165 rows are 8 header functions (7 in `hash.h`, `bi_find_call`) repeated per translation unit.
`punct_ent` is not the main case: `punct_is_*` now stop at "a load of a field"; only `is_binary_op` is call-first there. Call-first is a lower bound,
since struct-pointer, global and pointer-local refusals come first (scan_syms runs before `ev`).
By callee class (a caller can touch several): libc/ctype 33, pure integer leaf 11, callee with a loop or further calls 11, extern without a body 2,
table lookup 1. With contract-only call support about 7 of the 48 would pass, all with empty or hand-written summaries; the rest stop next at
string literals (~14), shifts (~8), `?:`/`||` as a value (6), assignment to a parameter (~5), `&` of a local (5), ctype's pointer-to-pointer (5).
That tally is from 32 traced callers (reading, not a prototype). Calls alone barely move the corpus.

## After `?:`/`||` values and shifts (a3, 2026-11-23, run `2026-11-23-corpus-shifts`; before: `~/n1b`, after: `~/n1c`)

Same corpus and script as "After bitwise operators", deduped by function name. Translated functions (a summary line printed): 22 -> 80
(estimate ~44); with at least one goal: 8 -> 17 (estimate ~12); none fully proved, since the corpus carries no contracts and the bounds goals
are `not proved (sat)` by design. Refusal rows: "a store to a reg" 48 -> 0, "a comparison or pointer used as a value" 8 -> 0, "the operator" 29 -> 16,
now all `/` (6) and `%` (10); the new reason "a register of a type outside the subset" has 13 rows (pointer-typed `?:`/`||` values). The
rest is unchanged: struct and non-integer pointers (3202 rows), globals (170), objects (244), calls (52), switches (18). The next
unlock by count is division (`/ %`, 16 rows), then pointer-typed registers (13), then parameter assignment (12).

## After `/` and `%` (b1, 2026-11-23, run `2026-11-23-corpus-div`; before: `~/n1c`, after: `~/n1d`)

Same corpus and script, deduped by function name from the per-function summary lines. Translated functions 80 -> 89; with at least one goal 17 -> 25;
functions whose every goal is proved and none unsupported: 0 -> 4 (the first; each has a divisor or bounds goal the code itself discharges). The
"the operator" refusals (`/` 6, `%` 11 rows) are gone, and 9 `divisor` goals are owed. Raw (not deduped) rows now: "a register of a type outside the
subset" 65, "an assignment to a parameter or a pointer" 61; the earlier 13 and 12 were deduped by function, so the two bases do not compare.
Everything else (struct and non-integer pointers, field loads, intrinsics, calls) is unchanged in kind.

## After calls and struct fields (CP, 2026-11-25, run `2026-11-25-cp-corpus`, commit 7ca7ac3; before: `~/surv5/base`, after: `~/cp/new`)

The 199 `src/` files of the x1 measure (`~/surv5/run.sh`), deduped by function name (`~/cp/an.py`). Functions 3,638 -> 3,666 (more files parse); translated 69 -> 316; reaching a goal 20 -> 187; no function translated before and refused now. Goal rows (not deduped; headers repeat per file): proved 103 -> 1,202, not proved (sat) 23 -> 193, not proved (unknown) 0 -> 17. 181 of 199 files exit 1 (a report with a not-proved or unsupported function), no crash or timeout. The 385 `expected identifier` errors are the same 386 as before (`src/gcc_dumps.h` and friends, not standalone headers). Still stopping (3,350 functions), first reason: pointer local 983, object of a type outside the subset 733, field of a pointer that is not a parameter plus an index 303, pointer to a non-integer 246, global/static/function 238, field outside the integer arrays 199, `addr` 140, register of a type outside the subset 102. New call refusals among them: conditional value beside a call over memory 75, no prototype or variadic 45, pointer result 42, unsequenced operands 40. T6's "contract on both" error: 0 rows.

## Struct locals and `&` (z29 survey, 2026-11-25; read-only, no code)

Of the 3,350 stopping functions, 733 stop first at "the object X of a type outside the subset" and 140 at "the addr operation" (`~/cp/ob.py`). 60 + 40 were sampled and classified by a Sonnet reading of the source (`~/cp/obj_sample.tsv`, workflow `wf_985590c5-471`), so counts are indicative. Objects: struct locals 40 of 100 rows, then `&param->field` and `&scalar` forms, small int arrays 7, char buffers 4, floats 4 and `va_list`/`FILE` 3 (neither covered by any local-allocation mechanism). Most struct locals are only filled by a call (`kids_free(&k)`, `stat(&st)`). A static allocation per struct, array or address-taken local clears the first blocker in 54 of 100 rows but leaves about 5 free of other blockers (`sx_new`, `respond_error`, `put_type`, `look`, `fixset_add`), roughly 35 of 733. The next blockers, in order: loads through a loaded pointer (`c->nodes[i]`, `k.p[j]`), varargs and string literals, pointer locals, struct returned by value, `vec_push` realloc growth, function-pointer globals. About half of the 40 `&` rows take `&param->field` (`&c->tt`, `&w->items[i]`) as a call argument, an interior pointer into a parameter's allocation; after it only opaque calls remain, so an estimated 70 of 140 functions. Parked: `PARKED.md` "Struct locals and `&`".

## Loaded-pointer fields (z34 survey, 2026-11-25; read-only, no code)

303 functions stop first at "a field of a pointer that is not a parameter plus an index" (all 303 have only that class of reason; the phrase appears in 1,620 stopping functions anywhere, so it is also the next blocker behind most struct-local and pointer-local rows). 60 sampled, Sonnet-classified (`~/cp/lp_sample.tsv`, workflow `wf_18b199d2-0a3`), indicative: 58 are rooted at a parameter; shapes `param->a.ptr[i]` 20, depth 2+ chains 12, `param->ptr[i].field` 10, `param->ptr[i]` 6, `param->ptr->field` 5; 34 only read, 16 store, realloc or free the pointer field (`vec_push`, `free`, NULL stores); the target's length is a sibling count field in 45, a constant in 8, unknown in 7; 9 need disjointness of two pointer fields. A derived allocation per parameter path (own field arrays, length from a contract, disjointness in the assumptions banner) clears the blocker in 37 of 60 (an estimated 185 of 303). What remains after it: contracts the author must write (`d < ix->ndecls`), indexes read from array contents that need a data invariant (CSR tables, linked lists, `ents[ents[t].canon]`), struct returned by value, string literals and `strcmp`, calls without contracts (handled by havoc), recursion. The 23 it does not clear free or reallocate the field.

## After pointer-field allocations (P3, 2026-11-25, run `2026-11-25-p3-corpus`, commit 66fd8ca; before: `~/cp/new`, after: `~/cp/p2`)

Same 199 `src/` files and script, deduped by function name (`~/cp/an2.py`). Translated 316 -> 415 (+99; the survey estimated about 185 of the 303 first-blocked functions, sampled 37 of 60 and measured 99 translated, so the estimate was high by about half: the rest stop next at the blockers the survey listed, pointer locals 901, objects outside the subset 702, non-integer pointers 383); reaching a goal 187 -> 279; no function translated before is refused now. Functions still stopping 3,350 -> 3,252. First blocker "a field of a pointer that is not a parameter plus an index" 303 -> 175; "a field that is not one of the pointer's integer arrays" (pointer-field stores, `c->nodes = 0`, struct copies: the z43 shapes) 199 -> 59. Goal rows (not deduped): proved 1,202 -> 1,886, not proved (sat) 193 -> 1,644, unknown 17 -> 17, solver error 0. The sat rows are expected: a path's length is a free variable until a `requires` states it, so every bounds goal on a path in a corpus with no contracts is sat with a witness naming `$len(c->nodes) = N`. 181 of 199 files exit 1 as before, no crash or timeout. Tests: `tests/prove/path_*.c` (five files, 32 functions).

## Surveys after P3 (2026-11-25; read-only, no code; corpus `~/cp/p2`, 3,667 functions, 3,252 still refused)

**Pointer locals** (901 functions stop first at "the pointer local X", raised at `prove_state.c:412`). Sample: every 3rd row of `~/cp/ptrlocal_sample.tsv` (40 of 120; 39 classifiable). Uses: call or malloc result 20 (a fresh opaque allocation of unknown length), alias of a parameter or field or `base + off` 15 (an existing allocation plus an offset), cursor 1, list walk 1 (both need a loop invariant), address-of or out-parameter 2. Of the 120: 19 (16%) have no other refusal, 34 (28%) only "a field of a pointer that is not a parameter plus an index" (which a bound local should clear), 67 (56%) also stop at objects or registers outside the subset; 47% name more than one pointer local. Estimate for "(allocation, offset) bound at assignment, straight-line, no loop-carried change": 130 to 200 newly translated, high 270; the 200 halves the 400 upper figure because P3's estimate came in at half. Not covered: cursors, list walks, out-parameters, phi-merged pointers, unknown-length call results (bounds goals sat until a `requires`).
**P1 result (2026-11-26):** the static shape built in 45e59d3 translated 8 more functions (415 to 423), not the estimated 127; see `docs/PROVE_POINTER_LOCALS_PLAN.md` "Results".
**Blocker re-survey (2026-11-26, `~/cp/pl1`, scripts `~/cp/s2.py`..`s7b.py`, Sonnet-classified, indicative):** of 906 first-blocked at "the object X of a type outside the subset", 512 are struct locals, 199 array locals, 51 struct or float parameters, 43 `va_list`, 23 float locals. A static allocation per local clears the reason for at most 189 functions with nothing else needed; array locals 76, struct locals 41 (about 80% of struct-local functions then stop at "a field of something but a dereferenced pointer parameter", so struct locals need field access on a non-parameter object). "The pointer X to a non-integer" (457) is never a local declaration (184 `void *` parameters, about 176 pointers loaded from a field, about 53 pointer-to-pointer): at most 90 functions have no other reason. Plan on 15 to 35% of any ceiling, as P1 gave 8 of 127. Order if continued: array locals, then struct locals with a general non-parameter field mechanism; `PARKED.md` row "Struct locals and `&` in `--prove`".

**Variadic calls and string literals.** The refusal "a call of a function without a prototype or with a variable argument list" (`prove_vc.c:430`): first refusal 58, anywhere 70, only refusal 42 (an undercount: 777 of the 3,252 refused bodies call a variadic function; `cwarn` 130, `cerror` 113, `snprintf` 95, `fprintf` 92, `sb_printf` 68, `cnote` 48, `arena_printf` 34, `fatal` 32). Of the 42, 38 pass a string literal and stop next at "the addr operation"; only 4 (`h_malloc`, `h_memmove`, `h_time`, `bind_to_parent`) have none and are untested. Literals have no refusal of their own: they show as "the addr operation" (192 rows, 171 functions first; only 34 of those contain a literal), "the pointer local s" and "the object b of a type outside the subset". 1,085 of the 3,252 refused bodies contain a literal (819 as a call argument, 311 as a value). Cheapest mechanism: a literal is a read-only allocation of length strlen+1, and variadic or no-prototype calls take the contract-free path in `ev_call`; estimated 75 to 95 functions. Not covered: a pointer local or `?:` choosing between literals (`Val.al` is a static index), a char array with a literal initializer, the `strlen` result tied to `$len`, `snprintf` writes into a length-contracted buffer. Parked in `PARKED.md`, held for pointer locals.

**Local objects (L1, 2026-11-27, `~/cp/ob1` against `~/cp/pl1`, 199 files, 3669 unique functions).** Translated 423 -> 448, reaching goals 287 -> 308, goals 773 -> 901; no function that translated or reached a goal before does not now. 25 newly translated (plan estimate 25 to 60). "The object X of a type outside the subset" is now the first reason of 114 functions (was 906).

**Correction to the pointer-local estimate (deep survey, same day).** A regex pass over all 901 first-refused functions (0 errors in 72 hand-checked) put the ceiling at 221 (91 with no other refusal, 130 with only the non-parameter field load), but the corpus run stops at `scan_syms`: of the 91, 76 get a local from a call (a pointer call result, `prove_vc.c:433`, unbuilt) and 49 test a pointer in a condition or compare. Without those two only 38 remain, and the static binding alone is about 38 to 50. The 130 to 200 above holds only for the bundle (binding, call results, nullness). Cursors with a loop-carried offset are 23 of 560 (about 4%). Failing reasons among the 901: field-of-field 91, `&x` out-parameter 60, interior address 35, `?:` of different roots 21, pointer-to-pointer 15, list walk 13. Details and soundness hazards: `docs/PROVE_POINTER_LOCALS_PLAN.md`.

**String literals (literal plan L1, 2026-11-27, `~/cp/lit1` against `~/cp/ob2`, 199 files, 3669 unique functions, commit e6220d3).** Translated 448 -> 482, reaching goals 308 -> 337, proved goals 2090 -> 2142 (not proved 1739 -> 1871: the newly translated functions bring new unconstrained indexing goals); no function that translated before does not now. 34 newly translated, 29 newly reaching (`h_strchr`, `excused`, `pq_range`, `suffix`, `usage`, `is_feature_test`, ..). The w3 proxy predicted 23 translating and 22 reaching of the 41 refused functions; the whole-corpus figures above include functions the proxy did not cover. "The addr operation" is now the first reason of 165 functions. Gate `2026-11-27-lit-l1`: run 2457/0, san 2457/0 findings 0, globals 34 allowed, verify 2/1/0 differ as before, callgrind 3.8006G (3.800G before).

**Interior addresses as call arguments (address plan C1+C2, 2026-11-28, `~/cp/arg1` against `~/cp/lit1`, same 199 files, commits ee58247 and 88db372).** Translated 482 -> 554, reaching goals 337 -> 409; 72 newly translated, 72 newly reaching, no function lost. "The addr operation" is now the first reason of 67 functions (was 165). Gate `2026-11-28-addr-c2`: run 2457/0, san 2457/0 findings 0, callgrind 3.8006G (unchanged). A fresh Sonnet adversarial review (about 120 probes) found no unsound proof introduced by rule 2; its three low findings are in `PARKED.md` (cast to a larger pointee, pointer field inside a struct, contract declared after the call).

**A call's pointer result as one allocation (callres plan R1, 2026-11-28, `~/cp/cr1` against `~/cp/arg1`, same 199 files, commit 7565892).** Translated 554 -> 604 (+50), reaching goals 409 -> 457; 51 newly translated, 49 newly reaching, no translated or reaching function lost (the parse reads `newline` and `r_token` as missing: a stderr line, `src/ppout.c:201:13: error: conflicting types for 'on_exit'`, lands inside one summary line per run, cutting `printer_token` to `r_token` in `arg1` and the `newline` summary in `cr1`; `newline` translated in both, so the true figures are about 605 translated and 458 reaching, and nothing was lost). Proved goals are counted apart because decision a1 gives a returned pointer no length, so each dereference of one reports "not proved": over translated functions, deduped by function name (`~/cp/an2.py` parse), goals 1180 -> 1377, proved 869 -> 996 (+127), not proved 311 -> 381 (+70). A second dereference of the same result on one path reads "proved" only because the first, unproved one is assumed on the rest of the path (`check` pushes every owed goal as a hypothesis), so part of the proved delta is conditional. "Reaching" therefore overstates the proof gain; the proved delta is the figure to cite. First blockers now: non-integer pointers 545, a field of a pointer that is not a parameter plus an index 389, globals and functions 375. Gate `2026-11-28-callres-r1`: run 2457/0, san 2457/0 findings 0, callgrind 3.8006G (unchanged).

**Rerun after the macro witness numbering (2026-11-28, `~/cp/cr2` against `~/cp/cr1`, commit 925ac32).** Translated 604 -> 605, reaching 457 -> 458: the only change is `newline`, which the earlier parse had dropped (above); nothing else moved, so the true figures for the callres change are 605 and 458.

**Pointer nullness (null plan N2 and N3, 2026-11-29, `~/cp/cr10` against `~/cp/cr2`, same 199 files, 3673 unique functions, commits 74f543f and 371afb5, gate run `2026-11-29-null-n4-gate`, corpus run `2026-11-29-null-n4`).** Translated 605 -> 667 (+62), reaching goals 458 -> 512 (+54), proved goals 997 -> 1120, fully proved functions 245 -> 262; no function lost translation, reach, a proved goal or full proof. Identical to the prototype (`~/cp/cr9`). Gate: run 2616/0, san 2616/0 findings 0, globals 34 allowed, verify 2/1/0 differ, callgrind 3.8004G. Banner entry 1 already says a struct-pointer parameter points to at least one element, so `if (!s)` on one is a dead branch and `if (!s) return s->x;` owes nothing.

The 16 newly translated functions that null-test a pointer field (a later run checks that all stay translated and reaching where listed; the tested expression is in brackets):
- With a call, all reaching a goal: `c_decls_at` (src/lsp/features.c, `!r->cidx`), `checker_finish` (src/c/check.c, `c->opt.dump`), `cindex_free` (src/c/csymidx.c, `ix->core`), `cinit_reset` (src/c/cinit.c, alias `ci = c->ci`), `csum_decl` (src/c/csum.c, `!c->cs`), `flush_` (src/json.c, `w->sb`), `flush_all` (src/c/cinit.c, `L->ps`), `mark_used` (src/analysis/include.c, `m->file`), `sink_flush` (src/ppout.c, `o->fp`), `rel` (src/c/cidxrec.c, `d->root`).
- Without a call, reaching: `cur_active` (src/pp.c, `!pp->cond`), `guard_note_activity` (src/pp.c, alias `fr = pp->inc`), `csx_skip` (src/c/csymidx.c, alias `b = c->sx`, tests `b->vout`).
- Without a call, no goal: `cindex_bytes` (src/c/csymidx.c, `ix->core ? :`), `tu_before` (src/lsp/project.c, `!!a->overlay`), `sym_score` (src/lsp/features.c, `s->f ?`).

None of the 16 has another blocker. Every proved goal among them is callee validity or a repeat read; none rests on nullness, so the gain is translation and reach. Two reads of one pointer field are unrelated Bools (PARKED.md, precision row).

## Calls and fields plan closed (T10, 2026-12-07)

**Run `2026-12-07-t10-measure`; base: the plan's base commit 5abf6cf, `~/aitems/t10/base`; new: HEAD 57f9786 with the memo off, `~/aitems/t10/new`; 204 files of `~/g2r2/files.txt`, 3735 unique functions; scripts `t10meas.sh` and `t10an.py` copied into the run folder).** Translated 69 -> 1058, reaching a goal 21 -> 872, fully proved 6 -> 332; deduped goals 47 -> 4213 (proved 23 -> 2947, sat 23 -> 1265, unknown 0 -> 1, solver error 1 -> 0); goal rows, not deduped: proved 103 -> 6905, sat 23 -> 6084. No function lost translation, reach, a proved goal or full proof. The base figure equals the plan's x1 baseline (69). These figures are the cumulative state of `--prove` since the plan's base, not this plan's yield: they include the plans built since (local objects, string literals, interior addresses, call results, nullness, pointer locals and paths, assigned integer parameters); the plan's own step is the CP section (69 -> 316). First refusals of the 2677 still refused, top five: the pointer X to a non-integer 550, a field of a pointer that is not a parameter plus an index 395, the global, static or function X 379, a call without a prototype or with a variable argument list 199, a field that is not one of the pointer's integer arrays 191 (the full list is in the run's `out.log`).

## After `T **` loads and write-only pointer stores (pointee c1, 2026-12-10)

Translated 1070 -> 1166, reaching a goal 880 -> 966, fully proved 337 -> 346, nothing lost (204 files, tag v0.36.0). Figures, base and scripts: `docs/PROVE_POINTEE_C1_PLAN.md`, "Built".

## After reading back a stored call result (read-back plan, 2026-12-11)

Translated 1166 -> 1170, reaching a goal 966 -> 969, proved goals 3177 -> 3186, nothing lost (204 files). Figures, base and scripts: `docs/PROVE_READBACK_PLAN.md`, "Built".

## After postfix increments of fields and elements, and `(&v)->f = call()` (t1, 2026-12-11)

Translated 1170 -> 1207, reaching a goal 969 -> 1004, fully proved 346 -> 349, proved goals 3186 -> 3299 of 4844, nothing lost (204 files; run `2026-12-11-t1-corpus`, base `~/g2r4/out/t1`, new `~/g2r4/out/t1r`, the tree with the sibling-store fix, same figures). The postfix rule alone gives +35 / +33 / +3 / +104; the holder spelling +2 / +2 / 0 / +9. Why the survey's 18 functions were refused: `PARKED.md`, the row on re-binding a pointer field.

## Refusal surveys at v0.38.0 (b1 b2 b3, 2026-12-11; read-only, no code; corpus `~/g2r4/out/t1r`)

Each survey was recomputed by a second agent; the figures below are the corrected ones. Report lines count a header function once per
includer: the 204 reports hold 6126 prover refusal lines for 2653 refused definitions (3879 definitions in all). Scripts and probes:
`~/g2r4/rv/b1`, `b2`, `b3` (each with a `verify` folder).

**"the intrin operation"**: 940 lines, 9 definitions. Six are the `src/thread.h` atomics (156 includers each); the others are
`simd_ctz`, `bidi_lit` (`__builtin_expect`) and `h_calloc` (`__builtin_mul_overflow`). 16 more definitions hold an intrinsic behind an
earlier refusal. Treating an intrinsic as a call with no contract would translate 7 of the 9 (783 lines) with no goal owed;
`atomic_load_ptr` then stops at "a call with a pointer result" and `h_calloc` at a variadic call and `&n`. The refusal is the
default case of `ev` (`prove_vc.c`). Candidate, not built: an intrinsic is a call whose callee is its `BI_ROWS` row (name,
noreturn bit, optional contract), with `expect` an identity. An atomic read must be fresh per read (`diag.c` loads one
location twice in a loop).

**"a switch, computed goto or open block"**: 365 lines, 135 definitions, every one a `TK_SWTCH` terminator (no computed goto and
no open block in the corpus); 4 header functions give 234 of the lines. Raised by `succs` in `prove_run.c`, the only prover file
that reads a terminator. An emulation that rewrote each switch as a chain of branches translates 66 of the 135 (290 of the 365
lines); the other 69 stop at reasons that are not control flow (variadic calls 20, struct-copy initialisers 10, two-allocation
pointers 9). Real fallthrough is in 3 definitions, a switch in a loop in 24, no declaration is skipped by a case label. Candidate,
not built: a terminator is a value plus guarded edges (`v == c_i`, the default the conjunction of the negations), with `succs`
returning a variable number of edges; every edge must push a guard (`merge` refuses a join with nothing between the paths).
`nobind` stays in force for a body with case labels, and costs proofs in loops (a pointer local read under an invariant goes
unproved once the function has a label).

**"a field of a pointer that is not a parameter plus an index"**: 914 definitions carry it (476 as the first reason, 285 as the
only one). Largest cause: the address of an inline struct member used as a base, `(&p->vec)->len` (458 definitions, 377 of them
`vec_*` macro bodies); folding `deref(addr(E))` to `E` frees about 288, a view offset on bindings about 337. Then: a
pointer-field load through a pointer local that the scan has not yet resolved (two-phase order, about 171, and `make_path` is
never retried), a `void *` parameter used through a cast to a struct pointer (about 119), globals and static tables (about 63),
by-value struct parameters (14). All five leave about 128 of the 914. A rewrite of the `vec_*` calls to value form translated 66
of 353 member-address-only definitions; 202 moved to the next refusal (63 of them "a field that is not one of the pointer's
integer arrays", a struct stored by value into an element).

**`nobind` per declaration (d3, 2026-12-12; upper bound by prototype, reverted)**: a tree with `nobind` never set (every
initialised pointer local bound, unsound) leaves every corpus count at HEAD unchanged (`~/g2r4/out/d3u` against `out/t1r`; nine
refusal texts differ) and passes all 186 goldens. Over the switch-emulated sources of the b2 survey (`~/g2r4/rv/b2/base3`) it adds 2
translated functions and 20 proved goals of 26 new ones (`out/d3sw_cereal-s1` against `out/d3sw_d3t`). So a per-declaration rule
(bind unless a label, `case` or `default` lies in the declaration's scope after it) is worth nothing before a switch lift and at
most that after it. No golden pins the rule: `{ if (k) goto L; { int *p = a; L: return p[2]; } }` is proved by the prototype and
not by HEAD (`~/g2r4/rv/d3/skip.c`).

**Member-address options measured (c2, 2026-12-12; prototypes in WSL scratch, nothing built in the repo; `~/g2r4/rv/c2`)**.
Columns: translated, reaching, fully proved, proved goals, against v0.38.0 plus b5 (1207, 1004, 349, 3299; `out/t1r`). The fold
landed 2026-12-12 (`tests/prove/addr_fold.c`): the corpus is now 1280 translated, 1074 reaching, 351 fully proved, 3527 of 5241
goals (`out/g1`, byte-identical to the prototype's `out/c2f`).

| Prototype | Delta | Lost | Goldens |
|---|---|---|---|
| Fold: `deref(addr(E))` is `E` in `field_chain` (2 lines, `fold.diff`, `out/c2f`) | +73, +70, +2, +228 | none | 186 of 186 |
| Window: a child allocation per member whose address is taken, no storage of its own, every (allocation, offset) key resolved to the parent; parent element 0 only; `opaque_arg` kept (`c2a/window.diff`, 132 added lines, `out/c2a_a`) | +85, +81, +6, +265 | none | 3 change by design (`addr_refuse`, `field_refuse`, `obj_refuse`) |
| Window with `opaque_arg` deleted (`out/c2a_b`) | +71 translated | 12 functions: 6 pass `&p[i].m`, 6 the address of a union, opaque or flexible member | 7 change, 2 regress (`addr_arg` elem, `call_cast_struct` flexible_field) |

A second agent reran every figure and found no false proof in 301 new probes (the author's 75 found one in the author's own first
version: two windows over nested members passed the argument alias check). The 1207 functions HEAD translates keep byte-identical
goal lists under the window. Census of the 3809 address-of-member sites (1333 definitions): 2374 are call arguments (the existing
`opaque_arg` path), 753 the fold shape, 439 array decay, 107 a local initialiser, 9 a return; 107 sites index the base with a
symbol, none with a non-zero constant, none is a union member or bit-field. Beyond the fold a window can free at most 40
definitions and an offset carried in the value at most 54 (not prototyped); freed functions most often stop next at "a field that is
not one of the pointer's integer arrays" (66: a struct stored by value, `vec_push`). Reports: session scratch only; the diffs,
probes and tables are under `~/g2r4/rv/c2/{c2a,c2v,c2c,c2s,c2k}`.

**"a field that is not one of the pointer's integer arrays" (g3 survey, 2026-12-12; read-only, prototypes in WSL scratch
`~/g2r4/rv/e1/g3s`, recomputed in `g3v`; corpus `out/g1`)**: 100 definitions (99 names) are refused with it, 98 as the only
reason. 96 are a struct stored by value (a whole-record `store` whose value is a `load` of a struct: no field node, so
`scan_fields` makes no array and `farr_of` finds none): the value is a local struct in 63, `*q` or `q[i]` in 13, `p->member =
*q` in 6, a call result or compound literal in 6; 46 of the records hold a pointer member. The other 4 are a floating-field load
and a load of a pointer element. The same construct is refused under four other texts where an integer at offset 0 is read
elsewhere ("a struct copy", "a struct or array by value", "a dereference or view of a struct allocation", an initialiser
element: 58 first reasons). Plan (2026-12-13), built 2026-12-14 (section "After a record stored by value is split" below):
`docs/PROVE_STRUCT_COPY_PLAN.md`. The prototypes' figures in the table that follows are superseded by that section.

| Prototype (not built in the repo) | Delta: translated, reaching, fully proved, proved goals | Frees of the 100 | Goldens of 188 |
|---|---|---|---|
| P1 leaf-wise copy, integer-only records (276 lines, `g3s1.diff`) | +27, +27, +2, +134 | 23 | 181 (7 change by design) |
| P2 = P1 plus a pointer member as a stale cell (350 lines) | +34, +34, +2, +138 | 29 | 180 |
| P3 = P2 with the copied values fresh | identical to P2 | | |

Nothing is lost in any of them, and no function translated at HEAD changes its goal list. The copy reads every source leaf before
it writes any, so `a[i] = a[j]` is exact. The recomputation found one false proof in P1 and P2: the copy checked `volatile` and
`_Atomic` on the target and on each leaf, not on the source lvalue (`*d = *v; *e = *v; d->x == e->x` proved); three lines fix it
(`~/g2r4/g3v1`). After that, 179 probes and 6000 random programs checked against gcc gave no false proof. P3 equal to P2 says no
corpus verdict rests on a copied value; only user postconditions do. Freed functions stop next at "a call with a pointer result"
(19), a compound-literal or call-result source (8), and by-value parameters, which need an allocation for the value. Candidate
for pointer members beyond the stale cell, not built: a cell holds which path allocation its pointer names, so a copy carries it.

**Windows (built 2026-12-12, `docs/PROVE_WINDOW_PLAN.md`; e1 of the member-address options above)**

Prototype: WSL tree `~/g2r4/e1p`, cumulative diffs `~/g2r4/rv/e1/e1p/stage0..4.diff` against HEAD 19cc01e. The design as reviewed,
with every cut applied, is the tree `~/g2r4/planrev3_build_fin` (+297/-103 lines in `src/`).
Columns: translated, reaching, fully proved, proved goals, goals.

| Tree | Corpus | Goldens of 188 |
|---|---|---|
| HEAD (`out/g1`) | 1280, 1074, 351, 3527, 5241 | 188 |
| Member windows (commit 3920b49; equals `stage1.diff`) | 1302, 1096, 356, 3652, 5426 | 184 |
| Every member, calls, the fold deleted (commit fdeeb02; equals `planrev3_build_fin`) | 1302, 1095, 355, 3711, 5486 | 180 |

No function HEAD translates is lost, and no function's proved-goal count falls except `acc_kind` at the second commit: its two goals ("valid
pointer for strcmp" on element 0 of a struct parameter, which is assumed) are no longer owed, so it leaves the reaching and
fully-proved counts. About 1760 probe functions over four review rounds found one false proof, the prototype's call check
(W7, section 12 of `docs/PROVE_OBLIGATIONS_DESIGN.md`). (A probe the reviewers flagged, `p[i]` proved under `requires i < $len(p)` for an `int i`, is true in C: a negative `i`
converts to a value no object's length reaches, so the `requires` excludes it; checked 2026-12-12.) Rejected cut: no value-only window for an array (3 functions HEAD translates are lost: `aset_written`, `aset_opt_args`,
`state_pick`).

As built the repo's reports are byte-identical to those trees' (`out/i1t1` against `out/e1p_s1`, `out/i1t2` against `out/h1wc`); the goldens are 189 of 189 with the 8 changed files regenerated and `addr_window.c` new.

## After a record stored by value is split (struct-copy plan T1 to T3, built 2026-12-14, `docs/PROVE_STRUCT_COPY_PLAN.md`; corpus `~/g2r4/out/x_t1`, `x_t2`, `x_t3fix`, re-measured 2026-12-14)

Columns: translated, reaching, fully proved, proved goals, goals (`~/g2r4/scripts/g4an.py`, 3777 functions deduped by name). No row loses a
function or changes the goal list of one above it.

| Tree | Corpus |
|---|---|
| HEAD before the plan (59ef53d^) | 1302, 1095, 355, 3711, 5486 |
| After T1, unplaced nodes overwritten (8c3bb32) | 1306, 1099, 355, 3728, 5518 |
| After T2, the split (7f0fa25) | 1335, 1127, 356, 3892, 5801 |
| After T3, a call result as the source (a0012da) | 1360, 1152, 375, 4189, 6116 |

First refusals are counted as in the surveys above: the first reason of the `unsupported:` line, one function per name (`fr.py` over the
report files). The struct-copy texts, and the two that follow them, at each tree:

| First refusal | after T1 | after T2 | after T3 |
|---|---|---|---|
| a field that is not one of the pointer's integer arrays | 97 | 10 | 7 |
| a call, store or read through a pointer in an initializer element that is not an integer | 44 | 35 | 1 |
| a struct or array by value | 13 | 17 | 32 |
| a struct copy | 1 | 2 | 2 |
| a dereference or view of a struct allocation | 5 | 3 | 4 |
| a call with a pointer result | 114 | 132 | 132 |
| a call of a function without a prototype or with a variable argument list | 242 | 245 | 255 |

As first refusals, "a field that is not one of the pointer's integer arrays" falls from 97 to 7 and the initialiser-element refusal from
44 to 1; the functions stop next at other rows ("a struct or array by value" rises from 13 to 32 as functions reach it, with a
pointer result, a variadic call). The plan's next-refusal figures (`memset`/`memcpy` of a record 130, a call result 104, by value 17,
compound literal 16, pointer leaf 15) came from a source classification on a prototype between T2 and T3, not from refusal text;
the re-measure on the built tree (x_t3fix), by the shapes probed on 2026-12-14:
- `memcpy` or `memset` on a record (the libc call, `&t` as its first argument): "a call with a pointer result", 132 first refusals
  after T3 (132 after T2, 114 after T1; the figure also holds every other call that returns a pointer, so it bounds the record
  case from above; the plan's 130 is not reproduced). The `__builtin_` forms stop at "the intrin operation" (9).
- a call result of record type: translates (T3); no refusal of its own remains. The plan's 104 is therefore not a refusal count
  any more, and no text carries it: the initialiser-element refusal that held such sources is 1 after T3 (35 after T2).
- by value (a struct parameter or return): "a struct or array by value" 32 after T3 (17 after T2, the plan's 17), and "the object s
  of a type outside the subset" for a parameter.
- a compound-literal source: "a field of something but a dereferenced pointer parameter", 6 first refusals (146 anywhere), a
  shape of its own that the split does not read.
- a record with a pointer leaf copied to a local: "a pointer read after the function may have re-pointed it" (44 first refusals
  after T3, 40 after T2); "a pointer put into a local object by its initializer" is 15 (25 after T2).
Counts of the last two are first refusals of any cause, not only of copies. Scripts and probes:
`%LOCALAPPDATA%\claude-runs\cereal\2026-12-13-struct-copy-protos`; the counter is `t4/fr.py` in that folder.

## After objects that may alias share one memory (classes plan, built 2026-12-15, `docs/PROVE_ALIAS_CLASSES_PLAN.md`; corpus `~/g2r4/out/x_cls` against `x_s2`)

| Build | translated, reaching, fully proved, proved goals, goals |
|---|---|
| Before (c6a4758) | 1360, 1152, 375, 4189, 6116 |
| After classes, call rule and banner (6075702) | 1360, 1152, 375, 4213, 6161 |

3777 functions in both. 91 verdict lines change: 46 new "unsequenced access" goals (two accesses whose slots the solver must
now tell apart), 43 count lines, and 2 goals lost in one function, `srcmgr_add_linemap` (under contracts alone `realloc`'s
result may be the object `f->nlinemap` is read from). No corpus call to a contract callee has two pointer arguments, so the
call rule (section 14, A7) changes nothing here. Runs: `2026-12-15-alias-classes-corpus-suite`,
`2026-12-15-alias-banner-corpus-suite`. Against the plan's candidate tree the verdict lines are identical; 9 files differ in
witness values only (the slot and base variables are now made on first use, which changes the model z3 returns).

## After a loop starts from what reaches it (loop-entry plan, built 2026-12-17, `docs/PROVE_LOOP_ENTRY_PLAN.md`; corpus `~/g2r4/out/le_t1` against `~/g2r4/out/le_base`, the 43043e7 build)

| Build | functions, translated, reaching, fully proved, proved goals, goals |
|---|---|
| Before (43043e7) | 3777, 1372, 1164, 377, 4235, 6217 |
| After (T1) | 3777, 1372, 1164, 377, 4318, 6217 |

83 goals gained and none lost by (location, label); no function becomes fully proved (the gains are in functions with other open
goals). No back-edge refusal ("a loop changes a cell the loop scan missed") and no region-order refusal anywhere in the corpus. The
gains are facts from before a loop now reaching its body: an early-return guard, a field array no call in the loop touches, a fresh
store before the loop keeping its length (e.g. `lsp_document_symbols` bounds read `r->snap`). Run `2026-12-17-loop-entry-verify`,
which also ran `tests/fuzz_loop.py` seeds 1-40 and `tests/fuzz_alias.py` seeds 1-8: no false proof.

## After variadic and unprototyped calls are ordinary calls (d1, built 2026-12-18; corpus `~/g2r4/x/d1/out_a`, `out_b`, `out_c` against `~/g2r4/out/le_t1`)

| Build | functions, translated, reaching, fully proved, proved goals, goals |
|---|---|
| Before (le_t1) | 3777, 1372, 1164, 377, 4318, 6217 |
| Refusal deleted in `prove_call` | 3777, 1533, 1314, 421, 5752, 8043 |
| Also a pointer result gets its allocation (`prove_scan.c` `call_result`) | 3777, 1577, 1358, 426, 6385, 8861 |

Every per-file verdict line of le_t1 is still present and unchanged (`join` shows as lost only through g4an's bare-name dedupe).
A variadic pointer result behaves as a prototyped one: a fresh allocation of unknown length. Soundness evidence: 19 `_bad`
functions of `tests/prove/variadic.c` fail under gcc with a conforming `va_arg` callee; about 275 attack probes, a metamorphic
sweep of 115 prototype rewrites and two gcc-oracle generators (gen2, gen3: 3213 fully proved functions, none crashing) found no
false proof (`docs/probes/variadic_d1`); `tests/fuzz_loop.py` seeds 1-30 and `tests/fuzz_alias.py` seeds 1-24: no false proof (neither
generates a variadic call). Leftovers: PARKED "Variadic calls: what is left after d1".
