<!-- agent report, e5 rep, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/e at the time -->

HEADLINE: a branch-chain emulation of `switch` in --prove is a small, clean change (+37/-13 lines in prove_run.c, +2 in prove_scan.c) and it is sound on everything I ran. Corpus tuple (functions, translated, reaching, fully proved, proved goals, goals) goes from (3777,1577,1358,426,6385,8861) to (3777,1670,1441,439,7498,10260). Delta = (0, +93, +83, +13, +1113, +1399). No verdict was lost, there were no false proofs, and 2 goldens changed as expected.

1. RECOUNT (measured, ~/g2r4/x/d1/out_c)
- 163 unique function names refuse with "a switch, computed goto or open block". That is every noted line carrying the switch reason, and none carries a second reason. The PARKED row says 157 at v0.39.0. The gap is probably d1 vs the survey's run (inference, not checked).
- The count is really "first and only reason", because find_loops refuses the whole function before any other reason is noted. The true only-reason count cannot be read off the output.

2. HOW --prove REFUSES IT, AND THE IR (read from code)
- IR: `CBlk` has `term == TK_SWTCH`, `val` (the switch value node), `cases[]` as (value `v`, target block `to`), and `a` (the default block, or the exit block if there is none). Case-to-case fallthrough is already plain jmp edges in the lowered graph. The IR has no compare-and-branch form, so I built the equalities in the prover.
- `succs()` in prove_run.c handled only JMP, BR and RET. Every other terminator hit `unsup("a switch, computed goto or open block")`. `find_loops` calls `succs` for every block first, so one switch refuses the whole function. `do_term` had the same default arm.
- TK_IJMP (computed goto) and TK_NONE (open block) still refuse with the same message.

3. THE BUILD (my tree: ~/g2r4/x/e/e5/tree, binary tree/cereal)
- `succs` now pushes into a vector, so a switch has many successors. For TK_SWTCH it pushes each case target, then the default. `find_loops` uses it for both its check pass and its edge list.
- New `TK_SWTCH` arm in `do_term`:
  - It evaluates `val` once and calls `seq_end`.
  - For each case it copies the state, pushes the hypothesis `v == c_i` (the case value truncated to the value's width) and calls `arrive` on the case target.
  - The original state takes the default, with the conjunction of the negated equalities pushed.
  - Fallthrough and a default in the middle need nothing extra, because the IR already encodes them as edges.
- prove_scan.c: `nobind` is now also set when any block is TK_SWTCH. A case jump can skip a declaration, so a bound pointer local would be read unset (the old comment says the same). This is needed for soundness; the `tests/prove/ptrlocal_refuse.c` case_skip function exercises it.
- Size: prove_run.c +37/-13, prove_scan.c +2, no new files (measured with diff against ~/cereal-s1).

4. CORPUS (measured; out dir ~/g2r4/x/e/e5/out, compared with ~/g2r4/scripts/g4an.py)
- LOST translated, reaching, proved-goal count and fully proved: all empty. Nothing is missing from the new output.
- 93 functions newly translated and 83 newly reaching.
- Of the 163 former switch-refused functions, 83 no longer refuse. 80 still refuse for the next reason:
    - the addr operation: 16
    - a pointer assigned two allocations: 14
    - a field of a pointer that is not a parameter plus an index: 10
    - the address of a local: 8
    - the intrin operation: 7
    - the value of a void or record-typed call: 5
    - a struct or array by value: 4
    - a call with a pointer result: 2
- The 83 vs 93 gap is not explained; g4an's translated count may include functions that did not refuse at the switch before. Not investigated.
- The "a switch, computed goto" refusal is now 0 in the corpus, so no computed gotos appear there.
- Exit codes are identical to baseline (19 exit=0, 185 exit=1, no timeouts).
- Per-function wall time was not compared. The run took roughly the usual ~95 s.

5. SOUNDNESS CHECKS (measured)
- tests/prove goldens: 207 of 209 with an `.expected` file match. The 2 diffs are expected, because both goldens pinned the old refusal:
    - `loop_entry_adv`, functions sw1_bad and sw2_ok. sw1_bad is now "not proved" (divisor), which is correct: case 1 sets k = 0 inside a loop, so the next iteration divides by zero. sw2_ok is proved, also correct.
    - `ptrlocal_refuse`, function case_skip. It is now "not proved" for bounds read a (no requires on `$len(a)`, and the case-1 read of an unset `q`). The expected files need updating if this is built for real.
- tests/fuzz_loop.py seeds 1-10, 150 functions each, BASE=~/cereal-s1/cereal: FALSE PROOFS [] on every seed, base false proofs 0. This fuzzer generates no switches (gained 0 on every seed), so it only shows that nothing else regressed.
- Switch-specific differential fuzz, written by me (~/g2r4/x/e/e5/swfuzz.py, a throwaway):
    - It makes random switches with fallthrough, a default in any position, returns inside cases, and `x` or `x & 7` as the switch value.
    - gcc computes the true min and max of the return value over x in [-4,12]. For each function the prover is given 4 specs: `return <= max` and `return >= min`, which must be proved, and `return <= max-1` and `return >= min+1`, which must not be.
    - Seeds 1-5, 80 bodies each (320 functions per seed): FALSE PROOFS [] on all five. True specs proved: 146, 136, 144, 136, 146 of 160 per seed.
    - The unsupported functions are the front end's "case label form" refusal, not the prover. I only looked at seed 2's output and did not confirm which case labels cause it, so the cause is an inference.
- Spot tests: a true bound proves (0 <= r <= 15), a false bound is "not proved", and a wrong equality through fallthrough is "not proved".

6. CLEAN SHAPE OR HACK?
- Mostly clean. The IR already makes a switch "a value plus guarded edges", and fallthrough is already plain edges. The prover only needed a terminator that fans out, one hypothesis per edge, and the successor list to stop assuming two targets. No state, merge or loop code changed.
- Worth fixing before building it for real:
    - Compute each hypothesis once and share it between the case edge and the default's conjunction. My version is already single-pass.
    - A switch with many cases makes N state copies and a default hypothesis that is an AND of N negations. A 100+ case switch could be slow or hit solver limits. I did not test that, and the corpus only shows it is fine at the sizes it contains. A cheaper form would use the case values as a set (for example a range split) instead of N equalities, but that is a design decision for you.
    - `nobind` should be derived from "any switch" explicitly in one place, as I did, with the stale comment ("a switch is refused by the prover") updated.
    - Update PARKED.md and docs/PROVE_CORPUS.md (the "Candidate, not built" paragraph; it said 66 of 135 definitions translated at v0.38.0), and the two goldens.
    - Add switch tests under tests/prove, with the swfuzz.py oracle idea as a fuzz shape in tests/fuzz_loop.py.
- Design that would be clean: make "terminator = value + list of (guard, target) edges" the one successor representation in the prover (`succs`, `do_term` and `find_loops` all read it). Then TK_BR becomes the two-edge case (c, not c) and TK_SWTCH the N+1-edge case, with one `arrive` loop. This deletes the BR special case rather than adding a second one. I did not do that unification; mine adds a parallel arm.

DEVIATIONS / NOTES
- My first corpus launch (nohup in one `wsl` call) never ran, so I relaunched from a script file. The tuple above is from the second launch, which completed (204 files).
- At the end, 3 `z3 -in -smt2` processes (started 15:37) were running on pts/3. They are not mine: all my jobs had finished by then, and I did not touch them.
- Files I left: ~/g2r4/x/e/e5/{tree,out,gold,fz,sw1..sw5,only.py,cmpsw.py,swfuzz.py,runc.sh,t1-3.c,patch.py}. I did not edit the checkout or ~/cereal-s1, and I ran no git.