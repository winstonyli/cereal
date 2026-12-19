<!-- agent report, e5 chk, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/e at the time -->

HEADLINE: e5's headline numbers and the soundness claims hold up. One claim is wrong: the 83 vs 93 "gap" is a counting artifact, not an open question. I also found two gaps in the evidence and one design point that was missed.

CONFIRMED (re-derived, measured)
- Corpus tuple: g4an.py on out_c vs e5/out reproduces base (3777,1577,1358,426,6385,8861), new (3777,1670,1441,439,7498,10260), delta (0,93,83,13,1113,1399). All LOST lists are empty, nothing is missing from the new output, and 93 newly translated / 83 newly reaching are as reported.
- The "a switch, computed goto" refusal count in the new output is 0.
- No new refusal pairs: every (file, function) refusal in the new output was already refused in the baseline.
- I read the diff against ~/cereal-s1. prove_run.c is +37/-13 (870 -> 894 lines) and prove_scan.c is +2. It matches the described design:
  - `succs` fills a vector.
  - The new TK_SWTCH arm evaluates the value once and calls seq_end.
  - Each case edge gets a copy of the state plus `v == c_i`, with c_i masked to the value's width.
  - The default takes the original state plus the conjunction of the negated equalities.
  - `nobind` is set when any block is a switch.
  - TK_IJMP and TK_NONE still refuse.
- Goldens: I rebuilt a binary from e5's tree (make reported it up to date; its cereal is md5-identical to e5's) and ran every .expected file. 207 of 209 match, and the two diffs are `loop_entry_adv` and `ptrlocal_refuse`, as reported.
- fuzz_loop: I reran seeds 3 and 7 (150 functions each). Both gave FALSE PROOFS [], base false proofs 0, gained 0. That is consistent with their claim that the fuzzer generates no switches.
- swfuzz.py: I reran seeds 1 and 2 with 80 bodies each. Both gave FALSE PROOFS [] and 146/160 and 136/160 true specs proved, identical to their numbers.
- Process check: e5's two goldens, one nothing-running check (no leftover processes from me).

WRONG, with the right values
1. "163 functions refuse for a switch" counts unique names. The real unit is 393 (file, function) pairs, because headers are inlined into many TUs. The tuple is deduped by name (g4an takes the best copy), so 163 is the right basis for the delta, but the report never says so.
2. "Of the 163, 83 no longer refuse, 80 still refuse" is wrong. All 93 newly translated names are inside the 163 (the intersection is 93), so the right split is 93 translated and 70 still untranslated. The "83 vs 93 gap" has this cause: their tally counted a name as "still refusing" if any copy of it refuses, while g4an counts a name as translated if any copy translates. At pair level, 318 of the 393 pairs no longer refuse. The 80-name reason breakdown they gave is therefore over-counted. I did not recompute it.
3. The "157 at v0.39.0" vs 163 gap is also a unit question (names vs pairs, or the survey's different run), not "probably d1 vs the survey". I did not check which one the survey used.

GAPS IN THEIR EVIDENCE (measured)
- Teeth: swfuzz.py was never shown to catch a bug. I built a mutant that drops the default's negated-case hypothesis (`if (0 && none)`). swfuzz seeds 1, 2 and 3 on it gave false proofs on seeds 1 and 2 (g44_3, g69_3) and none on seed 3. So the oracle has teeth, but they are weak: one miss in three seeds, and the mutant also pushed "unsupported" from about 30 to 220-280 per seed. I did not find out why the mutant gets so many unsupported.
- Coverage: swfuzz only switches on `int` or `x & 7`, with no loops and no narrow, unsigned or long switch values. I ran a targeted file (my own, ~/g2r4/x/e/chk_e5/w2.c) covering:
  - unsigned char with case 255
  - signed char with case -1
  - unsigned with case -1
  - long with case 4294967296L
  - a switch inside a for loop

  Every false spec was "not proved", and the true specs for uc_ok and u_ok were proved, so the truncation of case values to the value's width is right in these cases. `lp_ok`, a switch in a loop, was a true spec (max 108 <= 109) that was not proved, which is incompleteness (no loop invariant), not unsoundness. The fuzz_loop "no switches" caveat means loops containing switches are only covered by my five hand cases.
- fuzz_loop seeds 1-10: they say they ran 1-10. I ran only 3 and 7 myself, so I did not re-derive the other eight.

MISSED OR OVERSTATED
- Size is not the whole story. They measured the prover diff only. A real build also needs updated .expected files, docs, PARKED and new tests, which they listed. A clean shape would also put the many-case guard in one place. A switch of N cases makes N state copies plus an N-term conjunction at the default. This was not tested at large N (not measured by me either).
- Unification, their own suggestion, is sound in principle. I confirmed `succs`, `find_loops` and `do_term` all special-case BR and now SWTCH separately, so a "(guard, target) edge list" would remove the BR arm. It is a design decision for the lead, not a measured result.
- One aliasing caveat they did not state: cases that share a target block call `arrive` twice with different hypotheses, and `arrive` is assumed to join them. This was not checked for loop back-edges beyond lp_ok/lp_bad passing.

Files: ~/g2r4/x/e/chk_e5/{tree,mut,w.c,w2.c,p.py,q.py,mf1-3,rf1-2,fz3,fz7}. I did not touch the checkout or ~/cereal-s1, and I ran no git.