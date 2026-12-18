# Resurvey of the open `--prove` items at v0.39.0 (2026-12-18)

Three read-only surveys, each checked by an adversarial verifier, against the v0.39.0 corpus (`~/g2r4/out/le_t1`, 204 files). Moved here from WSL `~/g2r4/x/sv_z`; the source tree copies, binaries and corpus outputs were left out (rerun to regenerate).

- `a1/`: frames for loops that store a varying index (PARKED "Frames for loops that store a varying index"). `report.md`, `verify.md`; `probe_frame.diff`, `probe_run.diff` the unsound upper-bound probe (modes in `zp*.sh`), `zlog_m4.txt` the 63 declined sites with their reason, `tuples.txt` the corpus tuples, `p/q2.c` the spec probes, `v/fp.c` the verifier's false-proof probes.
- `n2/`: the pointer-cell cursor and the stale read of a named allocation (PARKED "A stale pointer cell reads as a new object"). `report.md`, `verify.md`; `diff/pa.patch` (cursor keeps the cell, unsound), `diff/pb.patch` (named stale read allowed, unsound: `pr/p2.c` `f` is its false proof), `trace.txt` and `cls.py` the refusal classification, `scanp.out` the assigned-pointer-parameter scan.
- `pk/`: a sweep of every `--prove` PARKED row (trigger met, premise stale, evidence broken). `report.md`; `refus.py` the only-reason and first-reason refusal histogram, `ev.py` the evidence-path check, `cls2.py` the body classifier, `p/` probes; `runv.sh` the variadic prototype run (deleting the `t->width` refusal in `prove_call.c`).
- `pkv/`: the sweep's verification (`verify.md`), with the variadic soundness probes `p/v1.c`..`v4.c`.

The reports are verbatim agent output. These are throwaway scripts: paths are WSL-specific and not maintained.
