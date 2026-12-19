# d1: variadic and unprototyped calls (2026-12-18)

Evidence for commit ec91d4c (`docs/PROVE_CORPUS.md`, "After variadic and unprototyped calls are ordinary calls").
Moved here from WSL `~/g2r4/x/d1`; binaries, corpus outputs and fuzz logs were left out (rerun to regenerate).

- `implement.md`, `attack.md`, `review.md`, `fix.md`: the workflow agents' reports, verbatim.
- `atk/`: attack probes `p1.c`-`p13.c` (base and new verdicts in `attack.md`), `fa.c` (the pre-existing K&R contract case, PARKED "Real K&R definitions"), the metamorphic sweep `variants.py`, and the gcc-oracle generators `gen2.py`, `gen3.py` with their run scripts.
- `orc/oracle.c`: the gcc oracle harness that `#include`s `tests/prove/variadic.c` and defines `va_arg` callees, showing each `_bad` function's open goal is violable.
