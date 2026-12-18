<!-- agent report, wf_ec1af746-1b9 attack:u1, 2026-12-17; verbatim, paths are WSL ~/g2r4/x/sv_u at the time -->

VERDICT: sound as far as tested (u1 design A, tree a). I found no false proof, and their golden and corpus numbers reproduce.

My work is in ~/g2r4/x/sv_u/atk_u1/ (a, base and e copied from ~/g2r4/x/sv_u/u1; a was rebuilt with make -j4). Probe files: atk1.c to atk6.c plus out*_{base,a}.txt. Fuzz output: fz_21..40.txt and fa_9..16.txt. Corpus output: corp_a. Everything ran pinned to CPUs 0-5 at nice 10. I stopped my own fuzz_alias run (SIGSTOP/CONT) during the corpus run so it stayed within 6 busy threads. No processes of mine are left. The `atk_u2/fz.sh` still running belongs to another session and I did not touch it.

1. Probes
- I wrote about 85 new functions, none copied from theirs, and ran them on base and on a. That is roughly 55 _bad functions plus _ok counterparts.
- No _bad function came out fully proved on a. The single exception, c09_bad, is a mistake in my probe and not a prover bug. Its early `return` skips the division, so the function is correct, and base proves it identically.
- Each remaining not-proved goal was a real failure. Where I looked, z3 gave a concrete counterexample, for example a03_bad (n=16, m=3), a04_bad (n=1, k=-1) and d05_bad (n=6, m=1).
- Coverage by file:
  - atk1.c: break path that decrements the cell; loop-exit counter used as an array index; three-level nest where the middle loop decrements the outer cell; straight-line `k=k-k` between loops; a call by value (_ok); loops in both arms of an `if` with different invariants; goto skipping loop 1; disjunctive invariant; do-while exit value; two-cell equality invariant (bad and ok); counter and bound at exit equal (bad and ok); invariant about the old counter used after `i=i+1`; unsigned char wrap; `k--` in a for-update; conditional store; store through a statement expression; `continue` and `break` shapes; goto into two heads; carried invariant reused as a hypothesis for a third loop; irreducible entry.
  - atk2.c: struct fields via a pointer parameter; a store through `a+1` with `q[-1]`; store under an `if`; copy-then-decrement.
  - atk3.c: 16 store forms in loop 2 (store in a for condition, comma, `<<=`, `-=`, ternary, goto-out, inner `for(;;)`, short truncation, `>>`, do-while zeroing, a save and restore, and others).
  - atk4.c: `ensures` probes (return in loop 2, break exit value, inner-loop store, `return` inside the inner loop, unsigned wrap).
  - atk6.c: nested do-while and `for(;;)` loops that share one head block.
- Unsupported, so not tested: stores through `&k` or an alias pointer (a05, a06_bad), a `switch` (a07, c14), globals (b03, b06), `u->a->x` in a spec (a26), a goto into a loop (a31), and `$len` outside a spec (a33, my own mistake). In the e01-e03 shapes the front end rejects a goto-loop invariant: "'#pragma cereal invariant' must start a loop body". So invariants exist only on structured loops.
- Every gained proved goal I traced in a _bad function was a legitimate outer "invariant preserved" goal: a03, a13, a21 and b07 gain one each, with the divisor still sat. The extra proved goals in d05/d06 are goals in region 0 and in the loop bodies; the failing ensures goal stays not proved.
- Non-vacuity: their mutant m1 (~/g2r4/x/sv_u/u1/m1/cereal, global unguarded invariants) fully proves two of my probes: a30_bad (5 proved, 0 not proved) and c09_bad. For c09_bad that is expected, since it is correct. So the probes do bite on an unsound variant.
- Reading the code I found no new hole in design A. Hypotheses are pushed after the entry goal is added, so the entry goal never assumes its own invariant. merge's shared-prefix test is by term identity at the same index. A one-sided push leaves an empty residual, which still hits the "join of paths with nothing between them" refusal. `cell_fresh` names carry the region number.

2. Fuzzers (tree a, BASE=base binary, N=150)
- fuzz_loop seeds 21-40: all 20 ran to exit 0 with `FALSE PROOFS: []`, and base false proofs were 0 in every seed.
- Gained sites per seed (seed:count): 21:0 22:29 23:47 24:45 25:41 26:0 27:37 28:27 29:38 30:43 31:0 32:30 33:33 34:42 35:37 36:0 37:32 38:32 39:46 40:39.
- The gotos shape (seeds 21, 26, 31, 36) gains 0, as their report said.
- fuzz_alias seeds 9-16 (40 bodies each): all exit 0, `FALSE PROOFS: []`.
  - Funcs and proved per seed: 9: 570/59, 10: 568/63, 11: 579/62, 12: 703/65, 13: 568/63, 14: 456/53, 15: 680/81, 16: 642/84.
  - fuzz_alias exercises loops little, so it adds little evidence for this change.

3. Their numbers
- Goldens (206 tests/prove, tree a):
  - Exactly 4 .diff files: fill2_nomax, fill2_nosize, loop_entry and loop_entry_adv. My diff bodies are identical to theirs (headers differ only by path and time).
  - The gains are in loop_entry.c nest_ok and in loop_entry_adv.c ne5_ok, sb4_ok and sb5_ok. Each goes from not proved (sat, n=0 or n=3) to proved.
  - I did not diff fill2_nomax and fill2_nosize by hand. Their report says only `with ...` lines differ, and my diff bodies match theirs.
  - The base tree passes all 206 goldens with 0 diffs.
- Corpus (corp.sh on a, compared with le_t1):
  - cmpf.py reports regressions 0 and gains 0.
  - `diff -rq` against le_t1 is empty, so the output is byte-identical.
  - tuple.py gives (3777, 1372, 1164, 377, 4318, 6217), the same as theirs. The wall time was 93 s, with machine load of about 7 beforehand from other sessions.

4. Caveats, none a soundness failure
- The probes and fuzzers cannot reach goto-loop invariants, because the front end only allows invariants on structured loops. The unsupported forms listed above are untested.
- Their own caveat stands: the carry changes no corpus goal. Its benefit shows only in the synthetic goldens and the fuzz gains.
- The existing leak that a later goal reads as proved under an unproved invariant is unchanged. I saw no probe where it turns a full proof into a false one. Whenever an entry or preserved goal fails, the function is not fully proved.
