# Surveys e3-e7 (2026-12-18, after d1)

Read-only surveys and throwaway measurements against the d1 corpus (`~/g2r4/x/d1/out_c`, tuple (3777,1577,1358,426,6385,8861)),
each followed by an adversarial checker. `<item>/report.md` is the survey, `<item>/verify.md` the check; both verbatim. Prototype
trees and corpus outputs stayed in WSL `~/g2r4/x/e` (not kept). The findings are summarised on the PARKED rows they belong to.

- e3: the address of an integer local (PARKED "The address of an integer local or parameter").
- e4: one table of pointer entries (PARKED rows "An assigned pointer parameter" and "A stale pointer cell").
- e5: `switch` as a branch chain (PARKED "A `switch` in `--prove`").
- e6: `memset`/`memcpy` of a record (PARKED "`memset` and `memcpy` of a record").
- e7: memo eviction (PARKED "Eviction for the `--prove` failure memo").

Prototype source diffs against ec91d4c are kept beside each report (`*.diff`, unsound unless the report says otherwise), and
e5's switch oracle `swfuzz.py`.
