<!-- agent report, survey:parked-triggers, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/sv_z at the time -->

PROVE PARKED SWEEP at v0.39.0 (dde5028). Read-only on the Windows checkout. PARKED.md was not changed and git was not run. WSL work dir: ~/g2r4/x/sv_z/pk. No processes of mine are left running.

HEADLINES (all measured unless marked inferred)
- PARKED.md has 87 `--prove` table rows (lines 316-398, plus rows at 391-398 that carry no `--prove` header). I checked each row's evidence paths, cited identifiers, cited line numbers and cited goldens. 4 rows have broken evidence, 2 have stale line cites, and most others are still valid.
- All 208 goldens in tests/prove/*.c match my v0.39.0 build (`gold.sh`, 0 diffs). So every premise that is pinned by a golden still holds. Only a few rows have a stale premise; no row's refusal has been silently fixed.
- First-refusal histogram from ~/g2r4/out/le_t1 (2426 unsupported functions) shows many "first refusal of N or more functions" triggers are met. The biggest finding is the variadic row.
- Throwaway prototype for the variadic row: deleting the `if (t->width) return unsup(...)` refusal at src/c/prove_call.c:98 gives, against the le_t1 baseline, translated 1372 -> 1533 (+161), reaching 1164 -> 1314 (+150), fully proved 377 -> 421 (+44), proved goals 4318 -> 5752 (+1434), goals 6217 -> 8043. Functions lost: none (the one "join" in the lost list is a name collision of two functions; the g4an tuple script dedupes by name). `not proved (unknown)` stays at 18 lines in both runs. Soundness of the prototype is NOT checked: no fuzz, no gcc oracle, and I did not look into what `t->width` also guards.

TABLE (row; status; verdict; one-line evidence). "only-reason" means the function's whole unsupported line is that one reason, counted in le_t1.
1. `?:`/pointer `||` value, spec `?:` (316); parked; premise stale + trigger met. Literals are built (probe a1.c: `s[1]` on a literal translates). A pointer `?:` now refuses "a pointer that is assigned two allocations", not "a register of a type outside the subset". The row's trigger "string literals built" has fired. Spec `?:` is still refused (a8.c `sq`: "the cond operation").
2. String literals + variadic (317); status "parked (literals: planned)"; trigger met + premise stale. docs/PROVE_LITERAL_PLAN.md is `status: done`. Variadic or no-prototype call is only-reason for 198 functions and first reason for 257 (largest only-reason bucket after globals).
3. Pointer locals beyond P1 (318); parked; trigger plausibly met (inferred). The trigger is "the pointer local is the first reason of 150 or more functions". Pointer-local first reasons are 93 + 15, and 86 more are "assigned two allocations". It is borderline, and unmeasured whether those functions otherwise translate.
4. Spec value beyond 64 bits (319); still parked (golden spec_mul_big holds).
5. Bitwise in spec (320), Int image for `& | ^` (321), shifts (322), division (323); still parked. a8.c reproduces "a bitwise operator in a spec", "the operator <<" and "the operator /". The golden tests pass.
6. Inlining of callees (324); decided against, still so. No inlining code exists. Trigger unmeasured.
7. Frame clause on contracts (325); decided against (s1, 2026-12-17), still so. Fresh, so not re-measured. Evidence: `~/g2r4/x/nf/gdiff.txt` and `~/g2r4/x/o1keep/l1` exist. The row's `r6.c` is a probe file name, not a repo file.
8. Sidecar contracts (326); still parked. src/hash.h:13 still has the `-Wunknown-pragmas` pragma.
9. `m61_mul` ensures (327); still parked. `check --prove src/hash.h` gives `m61_mul: 0 proved, 1 not proved (unknown)` at hash.h:122 in 15 s (the row says about 24 s; minor drift).
10. Memo eviction (328); trigger met. ~/.cache/cereal/prove-memo (the default dir, in my WSL) holds 34291 entries, 159 MB on disk (du), 60.6 MB apparent. The trigger is "passes about 100 MB". It is met by du and not by apparent size. The corpus-run figure in the row is 1150 entries, so this dir is 30 times that. z3 is still 4.13.3.
11. Memo single-flight (329); decided against, still so (unmeasured).
12. Unsat-core hint cache (330); still parked (unmeasured).
13. Local objects beyond L1 (331); partly stale. Its L2 trigger is contradicted by row 391's m1 survey (0 corpus change). Probes a5.c z0 and z1 stay "not proved (sat)". The globals/statics item in this row is the largest refusal bucket (435 first reasons, 168 only-reason) and has no trigger of its own.
14. Re-binding a pointer field after a write (332); premise stale in part. Functions the row names as refused now translate: bdd_count, px_cond, key_ws, text_name, lexer_seek, sym_apply no (still refused), c_keyed. This follows from n1. Still refused: map_put, options_snapshot, tast_psym, htab_insert. "a pointer read after the function may have re-pointed it" is only-reason for 15 and first reason for 27 functions. The row's "Left" paragraph (read-back of lexer_seek, px_cond, text_name) is stale.
15. Callee ensures naming a pointer-field path (333); still parked. Golden path_call holds.
16. Spec naming depth-2 path (334); still parked. Golden path_chain holds.
17. libc prelude and strlen (335); still parked. src/prove_libc.h still does not exist (the row says so). Trigger unmeasured.
18. `$len(p+k) == $len(p)-k` (336); still parked. b2.c gives "not proved (unknown)".
19. Unmodelled struct fields (337); still parked. Golden field_refuse holds.
20. Record by value inside an expression (338); still parked. a3.c `ex` still refuses "a field that is not one of the pointer's integer arrays". Trigger (10 or more first refusals) unmeasured.
21. Pointer-store rule for record pointer leaves (339); still parked. Evidence under %LOCALAPPDATA%\claude-runs\cereal\2026-12-13-struct-copy-protos exists.
22. Compound literal as copy source (340); trigger met. "a load of a complit" is only-reason for 10 functions, and all 10 bodies contain a `){` compound literal. Also first-refusal "a field of something but a dereferenced pointer parameter" 6. `cl` in a3.c still refuses.
23. memset/memcpy of a record (341); trigger likely met (inferred). "a call with a pointer result" is only-reason for 90 functions. 88 of those bodies call mem(cpy|set|move), and 71 of them with a `sizeof` argument. I did not check that each call is the only blocker. `__builtin_` forms still give "the intrin operation" (a3.c).
24. Record with array member in a copy (342); still parked. Golden struct_copy holds.
25. Comma inside address of split copy (343); still parked, 0 instances (inferred).
26. fuzz_alias gap for empty record (344); still parked. The cited pins are in struct_copy.c (unchanged).
27. Register load in split copy (345); still parked.
28. Pointer-field load through indexed element or cast (346); trigger met. "a pointer field of an indexed element" is only-reason for 45 functions (first reason 63).
29. `&p->f` cast/step (347); still parked.
30. Load through pointer in spec (348); still parked. Golden leftover_refuse holds.
31. Assigned pointer parameter (349); trigger met, marginal. "a comparison or pointer used as a value" is only-reason for 23 functions (first reason 28), and 17 of 23 bodies match a cursor `++` or `+=` (heuristic). Probe a2.c `pinc` still refuses.
32. Address of integer local/param (350); trigger met strongly. "the addr operation" is only-reason for 112 functions (first reason 139), and 108 of 112 bodies pass `&name` as an argument (heuristic). Probe a2.c `ploc` still refuses. The row's threshold is 20.
33. Deferred spec diagnostic order (351); still parked. frontend.c:247 still holds `diag_merge_from`. parse.c lines 3397, 3403 and 3679 still hold the cited constructs, but they no longer pin "decided at" (drift is possible).
34. Array members still refused (352); evidence broken. `~/cp/cr_arr` does not exist. Row is otherwise unchanged (goldens hold).
35. Contract declared after the call (353); still parked.
36. One memory at two integer widths (354); evidence broken (minor). reach.c moved from `~/g2r4/r5/call/probes/` to `~/g2r4/r5/call/truth/reach.c`. Other cited paths exist (`~/g2r4/r4/fin/probes`, `~/g2r4/y/5`).
37. Pointer cells keyed by record and offset (355); still parked. `~/g2r4/r3` exists.
38. `void **` over a `T *` member (356); still parked. `~/g2r4/x/e1/vp.c` exists.
39. Local that a call returned (357) and callee says new object (358); decided by 12-15, still parked. `~/g2r4/y/3` and `y/4` exist.
40. Counterexample search through free-root stores (359); still parked. `~/g2r4/r4/fin/cost/CF_16_16.c` still ends "not proved (unknown)", total 54 s here under another session's load (row says 31 to 43 s; consistent with slower machine).
41. Stale pointer cell (360); still parked, row current. Probe b1.c (`jp->p++; *jp->p`) translates and does not prove, as the row says.
42. Int tier tree image (361); still parked. The row cites `valid_int`; the code has `valid_int_goal` (prove_smt.c:739) and `ps_valid_int`, so the name has drifted. prove_walk.c exists.
43. Literal byte values and returning a literal (362); still parked. a1.c `lret` still refuses "the address of a local".
44. Pointer field wrapped in struct passed to call (363); still parked.
45. Window leftovers (364); evidence broken. `~/g2r4/rv/e1/final/p1.c..p5.c` is missing (the whole `rv/e1` dir is gone).
46. Upcast to first member (365), call result compound assign (366), void-result call (367), `char *` view (368); still parked.
47. Nullness across reads of a field (369); decided against 12-17. Probe a7.c `rt` still unproved, as the row says.
48. Pointee model g2 (370); still parked. The "Left" list overlaps rows 332 and 360.
49. Ordering pointers (371); trigger partly met. "a pointer comparison" is only-reason for 23 functions (first reason 24). The row also wants "a stated model for adjacency", which does not exist. a4.c `ord` refuses.
50. Nullness in specs and counterexamples (372); still parked. `get` in a9.c still refuses "$len of something but a pointer parameter".
51. Renewed instances for offset entries (373); still parked. label_attrs now translates (see the row's own p1). Same family as rows 360 and 378.
52. Trailing-bytes remainder (374), `$len(return)` null (375), witness names entry length (376); still parked. a9.c confirms 375.
53. Stale aliases of a re-pointed allocation (377); decided against, but re-measurable. The 0-gain measure predates n1. htab_insert and is_sys are still refused.
54. Positional test for fresh store (378), call that re-points a field (379); still parked / decided against.
55. returns_twice under another name (380); still parked. Code comment prove_call.c:61-62 and cattr.c (no entry) still match. a9.c `usej` is accepted as an ordinary call.
56. Parameter entry/final value (381); still parked. a8.c `so`: "not proved (sat)".
57. Wild split-operand access (382) and poison ignores path condition (383); still parked.
58. Struct-valued statement expression (384) and jump out of statement expression (385); still parked. 11 functions first-refuse "a register of a type outside the subset".
59. `&p->m - p` ptrdiff (386); trigger met + premise stale. "the ptrdiff operation" is now only-reason for 10 functions and first reason for 20 (9 of the 10 are `a - b` pointer subtractions). The row says no corpus function is affected and cites a scratch dir `~/aitems/a1/`, which was deleted (the row says so).
60. Checking wrapper owes validity (387); still parked. `~/aitems/e3out/` deleted (the row says so). io_pclose and io_fclose no longer appear in le_t1 (not the same corpus listing; inferred stale case names).
61. Ancestor walk per call (388); still parked, trigger (profile over 20%) unmeasured.
62. Writes behind noreturn (389); still parked.
63. Local object call-forget and `= {0}` (391); decided against 12-17; a5.c still unproved. Overlaps row 331 (see note).
64. Lazy havoc arrays (393); still parked, but the cite `prove_vc.c:325` has drifted: that line is now the `x->atens` refusal code, not the marker-0 merge. Scratch `~/aitems/k1/cg.out` deleted (the row says so).
65. Recursion depth (394); still parked. tast.c:2852 still has `UNIT_HEIGHT_MAX = 256`.
66. Field overlap through pointer cells (396); decided (x1), still true. a6.c `al1`: "not proved (sat)" on the divisor.
67. Frames for varying-index stores (397); still parked, fresh. docs/probes/loop_entry/u2/report.md exists.
68. One channel for assumptions (398); still parked, fresh. Goldens copy_int, idx_stride_s0 and slot_loop all exist.
(Rows not individually listed above are the ones I grouped, e.g. 366-368; none of them is `held for`/`blocked on`. Section header "slice 4a leftovers (2026-11-15)" is dated but harmless.)

"HELD FOR / BLOCKED ON" CHECK: no `--prove` row uses those words. The only status carrying a promise is row 317, "literals: planned", and that is stale because the literal plan is done.

TOP 5 TO ACT ON (ranked)
1. Row 317 variadic/no-prototype calls. 198 only-reason functions and a +161 translated / +44 fully proved prototype with nothing lost. This is the largest measured gain on the list. The premise is also stale (literals are built). Before acting: check what `t->width` guards beyond variadic, and run fuzz_loop, fuzz_alias and a gcc oracle on a real change.
2. Row 350 address of an integer local or parameter. 112 only-reason functions (threshold 20). Candidate design is already written in the row (a one-element allocation, havocked by calls it is passed to).
3. Row 341 memset/memcpy of a record. 88 of 90 only-reason "pointer result" functions call mem*; 71 pass a sizeof. Needs the "prelude row" the row describes. The count of functions that otherwise translate is not measured.
4. Row 346 pointer field of an indexed element (45 only-reason) and row 349 assigned pointer parameter (23 only-reason). Both triggers met. Row 349 is the cheaper one (the design is stated in the row: an offset slot starting at 0, as G1a does for locals).
5. Row 328 memo eviction. The trigger fires by du on the default memo dir (159 MB on disk, 34291 files, none written in 2 days), and the fix is small.
Not a PARKED row but worth one: "a switch, computed goto or open block" is only-reason for 157 functions and has no PARKED row. docs/PROVE_CORPUS.md lines 146-152 says "Candidate, not built" (an emulation as a branch chain translated 66 of 135 at the time). Globals/statics (435 first reason, 168 only-reason) is also not a row, only a clause in row 331.

ROW-CLEANUP SUGGESTIONS (docs only; I changed nothing)
- Rows 316, 317, 332 carry stale text (see table). Row 331's L2 half duplicates row 391, and rows 360, 373 and 378 overlap on stale cells; per "one home per fact", collapse to links.
- docs/PROVE_POINTEE_PLAN.md still has front matter `status: draft`, though PARKED cites it as evidence. All other cited PROVE_*_PLAN files I checked are `done`.
- Broken evidence paths: `~/cp/cr_arr` (352), `~/g2r4/rv/e1/final/p*.c` (364), `~/g2r4/r5/call/probes/reach.c` (354, moved to `truth/`), `prove_vc.c:325` (393). Rows 386, 387 and 393 cite `~/aitems/*`, which the rows themselves say are deleted.

WHAT I DID NOT CHECK
- Rows whose triggers need "otherwise translates" or "only remaining refusal" after removing the cited refusal: I used only-reason counts, which are not the same. The variadic row is the only one with a prototype run.
- Soundness of the variadic prototype (no fuzz, no gcc oracle).
- Re-measurement of the decided-against rows 325, 391, 369 (they are one day old) and 377 (it predates n1 and might change).
- Rows 329, 330, 335, 388, 394 triggers (workload or profile numbers).
- Row 394's crash depths (10500 levels etc.), row 351's exact parse.c lines, and whether the heuristic body matches (regex on function bodies, run on le_t1 refusal listing against `~/cereal-s1` sources) are reliable; they were not hand-read.
- le_t1 is the baseline (verdict lines identical to HEAD per the task text), so histogram counts are v0.39.0 verdicts, not a fresh corpus run, except the prototype run out_v.
- The later fuzzers (fuzz_loop, fuzz_alias) were not run.

KEY FILES IN WSL (~/g2r4/x/sv_z/pk)
- t/cereal: v0.39.0 binary (built here from rsync of ~/cereal-s1; `make` rebuilt it once; it prints no version). t2/cereal: prototype binary (t2/src/c/prove_call.c with lines 98-99 deleted; never copy into the checkout).
- out_v/: corpus output of the prototype (204 files). Compare: `python3 -P ~/g2r4/scripts/g4an.py ~/g2r4/out/le_t1 ~/g2r4/x/sv_z/pk/out_v </dev/null`.
- gold.sh, gold.log, gold/*.out: golden run (208 ok, 0 DIFF).
- p/a1.c..a9.c, p/b1.c, p/b2.c: probes (literals/`?:`, ptr param inc and address-of-local, record copy shapes, ptrdiff and ordering, local objects, field overlap, nullness retest, spec operators, returns_twice and `$len(return)`, cursor, `$len(p+k)`). Run: `bash /mnt/c/Users/WINSTO~1/AppData/Local/Temp/rp.sh <files>` (set PATH for z3 and CEREAL_PROVE_MEMO= first).
- ev.py (evidence-path check, run with `python3 -P ev.py ~/g2r4/x/sv_z/pk/t </dev/null`), refus.py (first-refusal histogram, `python3 -P refus.py ~/g2r4/out/le_t1 80 </dev/null`), cls2.py (function-body classifier; `ONLY=1` for only-reason; args: reason-regex, body-regex, show-count).
- WSL note: a background job started from `wsl -e bash -c '... &'` dies when that call returns (the WSL VM restarted once, uptime 6 min); use `nohup setsid` as I did for gold.sh and runv.sh.
