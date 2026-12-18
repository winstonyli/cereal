---
status: done
---

# `--prove`: a loop starts from what reaches it

Goal: a loop region starts from the states that reach its head and forgets only the cells its own body may change, so facts established before a loop (an early-return guard, a local set before it, a field array no call in the loop can touch) reach the loop body. Decision q1 (user, 2026-12-17): the reduced shape `t3` of spike o1. Spike, reviews and expected corpus figures: the PARKED row "Path facts before a loop" (deleted at close: `git show 957db07:PARKED.md`); the spike's diff and probes are in WSL `~/g2r4/x/o1keep` (`t3.diff`, `p/o1.c`, `rev.c`, `rev_s/`), and `lerev/r3.diff` there is the prototype that implemented this text (it keeps a `begun` array and env toggles the build drops), with its probes in `lerev/`.

Today every loop region starts from the function's entry terms (`prove_state.c` `st_init`): a cell keeps its entry term only if the function never stores it (`Cell.stored`, set by `mark()` in `prove_scan.c`; every field array when the body has a call, `Ctx.hascall`), path facts are dropped, and `stale_cells` (`prove_run.c`) makes stale each pointer cell stored before the head or in any loop.

## Rules

**E1, arrivals.** `arrive()` keeps each forward (non-back-edge) state reaching a loop head, after the head's "invariant holds on entry" goals, in `Ctx.arr[head]`, a list through `St.next` as `Ctx.pend` is.

**E2, region order.** Region 0 runs first; then, repeatedly, the queued region whose `Ctx.ref` is unset and whose head is placed first (`CBlk.pos`). `find_loops` refuses a loop with more than one entry, so a head is reached first by a forward edge from a block placed before it, in a region whose head is placed before it, which has run. Three checks fail closed if that ever breaks: a forward arrival at a head whose region has begun (`Ctx.ref[head]` set) refuses "a forward arrival after its region started"; a region with no arrival refuses "a loop head no forward arrival reached"; a back edge into a head with no `ref` refuses with E5's reason.

**E3, the start state.** `region_start(x, head)` copies each arrival, adds one fresh Bool hypothesis (a selector) to each copy when there are several, and joins them with `merge()`. Without selectors two arrivals from different regions may both have satisfiable path conditions (their variables are disjoint), and `merge`'s `ite` chain would always pick the first: a false proof. With them, each concrete arrival is the model with its own selector true and the others false.

**E4, what the loop forgets.** `loop_stores(x, head)` reads the nodes of the head's body blocks and gives each cell (`st_cells` order) one of kept < fresh < stale (the largest when several nodes touch it):
- fresh: the target of a store (`store_cell`, registers included), a declaration's slot and pointer slot (`TO_LOCAL`), a fresh store's `SK_LEN` slots, and every field array when the body has a call;
- stale: a pointer cell (`SK_CELL`) stored by a store that is not a fresh store (it may now name another allocation, which a fresh variable cannot say).

The start state gives a fresh cell a fresh variable (`cell_fresh`), a stale cell term 0, and a kept cell its merged value.

**E5, the back-edge check (the guard).** After `stale_carried` and the base (`requires`, b1, b2, the head's invariants, which may re-make a stale cell) are applied, the region's state is saved per head as `Ctx.ref[head]` with the cells to compare (E4's kept mask at that head; an outer loop's back edge is taken while an inner region runs). At every back edge into the head, every cell E4 kept whose saved value is non-zero must hold the same term (`PsT` identity), except an `SK_LEN` slot of a path allocation of a `cell_remakable` cell that is E4-stale or saved at 0 (a read of that cell re-makes the slot; until then it is unobservable). Otherwise the function refuses: "a loop changes a cell the loop scan missed" (a cell saved at 0 starts stale, so it needs no check). The check covers every write to `s->loc`/`s->mem` (`grep -n 's->loc\[\|s->mem\[\|obj_remake\|seq_pois\|seq_hide' src/c/prove_*.c`), so a writer E4 misses costs a refusal, never a false proof: E4 is a precision device.

**Deleted.** `Cell.stored`, `mark()`, `Ctx.hascall`, the spike's `Ctx.begun` (`Ctx.ref` set says it) and its write in `scan_syms`, the scan's marking branch, `st_init`'s region argument and stored branch (`st_init` is region 0 only; `cell_fresh` is factored out), and `stale_cells`. Its "stored before the head" clause rides in the arrival state (a non-fresh store leaves the cell 0, and `merge` keeps 0); its "in any loop body" clause is E4's stale for the head's own loop, the enclosing loop's own region start for an enclosing loop, and the arriving state for an earlier loop.

## Searched

- Tried deleting the per-loop store scan: run a region, compare its back edges (E5), mark what differs, re-run until they agree. It removes `loop_stores` but each re-run must roll back goals, queued regions, arrivals, kills and the access log, and costs a second run of most loop regions; E5 gives the same soundness without it. No surveyed tool (CBMC, ESBMC, CPAchecker) does either: they havoc the syntactic write set, which is E4.
- Tried carrying the arriving regions' invariants: as separate hypotheses (`hyb`) it gains one probe (`nest_ok`) and 0 corpus goals; through the state's hypotheses (`t2`) two goldens get worse (`copy_int` "invariant preserved" proved → unknown, `idx_stride_s0` sat → unknown).
- Tried deleting `stale_carried`: it guards against one node making an allocation anew each time it runs; without it `ptrloc_renew`'s `carry2`, `carry_elem` and `addr_window`'s `e_loop` go from refused to proved goals over a possibly earlier instance.
- Tried giving the exempt `SK_LEN` slots fresh variables instead of exempting them: a read re-makes them again, so E5 still fires, and an alias of the old object (`q1.c` `b1_ok`, `b2_ok`) loses a goal.

## End-state fit

- Where: E1 and E5's comparison in `arrive()`, E2 in `analyse()`'s region loop, E3/E4 in `region_start` and `loop_stores`, E5's save in `analyse()` after the base (all `prove_run.c`); `Ctx.arr`, `Ctx.ref` in `prove_int.h`; `cell_fresh` and the region-0 `st_init` in `prove_state.c`.
- Replaces: the function-wide `stored` rule and `stale_cells`.
- Deletes: those (list above), the stale comments with them (`prove_state.c` above `st_entries` and at the `SK_LEN` entry, "`stale_cells`"; `prove_int.h` `Cell`, `hascall`), and the PARKED rows "Path facts before a loop" and "Havoc only the cells a loop stores".
- Guard: E5, a run-time refusal, always on.

## Tasks

- **T1 Arrivals, per-loop forgetting and the guard** (E1–E5 and the deletions; `t3.diff` applies to HEAD with `patch -p2`, then E4's three levels and E5). Goldens first, generated from the reviewed binary and diffed against HEAD's output:
    - `tests/prove/loop_entry.c`: `p/o1.c` (29 functions), `rev.c` (13), the reviewer's `x1.c` `e1_ok` and `e4_bad`, `q1.c` `b1_ok` and `b2_ok`, and: a loop inside a statement expression and inside `?:` (a refusal is recorded, not parked), a goto into a loop body (refuses), a call in an inner loop (`_bad`).
    - `tests/prove/loop_entry_adv.c`: `rev_s/a1.c`–`a7.c` (146 functions, 132 translated).
    - In both, no `_bad` function is fully proved; the `_ok` ones the `o1-nobase` column of `p/verdicts.txt` lists as proved are; `nest_ok` and `rev.c`'s two `_ok` stay not proved.
    - Updates: `pp_carry` `loopfill` becomes proved (the fresh store runs once, before the loop; fix its comment at line 54); counterexample values only in `fill2_nosize`, `param_region`, `pp_fresh`, `pp_store`, `ptrloc_renew` (read each diff); `param_region.c`'s header comment (a parameter stored before a loop is no longer havoced at its head).
  Check:
    - every golden; the full suite (`tests/run.sh`); no E5 refusal anywhere (a slot that refuses is a writer E4 misses: stop and report);
    - the corpus through `run.ps1`: +83 proved goals over HEAD (the spike's 4235 → 4318, `tuple.py`), 0 goals lost by (file, function, location, label) where a goal that folds to true and disappears does not count as lost, `unsupported` line count unchanged;
    - E5's non-vacuity, local and reverted: with E4's call rule removed, `fa_call_bad`, `fa_call_early_bad` and `fa_call_sib_ok` refuse instead of proving.
- **T2 Loop fuzzer**: `tests/fuzz_loop.py`, one script merging the spike's five generators (`rev_s/lf3.py`–`lf7.py`: pointer entries and calls, gotos, pointer cells, invariants, field arrays) and their three comparators (`lfcmp.py` divisor sites, `lfcmp5.py` `bounds read s->buf`, `lfcmp6.py` invariant entry and preservation), the shape chosen by `seed % 5`. Its oracle is the spike's Python interpreter over a grid of inputs per function; a false proof is a site every goal of which is proved (`lfcmp.py`'s `allp`) that some input violates. Usage `fuzz_loop.py BIN [N] [SEED] [WORKDIR]`, exit 1 on a false proof, header comment as `fuzz_alias.py`'s; not in `tests/run.sh`. Check: seeds 1–40 give no false proof on T1's binary, run through `run.ps1`; and the fuzzer is not vacuous: on the same seeds, T1's binary proves at least one site the binary built from 43043e7 (a separate WSL tree) does not.
- **T3 Close**: `PROVE_OBLIGATIONS_DESIGN.md` section 3 "Loops" (rewrite the cut-point state paragraph for E1–E5) and section 7's 4a deviations (both "a cut point havocs every local and every stored array" and "path facts ... are not carried"); `PROVE_CORPUS.md`'s "path facts into loops" line and a dated entry with T1's numbers; `PROVE_READBACK_PLAN.md` F4 and its T1 line (a one-line note that `stale_cells` was replaced, linking here); PARKED (delete the two rows); `docs/runs.md` rows for T1's corpus and T2's fuzz runs; this plan `status: done`; one whole-branch review.
