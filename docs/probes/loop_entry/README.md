# Loop-entry probes (surveys u1 and u2, build w1; 2026-12-17)

Evidence behind E6 and E7 in `docs/PROVE_LOOP_ENTRY_PLAN.md` and three rows of `PARKED.md`. Moved here from WSL `~/g2r4/x/sv_u` and `~/g2r4/x/w1` on 2026-12-18; the source tree copies, binaries, corpus outputs, full golden runs (`*.d/`, `g*/`) and fuzz work directories (2.3 GB) were deleted, so rerun to regenerate.

- `u1/`: carrying a region's hypotheses (survey u1). `report.md` is the survey's report; `a.diff` is design A (built as E6), `b.diff`, `d.diff`, `n.diff` the rejected B, D6 and N6, `m1.diff` the unsound global-base mutant, `c.diff`, `e.diff` the report's variants C and E; `probes.c`, `probes2.c` (now `tests/prove/loop_carry.c`), `pr/` each variant's probe output.
- `atk_u1/`: the attack on u1's design A (`report.md`, probe files `atk*.c`, outputs, fuzz logs `fz_*.txt`, `fa_*.txt`).
- `u2/`: element stores in loops (survey u2). `report.md` is the survey's report, with designs A (read frame), C (disjointness query) and N1 (write-set frame, built as E7); `u2_frame.diff` the N1 prototype, `u2_cong.diff` the B' fact for `al1_ok` (parked); `p/` probes (now `tests/prove/loop_frame.c`).
- `atk_u2/`: the attack on N1 (`report.md`, `p/`, `gen.py`, a gcc-checked loop generator).
- `cut_report.md`: the deletion pass over u1 and u2.
- `w1/`: the E7 build. `report_implement.md`, `report_attack.md`, `report_review.md`, `report_fix.md` are its four agents' reports (the c4 cut and the guard mutants are in the first); `atk/p/`, `rev/p/`, `fx/p/` their probes and outputs; `mut_*.out` the both-layers-off mutant's goldens.

The reports are verbatim agent output: their paths name the WSL directories above as they were. These are throwaway scripts: paths are WSL-specific and not maintained.
