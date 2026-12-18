<!-- agent report, verify:parked-triggers, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/sv_z at the time -->

VERIFICATION of the PROVE PARKED SWEEP (v0.39.0, dde5028). Read-only on the checkout. No git run. No processes left. My WSL dir is ~/g2r4/x/sv_z/pkv.

VERDICT: the recommendation survives. The headline numbers reproduce exactly. I found no false proof from the variadic prototype. Two small errors in the report are listed below.

CLAIMS CHECKED
- Variadic prototype numbers: CONFIRMED. I rebuilt nothing and reran the prototype binary (~/g2r4/x/sv_z/pk/t2/cereal) on the full corpus into ~/g2r4/x/sv_z/pkv/o2. Run time was 75 s.
  - g4an gives base (3777,1372,1164,377,4318,6217) and new (3777,1533,1314,421,5752,8043).
  - Deltas are +161 translated, +150 reaching, +44 fully proved, +1434 proved goals, +1826 goals.
  - The only "lost" function is `join`, a name collision: the dedupe-by-name script reports it, and the per-file summary diff below shows no loss.
  - `not proved (unknown)` is 18 lines in both runs.
  - The new run's per-function summary lines match the report's out_v run (the sorted verdict-line diff was empty).
  - Every baseline "name: N proved, M not proved, K unsupported" summary line is still present, unchanged, in the new run. So no function that already translated changed its verdict.
- Prototype diff: CONFIRMED. t/ vs t2/ differs only by deleting prove_call.c lines 98-99 (`if (t->width) return unsup(...)`).
- What else `t->width` guards, which the report left unchecked:
  - tast.c:2401 and tast_int.h:54 define `width` on a call node as "callee is variadic or unprototyped".
  - prove_scan.c:294 (scan_nodes) still skips allocating a result for a pointer-returning call with `width`. A variadic call with a pointer result therefore stays refused ("a call with a pointer result" or "the pointer local"; probe v4.c p1).
  - The other `->width` uses in prove*.c are bit-field uses (prove_scan.c:30, 34, 65; prove_state.c:479), not calls.
- Soundness probes on the prototype (~/g2r4/x/sv_z/pkv/p/v1.c to v4.c). None gave a false proof. Where a result differs from the baseline, the prototype matches the equivalent non-variadic call.
  - v1 w1, w3 and w4: a variadic callee given a pointer parameter or `&s->a`. `ensures return == 0` on `p[0]-b` is "not proved (sat)", the same as the non-variadic w1n. The callee's possible writes are modelled.
  - v1 w2: a local array passed to a variadic call. "not proved (sat)", the same as w2n.
  - v1 w5: double and struct-by-value arguments are refused ("type outside the subset").
  - v1 w6 and w7: a variadic result is a fresh value, and `ensures return >= 0` is "not proved".
  - v2 c1 to c5: a variadic callee with a contract. `vf(3)` uses the contract (c1 proved), and `vf(3,9)` and `vg(1,2,3)` are refused ("arguments do not match the contract's parameters"). The requires of `vg(0)` is correctly "not proved (sat)". Extra variadic arguments never reach a contract. c1 is "proved" even though `vf` itself is unsupported (va operation). This is the existing modular contract-trust design, not a new hole.
  - v3: unprototyped declarations with a conflicting definition are rejected by the front end. A call through a prototyped definition does not set `width`, so it was not affected.
  - v4 p2 to p4: `100/r` with an unknown variadic result is "not proved (sat)" on the divisor. A `double` argument is refused.
  - Not covered: no fuzz_loop or fuzz_alias run and no gcc oracle. A real change still needs those.
- Only-reason and first-reason counts: CONFIRMED within ±3. I recounted from le_t1, deduped by function name (2426 unique unsupported functions, as the report says).
  - Variadic or no prototype: 201 only / 261 first (report 198 / 257).
  - Address of an integer local or parameter (`the addr operation`): 113 / 140 (report 112 / 139).
  - Pointer result: 92 / 136 (report 90 /).
  - Pointer field of an indexed element: 46 / 64 (report 45 / 63).
  - Pointer comparison: 23 / 24, exact.
  - Ptrdiff: 10 / 20, exact.
  - Complit load: 10 / 10, exact.
  - Assigned pointer parameter (`a comparison or pointer used as a value`): 23 / 28, exact.
  - Switch, computed goto or open block: 157, exact.
  - The ±3 gaps are probably names with more than one unsupported line. This is not material.
- Memo (row 328): CONFIRMED. ~/.cache/cereal/prove-memo holds 34291 entries, 159 MB by `du`, 58 MiB apparent (report said 60.6 MB). The "about 100 MB" trigger is met only by on-disk size.
- Row 317 text: CONFIRMED. Its trigger reads "the literal plan landing (then variadic calls), or a corpus function whose only refusal is a variadic call". Both halves are met. PROVE_LITERAL_PLAN.md is `status: done`. The status column still says "parked (literals: planned)", which is stale.
- Row 332 stale part: CONFIRMED. bdd_count, px_cond, key_ws, text_name, lexer_seek and c_keyed now translate. sym_apply is still refused (`the addr operation`). map_put, options_snapshot, tast_psym and htab_insert are still refused, and is_sys is still "assigned two allocations".
- Row 360: label_attrs now translates, 11 proved and 4 not, as the report says. io_pclose and io_fclose are absent from le_t1, so the report's "inferred stale case names" is right.
- Broken evidence paths: CONFIRMED.
  - ~/cp/cr_arr is missing.
  - ~/g2r4/rv/e1/final is missing.
  - ~/g2r4/r5/call/probes/reach.c has moved to truth/reach.c.
  - prove_vc.c:325 is now the `x->atens` "pointer field named by a callee's ensures" refusal, not the marker-0 merge.
  - These all exist: ~/g2r4/r3, x/e1/vp.c, x/nf/gdiff.txt, x/o1keep/l1.
- PROVE_POINTEE_PLAN.md is still `status: draft`: CONFIRMED.
- Other row claims: CONFIRMED.
  - UNIT_HEIGHT_MAX = 256 is at tast.c:2852.
  - hash.h:13 still has the `-Wunknown-pragmas` pragma.
  - frontend.c:247 holds `diag_merge_from`.
  - `valid_int_goal` is at prove_smt.c:739, and `valid_int` has drifted to `ps_valid_int` (PARKED row 361 cites `valid_int`).
  - No `held for` or `blocked on` appears in any `--prove` row. The only "planned" is row 317's status.

WRONG
- "87 `--prove` table rows (lines 316-398)". Lines 316-398 contain 80 table rows (83 lines in the range), not 87. This changes no conclusion.
- Memo apparent size: 58 MiB, not 60.6 MB. Trivial.

UNCHECKED (same gaps as the report)
- Whether the functions behind rows 341, 346 and 350 translate once their one refusal is removed. The report's "108 of 112 bodies pass `&name`" and "88 of 90 call mem*" heuristics were not re-derived. Only the only-reason counts were.
- Rows 325, 369, 377, 391 (re-measurement) and the workload-dependent triggers of rows 329, 330, 335, 388 and 394.
- The report's remaining per-row "still parked" claims that rest on probe files a1 to a9 and b1 to b2. I spot-checked rows 14, 17 (a few functions), 328, 332, 360 and 393 against the code and outputs, not every row.

MISSING CASES AND CAVEATS
- The variadic gain is measured only on this corpus, and every goal added is a new proved or sat verdict. The 8238 to 8651 rise in `not proved (sat)` lines shows many new goals are unproved, so "+1434 proved goals" is not "+1434 safe". It is still a clean gain: nothing was lost and no old verdict moved.
- The `printf("%n", ...)` pointer-write case is covered by the same havoc as w1 and w3. I did not test `%n` itself.
- The recommended order stands: 1 variadic, 2 address of an integer local, 3 memset/memcpy of a record, 4 indexed pointer field and assigned pointer parameter, 5 memo eviction. Counts do not change the ranking. The only-reason counts for rows 346 (46) and 349 (23) are exact.

FILES in ~/g2r4/x/sv_z/pkv
- p/v1.c, v2.c, v3.c, v4.c: the soundness probes. Run them with ../../pk/t2/cereal (prototype) or ../../pk/t/cereal (baseline), with PATH=$HOME/tools/z3/usr/bin and CEREAL_PROVE_MEMO= set.
- o2/: fresh corpus output of the prototype. Compare with `python3 -P ~/g2r4/scripts/g4an.py ~/g2r4/out/le_t1 ~/g2r4/x/sv_z/pkv/o2 </dev/null`.
