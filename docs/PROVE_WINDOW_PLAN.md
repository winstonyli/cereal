---
status: done
---

# `--prove`: the address of an inline member is a pointer value (windows)

Follows the b3 survey and the c2 measurements (`docs/PROVE_CORPUS.md`, "Refusal surveys at v0.38.0" to the end).

## Goal

`&p->m`, `&p[i].m` and `&s.m` are pointer values: bound to a local, passed to any callee, compared, read and written through.

## Decision (user, 2026-12-12)

e1 **Window on the parent's index**: a child allocation names (parent, byte offset), owns no storage, and is indexed by the
parent's element. Rejected: an offset carried in the value, the fold alone, a flat byte-offset pointer.

## Measured

In `docs/PROVE_CORPUS.md`, "Windows (built 2026-12-12)".

## Rules

W1 to W8 are section 12 of `docs/PROVE_OBLIGATIONS_DESIGN.md`.

## End-state fit

| Change | Where | Replaces | Deletes |
|---|---|---|---|
| `home`, `bnd`, `win_find`, `path_at`, the `path_under` clause | `prove_state.c`, beside `farr_of` and `path_find` (624 lines after; the gate's limit is 1000) | nothing | nothing |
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
- As built (2026-12-12): commits 3920b49 (T1), fdeeb02 (T2); both byte-identical to the measured trees on the corpus. Gate `2026-12-12-i1-window-gate` on fdeeb02: suite 2741, sanitizer 2738, findings 0. Mutation sample: 12 mutants (the T3 list plus `home` out of `fa_ensure`, the call's window element check, `at_zero` always true), all caught; `farr_of`'s value-only refusal is caught by refusal text only. Whole-branch review (Opus, about 40 probes): no false proof, no dropped obligation; fixed a wrong golden comment, the creator check's function and pattern matching, a missing case (`h_first_int`), `e_loop`'s extra refusal reason; leftovers in `PARKED.md` ("Window leftovers").
