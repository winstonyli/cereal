<!-- agent report, wf_f4b1dd22-0ff fix, 2026-12-17; verbatim, paths are WSL ~/g2r4/x/w1 at the time -->

Fix round done; nothing committed. All three important findings are fixed and every rerun is clean: goldens, `make test`, fuzz_loop 1-10 and the corpus. The only change is in the corpus witness lines, described below.

## Per finding

**F2 (important, the sibling-poisoned loop store): reproduced and fixed.**
- Probe: `x1_ok` (test 48 in `tests/prove/loop_frame.c`): `for (...) { int w[2] = { a[1] = 3, a[1] = 4 }; a[2] = w[0]; }`.
  - The pre-fix w1 binary refuses it with "a loop changes a cell the loop scan missed". Base proves it (3 proved).
  - Your five sibling-store probes did not trigger it. For a store, `seq_pois` fires only when a call or a TO_LOCAL initializer is a sibling, and a call in the loop already sets LS_HARD.
- Root cause: `frame_mem` gave a frame to a cell whose store `seq_pois` later replaces with a fresh variable, which no frame describes.
- Fix:
  - New `seq_poisons(x, n, c)` in `prove_pois.c`. `seq_pois` now calls it, so there is one predicate.
  - `frame_mem` returns 0 (whole-cell fresh) when any in-loop store to the cell is poisoned.
  - With the fix, `x1_ok` is "3 proved, 0 not proved". `loop_frame.expected` is regenerated and only gains the `x1_ok` lines.

**F1 (important, `inv_addr` duplicating `ev_store`'s target evaluation): fixed.**
- New shared `store_ptr(x, s, lv, &d, &off)` in `prove_vc.c`. It holds the DEREF/field split, `qual_why`, the non-pointer refusal and the struct-view (`rec`) refusal.
- `ev_store` and `inv_addr` both call it, and the `!rec` special case is gone from `inv_addr`.
- `field_base` is static again, so the export is reverted.
- No probe: this is a behaviour-neutral refactor, and the goldens and corpus cover it.

**Warm-up design finding (important, design): fixed as the reviewer suggested.**
- New `aroot_all(x)` in `prove_state.c` creates every allocation's slot and base for every class width. `region_start` calls it just before taking `wm`.
- Removed: the warm-up loop, the `(size_t)1 << 30` watermark, and `frame_mem`'s `h == NULL` mode. `h` is now always set.
- Goldens did not move; see the corpus note below for the witness-line changes.
- No new probe; existing frame tests cover it.

## Minor findings
- **F3:** fixed. `KEEP_TERM` and `KEEP_FRAME` are named in `prove_int.h`, the dead `h->fr &&` is gone, and the `HeadRef` comment is updated.
- **F4:** fixed; removed the unused `#include "c/prove_walk.h"` from `prove_run.c`.
- **F5:** listed, not fixed. `loop_nodes` is still computed twice per region and the `st[i] == LS_FRESH` predicate still appears three times.
- **F6:** listed, not fixed. `same_term` is still memo-less. It is applied only to addresses, which are a few nodes.
- **F7:** listed, not fixed. The plan needs an E7 paragraph, a `Searched:` line and the c4 negative result. `docs/PROVE_LOOP_ENTRY_PLAN.md` and `PARKED.md` carry another session's uncommitted edits, so I left them alone.
- **F8:** accepted. The changed witness-only 'with' line is in `al2_bad` (`loop_entry_adv.c:670`), not `al1_ok`.
- Also fixed:
  - `inv_addr` now saves and restores `pool`, `args`, `atens` and `inspec` instead of resetting them (reviewer check 2).
  - The stale "largest of the levels wins" comment on the LS_ enum now says the levels combine as bits.

## Numbers
- **Goldens:** all 208 match their `.expected` (`pg.sh` output is only "done").
- **`make test`:** 2780 passed, 0 failed.
- **fuzz_loop seeds 1-10** (150 functions each, BASE = HEAD binary): all exit 0, FALSE PROOFS empty on every seed, gained total 15.
- **Corpus** (flock held, wall about 95 s):
  - Verdict lines, with :line:col stripped, hash identically to `le_t1` and to the pre-fix w1 corpus.
  - Six files differ from `le_t1` in witness-only 'with' lines. Five of them also differ from the pre-fix w1 run (`cexpr_bi`, `cstmt_warn`, `csymidx`, `cwarn_expr`, `lsp_features`). The sixth, `check`, differs from `le_t1` but not from w1.
  - Inference: `aroot_all` shifted the variable numbering, which moves the witness values.

## Files
Under `C:\Users\Winston Li\Documents\GitHub\cereal`:
- `src\c\prove_frame.c`
- `src\c\prove_vc.c`
- `src\c\prove_pois.c`
- `src\c\prove_state.c`
- `src\c\prove_run.c`
- `src\c\prove_int.h`
- `tests\prove\loop_frame.c`
- `tests\prove\loop_frame.expected`

Scratch is in WSL `~/g2r4/x/w1`: `fx/` (the fixed tree), `fx.sh` (sync and build), `cereal_fx`, `co_fx`, `fzx`, `g_fx`. No processes are left running.
