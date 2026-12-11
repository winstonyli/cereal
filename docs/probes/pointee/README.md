# Pointee-model probes (2026-11-30)

Scripts behind the Evidence table in `docs/PROVE_POINTEE_PLAN.md`.

- `g2r2/`: the opaque-model and G1 spike measurements. `a14.py` produced the G1 and partition numbers; `patch*.py` rewrite a scratch copy of the tree (`~/cereal-s1` at d43a030) to bypass the pointee refusals; `cmp.py` compares corpus runs for lost functions; `files.txt` is the 204-file list. Pickles and per-variant corpus outputs (56 MB) were not kept; rerun to regenerate.
- `g2r3/`: round-3 soundness probes (`p1.c`..`p6.c`, `run.sh`) and the note-extraction helpers.
- `g2r4/`: the 2026-12-10 re-measurement on the built G1a (`g4patch*.py` patch a scratch copy `~/g2r4/v`; the binary reads `G4` as a letter set of lifted refusals; `g4run.sh`, `g4an.py`), with `summary.txt`, `census.txt` and `shapes_v1.txt`; patches 4 to 9 and `g4rb.py` are the c1 plan's read-back probe (`readback.txt`, `docs/PROVE_POINTEE_C1_PLAN.md`). The `g4*.py` analysis scripts read `~/proto-runs/cmp.py`.
- `j1/`: the length-as-state prototype for read-back (2026-12-10): `j1proto.patch` (version 2) applies to 0c61085, `j1t.c` is its probe file, `review1/` the plan reviewers' probes; corpus output `~/g2r4/out/j1` against `out/c1`. Result in `docs/PROVE_POINTEE_PLAN.md`, Evidence.

These are throwaway scripts: paths are WSL-specific and not maintained.
