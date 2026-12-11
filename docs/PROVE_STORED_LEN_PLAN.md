---
status: draft
---

# `--prove`: a stored call result keeps the length its contract gives

Follows `docs/PROVE_READBACK_PLAN.md` (fresh store, built 2026-12-11) and closes the `PARKED.md` row "The stored object's own length after a fresh store".

## Goal

After `s->buf = mk(n)` the field's length is a fresh unknown, so a read-back bound is proved only where a `requires` rules out the storing path. A callee that states `ensures $len(return) >= n` should make `s->buf[n - 1]` provable, for a local (`char *q = mk(n)`) and for a field alike.

## What stands in the way (measured 2026-12-11, HEAD ebde8d5)

1. An `ensures` that names a returned pointer is refused whole: "return of a pointer in an ensures" (`ev`, `TO_RESULT`, `prove_vc.c`). So no caller of such a callee translates, local or field.
2. A fresh store gives the field's length a fresh term (`PROVE_READBACK_PLAN.md`, F3).
3. Unit. `$len` counts in the allocation's elements whatever the operand's static type. A `void *` callee's result gets its allocation from the cast above the call, so `ensures $len(return) >= n` on `void *alloc(long n)` reads as n elements. The same hole is in the built binary today for a cast in a spec: `requires $len((char *)q) >= 16` on `int *q` proves `q[15]` (review round 1, `b3.c` `sp4`; `(void *)q` likewise).

## Decision (user, 2026-12-11)

o1 **Bytes, scaled**: the length of a `void *` is in bytes.

## Rules

- **S1 A returned pointer in a contract.** `TO_RESULT` yields `x->ret` when it is a pointer; the refusal goes. This serves both sides: at a call site `x->ret` is the call's result allocation at offset 0, and at the function's own exit it is the returned value.
- **S2 `$len` counts in the operand's static pointee size** (`void`: 1 byte). Where that size differs from the allocation's element size e, the value is `(elements * e + rem) / size`: `rem` is the object's trailing bytes, an unknown under e, and `elements <= (2^64 - 1 - e) / e` is assumed (an object is under 2^64 bytes). Same size: unchanged. Unknown size: refused. This is the rule for a `void *` result (the user's "bytes") and it closes the cast hole above.
  - Why `rem`: an object of 10 bytes holds 2 ints. With `elements * e` alone, `$len(return) >= 10` gives 3 ints (false proof, round 1 C1) and `$len(return) == 10` has no model, proving everything after the call (C2).
  - `rem` is one term per allocation (`Alloc`, beside `len0`, made on first use), so two mentions of one object's byte length agree. The prototype makes a fresh one per mention, which is sound and weaker.
- **S3 Carry.** At a fresh store the length slot takes `alen` of the stored value's allocation when the two element sizes are equal; else a fresh term, as now. (The size test is needed: `s->lp = (long *)imk(8)` with `int *imk` would carry 8 ints as 8 longs. The value is a call result at offset 0 by F1(b).)

## Searched

Deletion pass on the draft:
- A separate "length of a result" field on the call: not needed, the result allocation's `len0` already carries the contract's hypotheses (`char *q = mk(8); q[7]` is proved by S1 alone).
- Dividing at the call site (`len >= n / elem`): replaced by S2's multiply inside `$len`, which needs no knowledge of the contract's shape (`==`, sums) and also serves the callee's own exit.
- Multiplying without a remainder, and keying on `void *` only: both tried in the prototype and dropped (round 1).
- Novel: the remainder term comes from this prover's element-counted allocations; no surveyed tool was consulted.

## End-state fit

| Change | Where | Replaces | Deletes |
|---|---|---|---|
| S1 | `ev`, `TO_RESULT` (`prove_vc.c`) | the refusal | "return of a pointer in an ensures" and its golden lines |
| S2 | `ev`, `TO_LEN` (`prove_vc.c`); `Alloc.rem` (`prove_int.h`) | counting every `$len` in allocation elements | nothing |
| S3 | `ev_store`'s fresh branch (`prove_vc.c`) | the fresh term for the length slot, in the call-result case | nothing |

No new module, slot kind, table or dispatcher branch; one `Alloc` field.

## Prototype (2026-12-11)

`docs/probes/pointee/n2n3/n2proto.patch` on ebde8d5 (S1, S2 with a per-mention `rem`, S3); binary at WSL `~/g2r4/n2/cereal`; probes `n2t.c`, `vp.c` beside the patch, reviewers' under `~/g2r4/rv/storedlen_*`.

- Proved: `local`, `direct`, `grow`, `lazy`, `viavoid`. Not proved: `over`, `viavoid_over`, `useV_over`, `two`, and `loopfill` without an invariant on the length (F4).
- Round 1's 20 false proofs (`ge_long10`, `eq_long10v`, `prune`, `w1`, `wrap`, `cast5b`, `sp3`, `sp4`, `sp6`, `sp8`, `h3` to `h5`, ...) all read not proved.
- Goldens: 180 of 182 identical; `null_value` `ens_nonzero` now translates ("not proved ... `$len(p) = 0`": p may be NULL), and `pp_fresh` witness lines gain the call result's length. Corpus: identical before S2 changed shape; to re-run in T1.

## Tasks

- **T0 Contract side (S1, S2).** Golden `tests/prove/ens_ptr.c` first, seen to fail: typed and `void *` callees with `ensures $len(return)` as `>=` and `==`; callers through `int *`, `char *`, `long *`, a 12-byte struct, at byte counts that are and are not multiples (last element proved, one past not, nothing proved after an `==` that does not divide); `requires $len((char *)q)` and `$len((void *)q)` on `int *q`; `ensures return != 0`, `return == 0`, `return == p` at the callee's own exit and at a call (`return == p` at a call adds nothing: the result stays a distinct object, as the banner says); a callee proving its own `$len(return)` by returning a parameter. Then the edits. Update `null_value.expected`. Check: goldens.
- **T1 Carry (S3).** Extend `tests/prove/pp_fresh.c` first, seen to fail: `direct`, `over`, `viavoid`, `viavoid_over`, `grow`, `two`, `loopfill` with and without the invariant, a store at another element size (stays fresh), a read of the previous iteration's object in a loop (not proved), a store on one branch (`merge`). Then the edit. Check: goldens; corpus loses nothing against `~/g2r4/out/t1`.
- **T2 Close.** Docs: remove the `PARKED.md` row; fix the rows that cite the refusal or wait on it (Nullness "`ensures return != 0` not built", n1 "specs gain pointer-result lengths", e3), `PROVE_CALLRES_PLAN.md` "A returned length from a contract", the `$len` comments in `tast.c` and `prove_int.h` ("in elements"), `PROVE_READBACK_PLAN.md` "Known limit"; park "`$len(return)` on a path returning 0 is refused" (`ensures return == 0 || $len(return) >= 1`). Plan `status: done` with "Built"; one whole-branch review by a fresh reviewer who probes the binary; the gate through `run.ps1`.

Guard: none new (no drift class removed).

## Review log

- Round 1 (2026-12-11, workflow `wf_2061fdf5-abf`: soundness, regression and claims, cut-only; about 600 probe functions on the prototype). Material: S2 as a bare multiply keyed on `void *` gave false proofs for byte counts that do not divide (C1), vacuous paths on `==` (C2), and left the `(char *)` cast hole (also in the built binary); fixed by the size rule with `rem`. Docs list in T2 was incomplete (seven places). Tests lacked non-multiple, cast, previous-iteration and merge cases. Cuts taken: S3's guard to the size test, restated F3/F4 sentences, three Searched bullets, the Docs row, two answered open questions, one corpus run instead of two. S1 and S3 held on every probe; `return == p` at a call is ignored (kept, stated in T0).

