---
status: done
---

# `--prove`: pointer locals and registers as an allocation plus an offset slot (G1a)

Implements slice G1a of `docs/PROVE_POINTEE_PLAN.md` (decision d1, e1, 2026-11-30); that document owns the design, the evidence and the soundness argument, and this one owns the order of work. Goal: a pointer local or lowering register with an offset initialiser (`char *p = buf + 4`), a reassignment (`p = q`, `p = c ? a : b` over one allocation), `p++` or `p += k` stops being refused. Measured ceiling on the corpus was +45 translated, +40 reaching (699 and 540, 3735 names); the build gave +19 / +19 (the ceiling included pointer-field refusals G1a does not lift; `docs/PROVE_POINTEE_PLAN.md`, Evidence "Built G1a").

## Global constraints

- Soundness first: a function that translates today must still translate, and no shape refused today may prove a false claim. `ev` (evaluation-time resolution) is the guard; the scan-time allocation is a hint (design doc, "Resolution").
- No `Val` field, no `Alloc` field, no NULL write (G1b), no pointer cells (G2), no partition.
- Edit loop: the golden for the task (seconds). Full gate (`~/gatefin.sh`) and the corpus no-function-lost comparison (`~/cp/cmp10.py`) run once per task group at the end, launched through `run.ps1` (RUNS.md), never per edit.
- Every new refusal and every lifted refusal has a golden in `tests/prove/` (`ptrloc_*.c` + `.expected`, stderr captured, `tests/run.sh` diff).

## End-state fit

- Where: scan in `prove_state.c` beside `bind_local`/`scan_nodes`; evaluation in `prove_vc.c` (`ev_load`, `ev_store`, the `TO_POST` arm) and `prove_run.c` (`do_stmt` `TO_LOCAL`); `Slot` and `LBind` in `prove_int.h`. **A ptr entry's allocation lives on its `Slot` (`Slot.al`, -1 for an integer slot)**, and `alloc_of_sym` returns it, so `ptr_root(load p)` resolves `p = q`; the cost is that every `alloc_of_sym` caller must handle an entry that also has an offset (T3, T4).
- Replaces: nothing in `Slot` (it gains `ptr` and `al`); `bind_local`'s once-only rule with the static-bind rule; the pointer-register refusal in `scan_nodes` for a register over one allocation; the evaluator refusals at `bv()` as a store right side, at "an assignment to a parameter or a pointer" (pointer locals only) and at the post-increment arm.
- Deletes: about 10 lines. Stays refused: a reassigned pointer parameter, `&p`, struct copies, relational pointer compares, a NULL or integer-cast write, a walk `p = p->next`.
- Guard: the goldens below plus the corpus no-function-lost comparison. No drift class is removed, so no ratchet.

## Tasks

### T1. `Slot.ptr` and `Slot.al` (mechanical, no behaviour change)

Files: `src/c/prove_int.h:28`, `src/c/prove_state.c` (`slot_of`, `scan_nodes` register and local slots, the `sl->reg` use near line 815), `src/c/prove_vc.c` (the `slot_of(..., true/false)` calls).
`Slot` keeps `reg` (register ids and symbol ids are separate namespaces, and `bound_sym` is skipped for registers) and gains `bool ptr` and `int al` (-1 here); `slot_of(x, sym, reg)` skips ptr slots unless asked for one (`slot_of_ptr`). No ptr slot is created in T1. The `:815` naming use in `st_init`'s chain becomes ptr-aware in T3.
Check: `tests/run.sh` prove goldens identical, and a gate run identical to the last (2620/0, callgrind 3800812782 Ir within noise). Commit alone.

### T2. Goldens first (RED)

Files: new `tests/prove/ptrloc_*.c` and `.expected`, generated from the current binary, then edited to the intended output and reviewed by hand.
- Lifted (must prove or fail honestly): offset initialiser `char *p = buf + 4`; `p = c ? a : b` over one allocation (a register); reassignment `p = q` in region 0; `p++` and `p += k`; `x = *p++`.
- Regression pins (translate today, must still): `for (...) { int *p = mk(); for (...) s += p[j]; }`; a call result bound before a loop and used inside it.
- False-proof pins (refused today, must still not prove): `p = c ? a : b` with two allocations; `p = q` where `q` is itself reassigned; `q += 1; p = q`; a use before the declaration; `p = 0`; `&p`; the loop invariant that names a reassigned call-result local (`/* invariant: i == 0 || $len(p) >= 1 */ p = mk(i == 1 ? 0 : 5);`, round 4).
The `?:` example is `p = c ? buf : buf + 4` (one root); `c ? a : b` over two parameters is the false-proof pin. Check: the lifted goldens fail (still refused), the pins pass. Pin goldens are re-recorded at T3 and T4 where refusal wording changes, each checked for "still refused, nothing proved". T2 and T3 may be one commit.

### T3. Scan: allocation per pointer entry, store count, static bind

Files: `src/c/prove_state.c`.
- A pointer local or register with an initialiser or assignment whose `ptr_root` resolves gets one ptr `Slot` (w = 64; `al` set from a worklist with a cycle guard). `scan_nodes` walks all nodes including dead `clone()` originals, so a dead store may add a fail-closed refusal; `ev` stays the guard, no reachability walk is added. The register arm at `scan_nodes` ("a register of a type outside the subset") is the one that changes for a pointer register.
- All seven `alloc_of_sym` callers are reviewed: `prove_vc.c` `ev_load` TO_SYM (ptr slot first, then int slot, then `alloc_of_sym`; an entry never falls through to an offset-0 pointer), `prove_run.c` `do_stmt`, `prove_state.c` `obj_base`, `ptr_root` TO_LOAD, `bind_local`, and the `scan_nodes` skip and "unbound" note.
- A declaration that may be skipped (`x->nobind`: labels, `case`, `default`) is a slot entry with a free offset, never a bind; sound, bounds are owed.
- `bind_local` binds statically (`LBind`) only when rules (a) and (b) of the design doc hold (never stored after the initialiser, not counting the declaration or its `clone()`d copies; offset 0 with the `is_const0` guard kept at evaluation); everything else is a slot entry.
- Refuse at the scan: an invariant naming a ptr-slot local whose allocation is a call result or a path.
Check: the T2 pins still pass; the lifted goldens change from "refused" to a scan-resolved refusal at the evaluator (not yet lifted).

### T4. Evaluate: `ev_load`, `ev_store`, `TO_POST`

Files: `src/c/prove_vc.c`, `src/c/prove_run.c`.
- `ev_load` of a ptr slot (local or register arm; the register arms at `:313` and `:378` index `s->loc[i]` unchecked, so they get an explicit ptr branch): `Val{V_PTR, al, off}`; `p++` returns `V_PTR{al, old offset}` and writes the slot.
- `ev_store` dispatches on the lvalue first and calls `bv()` only for integer entries; a pointer entry requires a `V_PTR` right side, compares its allocation with the entry's (else "a pointer that is assigned two allocations") and **returns that `V_PTR`** (`x = (p = q)` and the `TO_POST` inner store use the result); a NULL or integer right side is refused.
- `do_stmt` `TO_LOCAL` (`prove_run.c:204`): a ptr slot takes a `V_PTR` initialiser, compares its allocation and writes the offset, with no `is_const0` check (that check stays for a static `LBind`).
- Every integer arm skips ptr slots; `merge` and region starts treat the offset slot as an integer slot (ite-joined, fresh at a region start; no change beyond the `st_init` naming).
Check: all T2 goldens at their intended output.

### T5. Measure and close

- Corpus run through `run.ps1 -Kind sweep` on the T4 build; `~/cp/cmp10.py` against a base corpus run taken from the T1 build (the tree before any behaviour change): no function lost, translated and reaching deltas recorded (expect about +45 / +40; below +30 means re-read the survey classes before continuing).
- Full gate through `run.ps1 -Kind gate`; a row in `docs/runs.md`.
- Docs: `PROVE_POINTEE_PLAN.md` "Evidence" gets the real G1a numbers; `PARKED.md` rows get the outcome; banner entry 7 gets the once-per-region argument; this plan goes `done`.
- This plan goes `active` when T1 starts; the design doc's "Status stays `draft` until a G1a task plan exists" line is updated then.

## Open

- Open: whether `p++` on a pointer in a loop region keeps its offset fresh enough to prove the common `while (*p)` walk. Measure in T5; not a gate.
