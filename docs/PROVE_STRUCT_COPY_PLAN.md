---
status: draft
---

# `--prove`: a struct assigned by value is a store per leaf

Follows the g3 survey (`docs/PROVE_CORPUS.md`, "g3") and the window plan (`docs/PROVE_WINDOW_PLAN.md`, done).

## Goal

`*d = *s`, `d->m = s->m`, `a[i] = a[j]` and `struct T t = *p`, as statements, translate: every member of the
destination holds the source's value afterwards. Today the first three are refused "a field that is not one of
the pointer's integer arrays" and the last "a call, store or read through a pointer in an initializer element
that is not an integer"; a struct stored by value is the first refusal of 96 of the 100 definitions in the g3
survey.

## Measured (2026-12-12, prototypes on HEAD in WSL scratch `~/g2r4`; nothing built in the repo)

Corpus tuples are (translated, reaching, fully proved, proved goals, goals) of 3777 functions (`g4an`); no tree
loses a function HEAD translates.

| Tree | Corpus | Code |
|---|---|---|
| HEAD (`out/i1t3`) | 1302, 1095, 355, 3711, 5486 | |
| in the prover (`sc2`; cut variant `rv/e1/screv/cut1/t6`) | 1338, 1130, 356, 3888, 5801 | +348 -10 in five prover files (cut: +261 -12) |
| i1 the split (`rv/e1/screv3/fin/fa`, `fa.diff`) | 1331, 1123, 356, 3875, 5769 | `prove_split.c` 258 lines; `tcfg.c` +32 -31, `tcfg_int.h` +8; no prover line |
| i1 and j1 (`fin/fb`, `fb.diff`) | 1335, 1127, 356, 3892, 5801 | fa and +23 -12 over `prove_scan.c`, `prove_run.c`, `prove_int.h`, `prove_pois.c` |

- Where both translate (1331), `fb` and `sc2` have the same goals, 5 functions in another order; on
  integer-only records `fa` translates the 1330 of `sc1` and one more.
- `sc2` translates 7 functions `fb` does not (`do_undef`, `record`, `add_read`, `call_row`, `search_free`,
  `fixset_add`, `take_job`: each stops at a pointer leaf, where the scalar `d->p = s->p` stops in HEAD); `fb`
  translates 4 `sc2` does not (`call_pure`, `declared_of`, `fkids`, `by_pos`, from j1). Of the 100 surveyed
  definitions, `fb` translates 24 and `sc2` 29.
- j1 alone: those 4 functions, the goldens `pp_store` and `unseq_reg`, and 44 refusal texts change; the generic
  "not one of the pointer's integer arrays" falls from 41 functions to 11; no goal list changes.
- Soundness of `fb`: no false proof in 72 seeded runs of 150 generated bodies with 3 claims each, 32,400 claims
  against gcc (member-indexed addresses, nested records, seven pointer layouts; 6,113 proved, of which 203 with
  a pointer member), in about 30,000 more from a second reviewer's generators, or in about 550 hand probes (the
  last two as the round-3 reviewers reported them; round 4 did not rerun them). The first spike did prove a
  false claim (`a[a[0].i] = *s`); S3 is its fix, and the mutant without it gave false proofs on both seeds
  tried (25 and 7, round 3's report), but fails no golden unless the test pins the state (T1).
- `fb`'s verdict lines are identical under `--prove` alone and with each of `--dump-cfg`, `--verify-cfg`,
  `--dump-asm` on 249 files (the exception, `call_void_cond.c`, segfaults in HEAD under all three). Its suite:
  2735 passed, 8 failed, the 8 being the goldens this plan regenerates.

## Decide

**Decide (mechanism)**

Searched: removed the copy concept from the prover (i1: it survived and is recommended); removed i1's register
temporaries (free: S2) and its leaf cap; removed its flag gate by running it as the first step of the prove
consumer, the last row of the consumer table (inside `lower` the verdict depended on `--dump-cfg`, and the code
generator and interpreter need the record store whole); removed the type walk in favour of "the arrays in the
byte range" (fails: a pointer member nothing names must still go stale); a record-valued SMT array per
allocation (not built: sequence and poison keys are per (allocation, offset)); rebinding the destination's
pointer cell (needs a pointer value that depends on state: parked with "a pointer that is assigned two
allocations").

- i1 **Split before the prover** (recommended; novel: derived from the fact that HEAD already proves `d->a = s->a` and stale-marks `d->p = s->p`; no surveyed prover desugars a copy at this layer): the prove consumer first rewrites each record store statement into one store per leaf.
    - Pro: the prover gains no rule: poison keys, dead stores, stored marks, loop-head staleness, width clashes and windows are the scalar store's; Con: a copy inside an expression stays refused (splitting it would add sequence points and hide an unsequenced conflict); 7 functions `sc2` translates stay refused.
- i2 **Leaf-wise copy in the prover**: a record store evaluated as read all leaves, write all leaves, with its own scan pass and stale rule.
    - Pro: those 7 functions; Con: it restates the scalar store's rules, and review found two of them missing from the first draft and one that no golden caught (mutant trees `screv/snd/m1t`, `screv/cut1/t5`, `t2`).

**Decide (nodes the split leaves behind; only under i1)**

The split appends nodes and replaces statements in the blocks; the old record store stays in the node table
(the interpreter keeps its statement lists by node id). The prover's scans walk every node, placed or not, so
a dead node can refuse a function or name the wrong cause. This is a decision because j1 changes verdicts of
functions that contain no copy (Measured).

Searched: overwriting the dead nodes (breaks `--prove --eval-sweep`); a skip set handed over by the split (j2's
verdicts with j1's texts and an interface of its own; not built).

- j1 **Scans use the walk's `live` set** (recommended; novel, from the observation that the sequence walk already computes which nodes are placed): `live` is marked at the head of `analyse` instead of in `seq_mark`; nine scan loops (eight in `prove_scan.c`, one in `inherit`) skip a node that is not live (`live_node`, true for a spec pool, which has no blocks); the label, case and declaration pre-pass of `scan_syms` stays over all nodes.
    - Pro: one rule for every dead node, also the clones lowering itself leaves; 30 functions get the right refusal text; Con: HEAD verdicts change for 4 corpus functions (refused to translated), `pp_store` (refused to translated) and `unseq_reg` (two functions from unsupported to a not-proved bounds goal on a callee without a contract).
- j2 **Leave the scans**: only the split lands.
    - Pro: no HEAD verdict changes; Con: a copy of a record whose first member is a pointer is refused under the generic text.

## Deeper survey of the two decisions (2026-12-13; five researchers, four skeptics; trees under `~/g2r4/rv/e1/dec`)

Not yet folded into the Decide groups, Rules or Tasks above; where it contradicts them, this section is right.

- **The 7 functions are a gap of the scalar pointer store, not of the split.** HEAD refuses the same shapes
  written by hand (`dec/ptrleaf/p/q2.c`). A rule "a store to a pointer cell whose value is a load of a pointer
  field or element takes it without loading it" (`dec/ptrleaf/gen3`, `fb` and +77 -1 in the prover) translates
  all 7: 1346, 1138, 357, 3927, 5865, nothing lost on the corpus, no false proof in 28 seeds of generator C and
  about 70 hand probes. Open in the prototype: an assignment whose value is used (`(d->p = s->p) != 0`) goes
  from translated to refused; the first build proved a false claim through `*(int **)a` (fixed in `gen3` only,
  the HEAD-only build `hq` still has it); the generators never alias pointer targets.
- **`sc2` proves a function with an unsequenced access** (`(*d = *s, 1) + (s->p = q, 2)`, `dec/ptrleaf/p/un.c`):
  it logs no read of a source pointer leaf. A third scalar-store rule missing from i2.
- **i2 does translate a copy under a comma, a cast to void and a `?:` arm** (not a chain, an argument, a return
  or a list element), and gains no corpus function from it; 7 names first-refuse there under `fb`.
- **Next blockers under `fb`** (first refusal, names): `memset`/`memcpy` of a record 130, a call result as the
  source 104, by value 17, compound literal 16, pointer leaf 15. A call-result source built on the split
  (`dec/rules/bins/m_call`): +25 translated, +19 fully proved, nothing lost, hand probes only.
- **S3's two hoists are what keeps i1 sound** (each mutant proves a false claim; neither fails a golden or the
  corpus). The refusal on `?:`, `&&`, `||` never fires after lowering; the comma refusal and the 8-operand
  limit can go (probes only). Run for every consumer, the split makes the evaluator trap on a copy of a record
  with an uninitialised member, so it stays in the prove consumer.
- **j1 is a fix of HEAD on its own**: applied to HEAD without the split, +4 translated (the 4 functions; a dead
  original and its live clone each made an allocation), 9 texts, nothing lost, one golden (`unseq_reg`). The 44
  texts and `pp_store` of Measured belong to `fa` against `fb`, not to j1. With `live_node` always true only
  one golden fails. Dead nodes are 7.6% of HEAD's nodes, all left by `tcfg.c`.
- **Overwriting dead nodes does not break `--prove --eval-sweep`** (205 files byte-identical; the Searched line
  of the second group is wrong). `dec/dead/cmpo` overwrites every unplaced node with a no-op at the end of
  lowering and after the split, with one bit for "a label or case can be entered": identical to `fb` on every
  corpus function and text, +46 -4 over `fa`; the prover's `live` set then changes nothing (its deletion is not
  built). `dec/dead/fo` overwrites only the store the split replaced (6 lines): j2's verdicts, 30 texts fixed.
- **j1 and the overwrite both refuse a shape HEAD translates**: `int *p = &d[(x > y) ? x : y].x` (not proved in
  HEAD and `fo`, refused in `fb`, `j1`, `cmpo`); 6 of 864 generated functions, none in the corpus.
- **No false proof from j1**: no evaluated node is ever dead (trap build, 204 corpus files and 189 goldens),
  about 190 probes, 864 generated functions, 63 mutant runs.

## Rules

- **S1 What is split.** A block statement that is a store of record type whose right side is a load of an
  lvalue, or a record local whose one initialiser is such a load. A copy that is an operand (comma, cast to
  void, `?:`, a chained assignment, an initialiser list element) is not a statement and is left alone, as is
  one with an lvalue rooted in a register. The record is complete, not a union, packed or variably modified,
  has at least one leaf, and every member at any depth is an integer, a pointer, or such a record; no bit-field,
  named or not (test `FF_BITFIELD`, not `width`: `int :0` has width 0, the one gap in `fa`); no member, and neither lvalue's type, is `volatile` or `_Atomic` (tested before recursing).
  Anything else is left as it is and refused as today.
- **S2 One store per leaf.** `dst.leaf = src.leaf` in member order, pointers included, no temporaries and no
  cap: each leaf is its own array, read once and written once, and C allows only exact overlap or none
  (6.5.16.1p3; a cast view that overlaps partly is refused as today), so `a[i] = a[j]` and `*p = *p` need no
  ordering rule. A pointer leaf is HEAD's pointer-field store: the cell goes stale and a later load through it
  is refused.
- **S3 Addresses are evaluated once.** In either address, a subtree with a side effect, and an integer-typed
  read of memory (a load of anything but a register or a plain symbol), is hoisted to a fresh register before
  the first store: the destination's first, then the source's, each in operand order; only that subtree, since
  a register holding a whole address is a pointer register, which the prover refuses after a call. The rest is
  cloned per leaf (the prover refuses a node with two evaluated parents); a pointer-typed read stays in the
  clone, because only a pointer-leaf store changes a pointer cell and a read through that cell is then refused.
  The statement is left alone if either address holds `?:`, `&&`, `||`, a comma or `va_arg` outside a subtree
  that is hoisted whole (a pure one too: `a[c ? 0 : 1] = *s`), if a cloned node has more than 8 operands, or
  if a hoisted subtree yields neither an integer nor a pointer.
- **S4 Bookkeeping.** The pass appends nodes, replaces statements in the block vectors and keeps the graph's
  statement count (`adj`) and register tags as `check` expects them; it edits no existing node. Each statement
  the pass pushes takes the replaced statement's position, root register and sequence flag; a hoist is tagged
  with its own register, unsequenced. A local initialiser becomes the declaration without its initialiser, then the stores.

## End-state fit

| Change | Where | Replaces | Deletes |
|---|---|---|---|
| the split: leaf walk (count, then emit), hoist-or-clone, the two rewrites | new `src/c/prove_split.c` (258 lines), called first in `run_prove` | the refusals of the Goal for the shapes of S1 | nothing |
| `cfg_clone`, `cfg_newn`, `cfg_tag`, `cfg_reg_node`, `cfg_reg_load` | `tcfg.c`, `tcfg_int.h` (`tcfg.c` 1065 to 1067 lines, outside the size guard) | five statics, renamed and exported | nothing |
| scans over live nodes (j1) | `prove_scan.c`, `prove_run.c` (`inherit`), `prove_int.h` (`live_node`) | nine loops over `e->nodes` | the 4-line `live` marking in `seq_mark` (`prove_pois.c`), moved to `analyse` |
| tests | new `tests/prove/struct_copy.c`; a `tests/run.sh` row for flag independence; regenerated `call_unused_local`, `field_refuse`, `init_ptr`, `obj_init_mem`, `obj_refuse`, `path_refuse`, and with j1 `pp_store`, `unseq_reg` (its comment on dead copies rewritten) | | |
| guard | none new: the pass creates no array and no cell (`j_creators` covers `prove_*.c`) | | |

## Tasks

- **T1 The split.** `prove_split.c` and the exports, as `fa` with S1's `FF_BITFIELD` test. `tests/prove/struct_copy.c`, true and false twin
  each: through a window both ways and at an unknown index; overlap, self-copy, `a[i] = a[j]`; a nested record;
  `_Bool`, enum, mixed widths; 65 members; a local initialiser then either side modified; a local nothing
  names; a loop that copies, with a `requires` on the destination leaf's entry value, read after the loop; a
  destination address with a side effect; with the state pinned by a guard (`if (a[0].i != 0 || s->i != 1 ||
  s->j != 7) return 1;`), a destination and a source address that read a member the copy writes
  (`a[a[0].i & 3] = *s`, `p[p->n] = *s`, a local array, an array member); a member read at another width before
  and after; a pointer member first, middle, last and alone; a load through a copied pointer, through a window
  and at a loop head (refused); an alias bound before the copy (proves); a pointer read in each address that
  the copy overwrites (refused); each operand form of S1, a register-rooted lvalue and control flow in an
  address (left alone); every record refusal of S1 including an empty record, `int :0`, `volatile` two records
  deep and `int *volatile`. Checks that can fail: the `tests/run.sh` row runs that file under each of
  `--dump-cfg`, `--verify-cfg`, `--dump-asm` and compares verdict lines with the plain run; every non-prove row
  of the suite unchanged; corpus verdict lines equal to `fa`'s (`rv/e1/screv3/fin/out`), except where `int :0` is now refused; the round-3 generators
  (`rv/e1/screv3/fin/fuzz3.py`), 20 seeds each, 0 false proofs against gcc.
- **T2 Live scans** (only with j1), as `fb` less `fa`, its own commit. Check: corpus goal lists equal T1's;
  the commit lists the 4 functions and the two goldens that change.
- **T3 Close.** `PARKED.md`: trim the struct-copy clauses of "Struct fields `--prove` does not model", "Local
  objects beyond L1" and "Array members `--prove` still refuses"; add rows, each with a trigger: a copy inside
  an expression; the 7 functions (a pointer leaf's stale cell); a struct assigned a call's result or a compound literal (6 of
  the survey's 96, `docs/PROVE_CORPUS.md` "g3"); `memset` and `memcpy` of a record; an array member in a
  copied record; the S3 refusals; the segfault on `tests/prove/call_void_cond.c` under the three dump flags
  (HEAD too). Rules to `docs/PROVE_OBLIGATIONS_DESIGN.md`, Measured to `docs/PROVE_CORPUS.md`. Mutation sample,
  each failing a golden: the integer-read hoist removed; the side-effect hoist removed; the whole address
  hoisted; each `volatile` test removed; the statement test, the register-root test and the control-flow test
  removed; the split run for a packed record and for a bit-field; with j1, `live_node` always true. Gate
  through `run.ps1`; one whole-branch review; `status: done`.

## Review log

Four rounds, twelve Sonnet reviewers; rounds 1 to 3 each had a cut-only or consistency reviewer.

- Round 1 (on a draft that recommended the in-prover copy): about 200 new probes, no false proof; two rules the
  code needs missing from the text; a false guard claim; 90 lines cut; a 165-line spike of the split equal to
  the in-prover copy on integers, which reversed the recommendation.
- Round 2 (on the split): two reviewers independently found the spike's false proof and its fix (S3); one built
  the split as the prove consumer's first step and passed the flag and suite checks (S4); the leftover-node
  defect (second Decide group); temporaries, a rule, a task and a Decide group cut; three wrong counts.
- Round 3 (the final shape built as `fa` and `fb`, then attacked): no false proof in about 60,000 generated
  functions and 150 new probes; j1 is not neutral to HEAD (now the reason for its Decide group); `record` and
  `add_read` stay refused; conditions S1 and S3 relied on but did not state; the hoist mutant fails no golden
  unless the state is pinned; Measured rewritten on the final trees.
- Round 4 (text against the trees, nothing built): S3's control-flow condition stated the wrong way round for
  a pure `?:`; S1 did not say how to see `int :0`; six wrong counts (the fuzz total, 22 and 27 of 97, ten
  loops, 16, 85, "function for function"); one Pro nothing measured, cut. Corpus tuples, function lists, line
  counts, flag and suite results recomputed and equal. No fifth pass was run on these corrections.
