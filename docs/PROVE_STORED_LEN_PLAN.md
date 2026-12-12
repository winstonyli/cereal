---
status: done
---

# `--prove`: a stored call result keeps the length its contract gives

Follows `docs/PROVE_READBACK_PLAN.md` (fresh store, built 2026-12-11) and closes the `PARKED.md` row "The stored object's own length after a fresh store".

## Goal

After `s->buf = mk(n)` the field's length is a fresh unknown, so a read-back bound is proved only where a `requires` rules out the storing path. A callee that states `ensures $len(return) >= n` should make `s->buf[n - 1]` provable, for a local (`char *q = mk(n)`) and for a field alike.

## What stands in the way (measured 2026-12-11, HEAD ebde8d5)

1. An `ensures` that names a returned pointer is refused whole: "return of a pointer in an ensures" (`ev1`, `TO_RESULT`, `prove_vc.c`). So no caller of such a callee translates, local or field.
2. A fresh store gives the field's length a fresh term (`PROVE_READBACK_PLAN.md`, F3).
3. Unit. `$len` counts in the allocation's elements whatever the operand's static type. A `void *` callee's result gets its allocation from the cast above the call, so `ensures $len(return) >= n` on `void *alloc(long n)` reads as n elements. The same hole is in the built binary today for a cast in a spec: `requires $len((char *)q) >= 16` on `int *q` proves `q[15]` (review round 1, `b3.c` `sp4`; `(void *)q` likewise).

## Decision (user, 2026-12-11)

o1 **Bytes, scaled**: the length of a `void *` is in bytes.

## Rules

- **S1 A returned pointer in a contract.** `TO_RESULT` yields `x->ret` when it is a pointer; the refusal goes. This serves both sides: at a call site `x->ret` is the call's result allocation at offset 0, and at the function's own exit it is the returned value.
- **S2 `$len` counts in the operand's static pointee size** (`void`: 1 byte). Where that size differs from the allocation's element size e, the value is `(elements * e + rem) / size`: `rem` is the object's trailing bytes, an unknown under e, and `elements` is what remains past the pointer's offset, and `elements <= (2^64 - 1 - e) / e` is assumed (an object is under 2^64 bytes). Same size: unchanged. A size that is unknown or zero: refused. This is the rule for a `void *` result (the user's "bytes") and it closes the cast hole above.
  - Why `rem`: an object of 10 bytes holds 2 ints. With `elements * e` alone, `$len(return) >= 10` gives 3 ints (false proof, round 1 C1) and `$len(return) == 10` has no model, proving everything after the call (C2).
  - `rem` is a fresh term at each mention, as prototyped. A goal must then hold for every remainder and a hypothesis admits the real one, so it is sound in every polarity (round 2, 75 polarity probes). One term per allocation was drafted and dropped: a fresh store re-makes the object but not an `Alloc` field, giving a false proof (round 2, `rem.c`, `pin1`). Cost: an `ensures` that repeats a `requires` on a cast length is not proved; parked in T2.
- **S3 Carry.** At a fresh store the length slot takes `alen` of the stored value's allocation when the two element sizes are equal; else a fresh term, as now. (The size test is needed: `s->lp = (long *)imk(8)` with `int *imk` would carry 8 ints as 8 longs. The value is a call result at offset 0 by F1(b).)

## Searched

Searched: tried S1 alone (enough for a local, not for a field: `lazy` loses its proof without S3), dividing at the call site, a bare multiply, a `void *`-only key, one remainder per allocation, and S3 with the prototype's four extra guards; removed all five alternatives and the guards. Kept: S1, S2, S3 as below.

Detail:
- A separate "length of a result" field on the call: not needed, the result allocation's `len0` already carries the contract's hypotheses (`char *q = mk(8); q[7]` is proved by S1 alone).
- Dividing at the call site (`len >= n / elem`): replaced by S2's scaling inside `$len`, which needs no knowledge of the contract's shape (`==`, sums) and also serves the callee's own exit.
- Multiplying without a remainder, and keying on `void *` only: both tried in the prototype and dropped (round 1).
- Options for the unit were put to the user as group o (o1 bytes, scaled: chosen; o2 refuse `void *` results). Counting bytes for untyped memory is common practice (ACSL's `lock_length`); the trailing-bytes remainder is this plan's own (novel: derived from element-counted allocations, not taken from a surveyed tool) and was forced by round 1's false proofs.

## End-state fit

| Change | Where | Replaces | Deletes |
|---|---|---|---|
| S1 | `ev1`, `TO_RESULT` (`prove_vc.c`) | the refusal | "return of a pointer in an ensures" and its golden lines |
| S2 | `ev1`, `TO_LEN` (`prove_vc.c`) | counting every `$len` in allocation elements | nothing |
| S3 | `ev_store`'s fresh branch (`prove_vc.c`) | the fresh term for the length slot, in the call-result case | nothing |

No new module, slot kind, table, field or dispatcher branch.

## Prototype (2026-12-11)

`docs/probes/pointee/n2n3/n2proto.patch` on ebde8d5 (S1, S2, S3). Its S3 also tests `v.k == V_PTR`, `v.al >= 0`, `parent == PAR_LOCAL` and `is_const0(v.t)`; all four follow from F1(b) (the value is a call under casts) because a pointer call result is always its call node's allocation at offset 0 (`prove_call.c`, `r.al = ral`) and a pointer cast returns it unchanged. A build with the size test alone gave identical goldens and probes (round 2, `v_s3cut`); build that form; binary at WSL `~/g2r4/n2/cereal`; probes `n2t.c`, `vp.c` beside the patch, the reviewers' own probes were deleted 2026-12-11.

- Proved: `local`, `direct`, `grow`, `lazy`, `viavoid`. Not proved: `over`, `viavoid_over`, `useV_over`, `two`, and `loopfill` without an invariant on the length (F4).
- Round 1's 20 false proofs (`ge_long10`, `eq_long10v`, `prune`, `w1`, `wrap`, `cast5b`, `sp3`, `sp4`, `sp6`, `sp8`, `h3` to `h5`, ...) all read not proved. The cast hole is wider than `char`: the built binary proves `q[2]` from `$len((short *)q) >= 3` on `int *q`; the prototype does not.
- Goldens: 180 of 182 identical; `null_value` `ens_nonzero` now translates ("not proved ... `$len(p) = 0`": p may be NULL), and `pp_fresh` witness lines gain the call result's length. Corpus (round 2, `~/g2r4/out/n2r2` against `out/t1`): figures identical (1170 / 969 / 346 / 3186), two witness lines differ in `eval.c`.

## Tasks

- **T0 Contract side (S1, S2).** Golden `tests/prove/ens_ptr.c` first, seen to fail: typed and `void *` callees with `ensures $len(return)` as `>=` and `==`; callers through `int *`, `char *`, `long *`, a 12-byte struct, at byte counts that are and are not multiples (last element proved, one past not, nothing proved after an `==` that does not divide); `requires $len((char *)q)` and `$len((void *)q)` on `int *q`; `ensures return != 0`, `return == 0`, `return == p` at the callee's own exit and at a call (`return == p` at a call adds nothing: the result stays a distinct object, as the report's assumption line "the object a call returns is a new object" says); a cast length at an offset (`$len((char *)(q + 1))`); a pointee of unknown size (an incomplete struct: refused); a case that is proved only by the cap (a callee returning `int *p` under `requires $len(p) >= 2` with `ensures $len((char *)return) >= 8`), checked once by deleting the cap's `push_hy` and seeing it fail; a callee proving its own `$len(return)` by returning a parameter. Then the edits. Update `null_value.expected`. Check: goldens.
- **T1 Carry (S3).** Extend `tests/prove/pp_fresh.c` first, seen to fail: `direct`, `over`, `lazy` with the store path now proved, `viavoid`, `viavoid_over`, `grow`, `two`, `loopfill` with and without the invariant, a store at another element size (stays fresh), a read of the previous iteration's object in a loop (not proved), a store on one branch (`merge`), a cast length required before a store and claimed after it (`pin1`, not proved). Then the edit; `pp_fresh.expected` witness lines gain the call result's length. Check: goldens; corpus figures unchanged, two witness lines in `eval.c` differ, nothing lost against `~/g2r4/out/t1`.
- **T2 Close.** Docs: remove the `PARKED.md` row; fix the rows that cite the refusal or wait on it (Nullness "`ensures return != 0` not built", n1 "specs gain pointer-result lengths", e3), `PROVE_CALLRES_PLAN.md` "A returned length from a contract", the `$len` comments in `tast.c` and `prove_int.h` ("in elements"), `PROVE_POINTER_LOCALS_PLAN.md` (two lines citing the refusal), `PROVE_CALLS_FIELDS_PLAN.md` "gave it no len fact", the comment in `tests/prove/null_value.c`; park "one remainder per object, kept in the state beside the length" (trigger: a wanted proof that repeats a cast length) and "`$len(return)` on a path returning 0 is refused" (`ensures return == 0 || $len(return) >= 1`). Plan `status: done` with "Built"; one whole-branch review by a fresh reviewer who probes the binary; the gate through `run.ps1`.

Guard: none new (no drift class removed).

## Built (2026-12-11, commits 534b853, 7bf7086 and the closing commit)

Goldens 184 of 184 (`ens_ptr` new, 52 functions; `pp_carry` new, 24; `null_value` and `pp_fresh` updated). Corpus (204 files, `~/g2r4/out/sl` against `out/t1`): 1170 / 969 / 346 / 3186 unchanged, witness lines of one report differ, nothing lost. Gate `2026-12-11-storedlen-gate` on 7bf7086: suite 2735 passed, sanitizer suite 2732 passed, findings 0, verify 2 / 1 / 0 differ, callgrind 3.8007 G; the closing commit's change ran under the plain suite (`2026-12-11-storedlen-suite`).

Deviations: the carry cases are in a new golden `pp_carry.c` (the callees of `pp_fresh.c` have no contract); S3 keeps `v.k == V_PTR` beside the size test; the same-size case returns before the size refusal, so a zero-size pointee at its own size still translates (final review M1). S3 makes the report's assumption "a call does not re-point a field" carry more proofs: `s->buf = mk(8); other(s); s->buf[7]` is proved (`pp_carry` `then_call`).

## Review log

- Round 1 (2026-12-11, workflow `wf_2061fdf5-abf`: soundness, regression and claims, cut-only; about 600 probe functions on the prototype). Material: S2 as a bare multiply keyed on `void *` gave false proofs for byte counts that do not divide (C1), vacuous paths on `==` (C2), and left the `(char *)` cast hole (also in the built binary); fixed by the size rule with `rem`. Docs list in T2 was incomplete (seven places). Tests lacked non-multiple, cast, previous-iteration and merge cases. Cuts taken: S3's guard to the size test, restated F3/F4 sentences, three Searched bullets, the Docs row, two answered open questions, one corpus run instead of two. S1 and S3 held on every probe; `return == p` at a call is ignored (kept, stated in T0).
- Round 2 (2026-12-11, workflow `wf_3d52a5b4-4c9`: soundness on the revised S2, claims and corpus; about 12,000 probe functions, 11,300 generated, type sizes checked against gcc for 24 layouts). No false proof or crash in the prototype. Material: the plan's per-allocation `rem` (not what the prototype does) is unsound after a fresh store, reproduced in a scratch build; cut back to the per-mention form. Docs list gained three places. Claims verified otherwise; corpus unchanged.
- Round 3 (2026-12-11, one Sonnet reviewer, text against the patch). Material, all taken: T0 lacked cases for the unknown-size refusal, the cap and an offset; the S3 guard count was wrong and unexplained; no `Searched:` line and no real novel entry. Minor wording fixed. The patch matches S1 to S3. Not re-reviewed after these text fixes.
- Final review (2026-12-11, workflow `wf_a68f43b8-a45`, one fresh Sonnet reviewer on the built binary, about 500 probe functions): no false proof, crash or regression in the goldens. Minor, taken: a zero-size pointee was refused at its own size; two lines of `PROVE_OBLIGATIONS_DESIGN.md`; missing pins (a cast of `return` in a callee's contract used at a call, `return == 0` at a call, struct pointee and local holder for S3, the narrower direction of the size test, a call after the store).
