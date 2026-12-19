<!-- agent report, d1 fix, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/d1 at the time -->

d1 FIX round report. The checkout is uncommitted and I ran no git. Every finding is addressed, and the rerun is clean. Everything below is measured unless marked inferred.

PER FINDING
- Review 1 (important, false claim "no unprototyped callee has a usable contract"): fixed.
  - The code was already sound. Only the stated reason was wrong. An `int f()` definition takes a contract, has no parameters, and only the zero-argument call passes the `k->psym.len != na` check.
  - I reworded the comment in src/c/prove_call.c:127 and the PARKED.md row (~line 317). Both now say the count check is the only guard against `f(1)`, and that relaxing it needs a default-promotion check.
  - I fixed the two comments in tests/prove/variadic.c: the header, and the one before h3 in item 30.
  - New goldens, item 33 in tests/prove/variadic.c, for `int f0() { #pragma cereal ensures return == 3 ... }`:
    - f0: 1 proved.
    - f0_ok, `10/(f0()-3+1)`: proved.
    - f0_bad, `10/(f0()-3)`: not proved (sat).
    - f0_arg_refused, `f0(1)`: unsupported, "a call whose arguments do not match the contract's parameters".
  - There was no failing-first probe, because the code was already right. The goldens pin the guard.
- Review 2 (minor, variadic.c header says "_ok: every goal is proved"): fixed. The header now says ptr_result_ok has no goal and only checks that the call and its pointer result are not refused. I left int_arg_ok alone, because its goal is sound and only independent of the call. I did not change unseq_bad. It is undefined behaviour with no oracle run, and the previous reports already say so.
- Review 3 (fuzzers do not generate variadic calls): not fixed. Extending fuzz_loop and fuzz_alias is a separate generator change. The soundness evidence for variadic calls is still the gcc oracle (19 `_bad` functions), the attack probes, and the gen2/gen3 oracle fuzzers from the attack round. It is a candidate follow-up.
- Attack findings: there were no d1 false proofs. Two pre-existing false proofs are not touched, since base gives the same result:
  - A K&R definition behind a contract trusts the contract.
  - Names in the returns-twice list are matched by name only. `mysetjmp`, `__builtin_setjmp` and `swapcontext` are not in the list.
  - Neither is in PARKED as far as I checked. I did not add a row, so the lead decides.
- Attack imprecisions (a call forgets every memory object, contracts with loads in specs, `__builtin_*` intrinsics): all conservative, not changed.

RERUN (binary = ~/cereal-s1/cereal after the edits, copied to ~/g2r4/x/d1/cereal_c)
- make test: "2781 passed, 0 failed". The count is unchanged because variadic.c is one test file. All goldens pass, including the regenerated variadic.expected, which has 4 new functions and shifted line numbers.
- Corpus (204 files): tuple (3777,1577,1358,426,6385,8861), against baseline (3777,1372,1164,377,4318,6217).
  - `diff -rq` of the output against out_b (the d1 binary before this round) is empty, so the output is byte-identical.
  - Per-file check: every per-file "N proved, M not proved, K unsupported" summary line in le_t1 is still present and unchanged. 0 lost, including `join`, which g4an's bare-name dedupe flags.
- fuzz_loop seeds 1-10 (150 funcs each, BASE=cereal_base): `FALSE PROOFS: []` for all 10.
- fuzz_alias seeds 1-8 (40 each): `FALSE PROOFS: []` for all 8.

DIFF STAT (hand count, this round only)
- tests/prove/variadic.c: +21 lines (item 33) and a rewritten header comment (+1 line net).
- tests/prove/variadic.expected: regenerated, 4 new function blocks, line numbers shifted by 1.
- src/c/prove_call.c: one comment line reworded.
- PARKED.md: one sentence in the variadic row reworded.
- No code behaviour changed.

FILES (all under C:\Users\Winston Li\Documents\GitHub\cereal)
- src\c\prove_call.c
- PARKED.md
- tests\prove\variadic.c
- tests\prove\variadic.expected
- The earlier d1 files (prove_scan.c, call_refuse, lit_refuse, struct_call goldens, docs\PROVE_OBLIGATIONS_DESIGN.md) are unchanged this round.

WSL work: ~/g2r4/x/d1 now also holds cereal_c, out_c, mt2.log, cor2.sh and cor2.log, fz2.sh and fz2.log, and fw2/. I ran no `ulimit -v`, never ran c1g.sh or g4run.sh, and no processes are left (pgrep showed none).

DEVIATIONS
- I ran `python3 - 2>/dev/null </dev/null; true` on the Windows side by mistake, to no purpose. Its stdin was /dev/null and it exited at once.
- My first `nohup setsid` make test launch died when the wsl call returned, so there was no log. I relaunched with a short `sleep 3` before returning, and waited on the .done file.
- My first corpus run lacked the z3 PATH. It gave a bogus tuple of (3777,223,0,0,0,0), which I discarded and reran with the env set.
- The `sleep 3` calls were launch-settling only. All real waits were condition loops with deadlines.