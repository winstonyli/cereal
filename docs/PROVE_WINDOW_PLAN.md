---
status: active
---

# `--prove`: the address of an inline member is a pointer value (windows)

Follows the b3 survey and the c2 measurements (`docs/PROVE_CORPUS.md`, "Refusal surveys at v0.38.0" to the end).

## Goal

`&p->m`, `&p[i].m` and `&s.m` are pointer values: bound to a local, passed to any callee, compared, read and written through.

## Decision (user, 2026-12-12)

e1 **Window on the parent's index**: a child allocation names (parent, byte offset), owns no storage, and is indexed by the
parent's element. Rejected: an offset carried in the value, the fold alone, a flat byte-offset pointer.

## Measured

Prototype: WSL tree `~/g2r4/e1p`, cumulative diffs `~/g2r4/rv/e1/e1p/stage0..4.diff` against HEAD 19cc01e. The design below,
with every cut applied, is the tree `~/g2r4/planrev3_build_fin` (+297/-103 lines in `src/`).
Columns: translated, reaching, fully proved, proved goals, goals.

| Tree | Corpus | Goldens of 188 |
|---|---|---|
| HEAD (`out/g1`) | 1280, 1074, 351, 3527, 5241 | 188 |
| T1: `stage1.diff` | 1302, 1096, 356, 3652, 5426 | 184 |
| T2: `planrev3_build_fin` | 1302, 1095, 355, 3711, 5486 | 180 |

No function HEAD translates is lost, and no function's proved-goal count falls except `acc_kind` at T2: its two goals ("valid
pointer for strcmp" on element 0 of a struct parameter, which is assumed) are no longer owed, so it leaves the reaching and
fully-proved counts. About 1760 probe functions over four review rounds found one false proof, the prototype's call check
(W7). (A probe the reviewers flagged, `p[i]` proved under `requires i < $len(p)` for an `int i`, is true in C: a negative `i`
converts to a value no object's length reaches, so the `requires` excludes it; checked 2026-12-12.) Rejected cut: no value-only window for an array (3 functions HEAD translates are lost: `aset_written`, `aset_opt_args`,
`state_pick`).

## Rules

- **W1 A window owns no integer array and no pointer cell.** A window is an `Alloc` with `win` set (member or array), `parent`
  (an allocation or another window), `poff` (bytes from the parent's element) and `mty` (the member's canonical type).
  `home(al, off)` walks to the allocation that holds the arrays, summing offsets. Every lookup keyed (allocation, offset) goes
  through it (`farr_of`, `fa_find`, `cell_find`, `path_key`, `ptr_elems`, and `path_at` = `home` then `path_find`, for
  `fresh_store` and `path_load`), and so do the two creators: `fa_ensure(al, off, w, sgn)`, the only place an array is made
  (`make_alloc` calls it too), and `scan_cells`. `path_find` itself ignores windows (a window and the path allocation of a
  pointer field at its first byte share a key) and does not home (W3, an array of
  pointers). `win_find` keys on the window's own parent. A missed `home` in a lookup finds nothing, which refuses, except in
  `cell_find`: there "no cell" reads a re-pointed field as unchanged (a false proof, T1 case c).
- **W2 One constructor.** `make_addr` (in the scan) makes the window for an address-of node whose operand is a field chain, once
  per (parent, offset, type, array or not), and runs again after `resolve_ptrs` until nothing new appears (an address through a
  pointer entry, `&n->m` with `n = &p[i].n`, names its base only then: `index_token`, `pop_context`).
- **W3 What a window allows follows from its type.**
    - *member*, of a record the model holds or an integer: read and written through.
    - *member*, of anything else (a union, a packed, volatile, atomic or incomplete record, a float, a flexible array member,
      an array whose chain is not `at_zero`): value-only. It is passed and compared (and bound, unless it is an array); any
      access refuses, at `farr_of`, because the home may hold a leaf at that offset (`*q = *s` on a packed member, probe
      `F_k01`, `planrev1/sound/q8.c`). Derived from `rec` and `mty` (`win_opq`), not stored.
    - *array* (an array the model holds, chain `at_zero`): N elements indexed by the array index; integer leaves are the home's
      arrays at its offset. An array of pointers keeps what it has at HEAD: its elements' path allocations, one per load site,
      have the array window as parent.
- **W4 The index is the parent's.** A member window pointer is (window, t), t the parent's element index; `bnd(al)` names the
  allocation whose length bounds t (an array window bounds its own index). The element is owed where the address is evaluated
  ("valid pointer for <parent>") and at each access, unless known: a constant index inside a local object, or element 0 of a
  struct-pointer parameter (`known_elem`).
- **W5 A member is one object.** `$len` of a member window pointer is 1; pointer arithmetic on it refuses unless the step is the
  constant 0; a slice of it refuses.
- **W6 `at_zero`**: a field chain rooted at element 0 by construction. A scan predicate: `fresh_store`'s rule (c), the choice
  of array window or value-only in `make_addr`, and one more condition for `bind_local` to bind a member address as an alias
  (else it is an entry).
- **W7 Calls.** A member address is an ordinary pointer argument. A member window and a record pointee owe the pointer's index
  against `bnd` (`g(p->recs + j)` with `struct S recs[4]` is not proved for an unbounded `j`, as at HEAD); an
  integer array window owes nothing. A value-only window matches a parameter of its member type (`ptr_compatible`).
- **W8 Overlap.** For a callee with a contract, two arguments refuse when they are the same allocation (as now) or when one
  lies under the other's bytes: `path_under` gains a window clause over the home's byte range, tested both ways as now, which
  covers a window beside its home, two windows that meet, and a window beside a pointer field under it.

## End-state fit

| Change | Where | Replaces | Deletes |
|---|---|---|---|
| `home`, `bnd`, `win_find`, `path_at`, the `path_under` clause | `prove_state.c`, beside `farr_of` and `path_find` (635 lines after; the gate's limit is 1000) | nothing | nothing |
| `make_addr`, `fa_ensure`, `at_zero` | `prove_scan.c` | the array-member branch of `scan_nodes`; `fresh_store` rule (c) inline; every `vec_push(&x->fa` | all of them, and the array child's own `FArr` |
| `Alloc.win`, `Alloc.mty` | `prove_int.h` | nothing | nothing |
| window lookup in `ptr_root`, `ev1` (`TO_ADDR`) | `prove_state.c`, `prove_vc.c` | their array-member branches | those 2 |
| `known_elem` | `prove_vc.c` | the `param_rec` conditions (W4) | those 4 |
| member address as an argument | `prove_call.c` | `opaque_arg`, `bp[]`, `orec[]`, the `V_VOID` argument, "an interior address given to a callee with a contract" | all of them; `field_base` becomes static |
| `(&E)->f` through the window | `field_chain` | the fold of 19cc01e | its 2 lines |
| creator check | `tests/run.sh`, beside the size guard | nothing | nothing |

The creator check fails on `vec_push(&x->fa` outside `fa_ensure` and on `kind = SK_CELL` outside `scan_cells` (by enclosing
function: `~/g2r4/rv/e1/planrev3/build/creator.sh` is a working draft).

## Tasks

One commit each: golden cases red first, then the code. Done when the goldens pass (`bash ~/aitems/c1g.sh`, WSL), the corpus
(`cd ~/g2r4 && bash scripts/g4run.sh <name> "" <tree>`, then `python3 -P scripts/g4an.py out/g1 out/<name>`) gives the task's
row, and the self-prove rows in `tests/run.sh` are updated where they move (`src/c/check_int.h` 34/50 becomes 37/55 at T1).

- **T1 Member windows.** W1, W2, W4, W5, W6, W8, the creator check; member windows of records and integers only. New golden
  `tests/prove/addr_window.c`: (a) a bound local; a store through the window read through the parent, and the reverse; an
  integer member; nested windows, also through a pointer entry (`n = &p[i].n; q = &n->m`); a local object's member; two
  windows over one member; (b) a pointer field at the member's first byte, read through the window with no `requires` on
  its length (not proved); (c) `p->q.ptr = x` after `w = &p->q`, then a read of `w->ptr[0]` (refused), and the
  reverse order; (d) `&p[i].m` agrees with `p[i].m.f` and not with `p[j].m.f`; unbounded `i` not proved; `q + 1` and
  `q[1]` refused; a loop invariant `q[0:1] == r[0:1]` over two integer-member windows refused; a callee with `requires $len(v) == 1` given the local `q =
  &p[i].m` proved, with `== 2` not proved; (e) a window formed in a loop over a call result, read after the back edge (refused); an
  unsequenced store through a window beside a direct read of the leaf; a store through a window behind a noreturn call; a
  member of an element of a path allocation of unknown length (formation not proved); (f) a contract callee given, through
  bound locals (a member address written in the argument is still `opaque_arg`'s until T2), a window and its home, a window and a window
  inside it, a window beside a pointer field under it (all refused), and two disjoint members (accepted).
  Regenerates `addr_fold` (`twice`, `kept` translate; its comments follow), `addr_refuse`, `field_refuse`, `obj_refuse`.
- **T2 Every member; calls; the fold.** W3, W7; `opaque_arg` and the fold deleted. Golden cases: a union and a float member
  address given to a callee with `requires $len(u) >= 1` (accepted) and to a contract callee taking `void *` (refused); an
  access through a value-only window refused; `*q = *s` on packed members whose leaves the function also reads directly
  (refused; `F_k01`); the T1 (f) pairs written in the argument; `g(p->recs + j)` unbounded (not
  proved); in `array_member.c`: an element agreeing with an integer window over the same bytes, an array inside a member window, an array of pointers read in a loop. Regenerates `addr_arg`, `addr_fold` (`idx`, `idx_ok`
  gain the formation goal, `twice` loses a bounds goal), `addr_refuse`, `array_member`, `callres_inline`, `call_cast_struct`
  (`decayed_array_field` no longer owes a goal on element 0 of a parameter); the header comments of `addr_arg.c` and
  `addr_refuse.c` follow.
- **T3 Close.** `PARKED.md`: trim "`&p->f` as a value" to what stays refused for every pointer (a cast to an integer, `?:`,
  arithmetic), "A callee with a contract given an interior address" to its contract-declared-after-the-call clause, and "Local
  objects beyond L1", "Array members `--prove` still refuses", "Struct fields `--prove` does not model", "A pointer field
  wrapped in a struct passed to a call" to what is left (an array member at a parent element other than 0, arrays of arrays,
  `&p->m - p`, a member address in a callee's contract, a first-member upcast and the address of a pointer member stay).
  `docs/PROVE_ADDR_PLAN.md`, `docs/PROVE_ARRAY_MEMBER_PLAN.md`: one line each naming this plan as what superseded their rule.
  The Rules section moves to `docs/PROVE_OBLIGATIONS_DESIGN.md` and the Measured section to `docs/PROVE_CORPUS.md`; this plan
  keeps links. `docs/ROADMAP.md`: the milestone. Mutation sample, each mutant failing a golden: `known_elem` without
  the `param_rec` test; the W5 arithmetic refusal, the slice refusal and `$len` = 1, each removed; the `path_under` window
  clause off; `farr_of`'s value-only refusal removed; `home` removed from `cell_find`; `path_find` not ignoring windows; the
  second scan pass removed. Gate (`run.ps1 -Kind gate`). One whole-branch review. `status: done`.

## Review log

Four rounds (truth, soundness, build and cut-only reviewers; scratch `~/g2r4/rv/e1/planrev{1,2,3,4}`).
- Round 1: a false proof in the prototype's call check; a storage guard that refused correct code; two deletions called
  redundant that were not; the second scan pass measured but listed as not built; wrong golden lists; 7 tasks cut to 4.
- Round 2: `path_find` must ignore windows; the gate's
  self-prove row moves at T1; the `PARKED.md` rows are only partly closed. Cut: the stored value-only kind, the runtime guard
  (a source check instead), `win_overlap`, the new file, the fold's own task.
- Round 3: all cuts built together, byte-identical to the measured tree, no false proof, nothing left to cut. Text: T1's call
  cases were unreachable before `opaque_arg` goes; two cases could not be written as worded; `path_at` was unnamed.
- Round 4 (verification and cut-only): every listed golden case run as a probe on the T1 and final trees; nothing material.
