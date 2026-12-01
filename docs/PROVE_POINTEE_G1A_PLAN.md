---
status: draft
---

# `--prove`: pointer locals and registers as an allocation plus an offset slot (G1a)

Implements slice G1a of `docs/PROVE_POINTEE_PLAN.md` (decision d1, e1, 2026-11-30); that document owns the design, the evidence and the soundness argument, and this one owns the order of work. Goal: a pointer local or lowering register with an offset initialiser (`char *p = buf + 4`), a reassignment (`p = q`, `p = c ? a : b` over one allocation), `p++` or `p += k` stops being refused. Measured ceiling on the corpus: +45 translated, +40 reaching (699 and 540 today, 3735 names).

## Global constraints

- Soundness first: a function that translates today must still translate, and no shape refused today may prove a false claim. `ev` (evaluation-time resolution) is the guard; the scan-time allocation is a hint (design doc, "Resolution").
- No `Val` field, no `Alloc` field, no NULL write (G1b), no pointer cells (G2), no partition.
- Edit loop: the golden for the task (seconds). Full gate (`~/gatefin.sh`) and the corpus no-function-lost comparison (`~/cp/cmp10.py`) run once per task group at the end, launched through `run.ps1` (RUNS.md), never per edit.
- Every new refusal and every lifted refusal has a golden in `tests/prove/` (`ptrloc_*.c` + `.expected`, stderr captured, `tests/run.sh` diff).

## End-state fit

- Where: scan in `prove_state.c` beside `bind_local`/`scan_nodes`; evaluation in `prove_vc.c` (`ev_load`, `ev_store`, the `TO_POST` arm); `Slot` and `LBind` in `prove_int.h`.
- Replaces: `Slot.reg` (a boolean) with `Slot.kind`; `bind_local`'s once-only rule with the static-bind rule; the pointer-register refusal in `scan_nodes` for a register over one allocation; the evaluator refusals at `bv()` as a store right side, at "an assignment to a parameter or a pointer" (pointer locals only) and at the post-increment arm.
- Deletes: about 10 lines. Stays refused: a reassigned pointer parameter, `&p`, struct copies, relational pointer compares, a NULL or integer-cast write, a walk `p = p->next`.
- Guard: the goldens below plus the corpus no-function-lost comparison. No drift class is removed, so no ratchet.

## Tasks

### T1. `Slot.kind` (mechanical, no behaviour change)

Files: `src/c/prove_int.h:28`, `src/c/prove_state.c` (`slot_of`, `scan_nodes` register and local slots, the `sl->reg` use near line 815), `src/c/prove_vc.c` (the `slot_of(..., true/false)` calls).
`Slot.reg` becomes `kind` (`SK_INT`, `SK_REG`, `SK_PTR`); `slot_of(x, sym, kind)`. Only `SK_INT` and `SK_REG` are created here.
Check: `tests/run.sh` prove goldens identical, and a gate run identical to the last (2620/0, callgrind 3800812782 Ir within noise). Commit alone.

### T2. Goldens first (RED)

Files: new `tests/prove/ptrloc_*.c` and `.expected`, generated from the current binary, then edited to the intended output and reviewed by hand.
- Lifted (must prove or fail honestly): offset initialiser `char *p = buf + 4`; `p = c ? a : b` over one allocation (a register); reassignment `p = q` in region 0; `p++` and `p += k`; `x = *p++`.
- Regression pins (translate today, must still): `for (...) { int *p = mk(); for (...) s += p[j]; }`; a call result bound before a loop and used inside it.
- False-proof pins (refused today, must still not prove): `p = c ? a : b` with two allocations; `p = q` where `q` is itself reassigned; `q += 1; p = q`; a use before the declaration; `p = 0`; `&p`; the loop invariant that names a reassigned call-result local (`/* invariant: i == 0 || $len(p) >= 1 */ p = mk(i == 1 ? 0 : 5);`, round 4).
Check: the lifted goldens fail (still refused), the pins pass. Commit with T2's refusal text as the RED record.

### T3. Scan: allocation per pointer entry, store count, static bind

Files: `src/c/prove_state.c`.
- A pointer local or register with an initialiser or assignment whose `ptr_root` resolves gets one allocation (a worklist with a cycle guard, reachable blocks only) and one `SK_PTR` offset slot (w = 64, the offset term).
- `bind_local` binds statically (`LBind`) only when rules (a) and (b) of the design doc hold (never stored after the initialiser, not counting the declaration or its `clone()`d copies; offset 0 with the `is_const0` guard kept at evaluation); everything else is a slot entry.
- Refuse at the scan: an invariant naming a ptr-slot local whose allocation is a call result or a path.
Check: the T2 pins still pass; the lifted goldens change from "refused" to a scan-resolved refusal at the evaluator (not yet lifted).

### T4. Evaluate: `ev_load`, `ev_store`, `TO_POST`

Files: `src/c/prove_vc.c`.
- `ev_load` of a ptr slot: `Val{V_PTR, al, off}`; `p++` returns `V_PTR{al, old offset}` and writes the slot.
- `ev_store` dispatches on the lvalue first and calls `bv()` only for integer entries; a pointer entry requires a `V_PTR` right side and compares its allocation with the entry's (else "a pointer that is assigned two allocations"); a NULL or integer right side is refused.
- Every integer arm skips `SK_PTR`; `merge` and region starts treat the offset slot as an integer slot (ite-joined, fresh at a region start).
Check: all T2 goldens at their intended output.

### T5. Measure and close

- Corpus run through `run.ps1 -Kind sweep` on the T4 build; `~/cp/cmp10.py` against the base run `~/cp/cr_ptrsfin`'s successor: no function lost, translated and reaching deltas recorded (expect about +45 / +40; below +30 means re-read the survey classes before continuing).
- Full gate through `run.ps1 -Kind gate`; a row in `docs/runs.md`.
- Docs: `PROVE_POINTEE_PLAN.md` "Evidence" gets the real G1a numbers; `PARKED.md` rows get the outcome; banner entry 7 gets the once-per-region argument; this plan goes `done`.
- Then re-measure G2 on the built G1a before deciding on cells (design doc, d1).

## Parked and open

- G1b (NULL write), G2 (cells), Design A: `PROVE_POINTEE_PLAN.md`, parked by decision d1.
- Open: whether `p++` on a pointer in a loop region keeps its offset fresh enough to prove the common `while (*p)` walk. Measure in T5; not a gate.
