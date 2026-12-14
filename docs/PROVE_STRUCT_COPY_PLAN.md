---
status: active
---

# `--prove`: a struct assigned by value is a store per leaf

Follows the g3 survey (`docs/PROVE_CORPUS.md`, "g3") and the window plan (`docs/PROVE_WINDOW_PLAN.md`, done).

## Goal

`*d = *s`, `d->m = s->m`, `a[i] = a[j]` and `struct T t = *p`, as statements, translate: every member of the
destination holds the source's value afterwards. Today the first three are refused "a field that is not one of
the pointer's integer arrays" and the last "a call, store or read through a pointer in an initializer element
that is not an integer"; a struct stored by value is the first refusal of 96 of the 100 definitions in the g3
survey. Before that, lowering stops leaving nodes that never run (T1), a fix of HEAD on its own.

## Decided (2026-12-13 and 14)

- **Mechanism: the split before the prover** (l1). The prove consumer first rewrites each record store
  statement into one store per leaf; the prover gains no rule. Lost to it: the in-prover copy (`sc2`: it
  restates the scalar store's rules, review found three of them missing, one a proved function with an
  unsequenced access) and the pointer-store rule (parked by T4: 11 more functions, 1346 against 1335, 7 of
  them the ones `sc2` translates and the split does not; its prototype refuses `(d->p = s->p) != 0`, which
  HEAD translates).
- **Dead nodes: lowering overwrites them** (m1). Every node no placed block reaches becomes a no-op at the end
  of lowering, so no consumer sees one and the prover's `live` set is deleted. Lost to it: scans that skip
  non-live nodes (same verdicts, keeps the set and nine filtered loops) and overwriting only the split's own
  store (leaves lowering's dead clones).
- **A call result as the source is built, with one declaration path** (o1): a declaration takes the
  assignment's temporary and leaf stores. Lost to it: refusing a call that names the declared local (two
  paths, +2 functions whose translation was not checked) and parking the source.
- **T1 may widen banner entry 7** (p1): the shapes are pinned as known false proofs and parked; a refusal for
  calls whose argument held control flow would leave the plain form false.

## Measured (2026-12-12 to 14, prototypes in WSL scratch `~/g2r4`; nothing built in the repo)

Corpus tuples are (translated, reaching, fully proved, proved goals, goals) of 3777 functions (`g4an`). No row
loses a function, or changes a goal list, of the row above it. Diffs, generators and probe files are kept in
`%LOCALAPPDATA%\claude-runs\cereal\2026-12-13-struct-copy-protos` (below "evidence"; diffs in `diffs/`);
trees under `~/g2r4/rv/e1/n`.

| Tree | Corpus | New code |
|---|---|---|
| HEAD | 1302, 1095, 355, 3711, 5486 | |
| T1 overwrite (`ovw/h3`, `h3_vs_head.diff`) | 1306, 1099, 355, 3728, 5518 | +68 -43 in eight files |
| T2 the split (`comb/c1`, `c1_vs_h3.diff`) | 1335, 1127, 356, 3892, 5801 | `prove_split.c`, 258 lines |
| T3 call result (`comb/c2`, `c2_vs_c1.diff`) | 1362, 1154, 375, 4191, 6123 | `prove_split.c` +116 -2 |

- **T1.** The 4 new functions (`call_pure`, `declared_of`, `fkids`, `by_pos`) had a dead original and a live
  clone that each made an allocation. 12 refusal texts change; the golden `unseq_reg` changes (two functions
  from unsupported to a not-proved bounds goal on a callee without a contract). Suite 2742 passed, 0 failed
  (HEAD 2741); `--prove --eval-sweep=24,1234` equal to HEAD's on 298 of 299 outputs, the last (`cfg/flow.c`)
  timing out in HEAD at 600 s and equal at 2400 s; 47 probe files, about 1400 functions against gcc: nothing
  proved that HEAD refuses or disproves except five true ones and the banner-7 shapes below.
- **T1 needs the refusal "a pointer register with no single allocation" decided after the fixpoint.** HEAD
  decides it inside `resolve_ptrs`, before the `make_addr`/`resolve_ptrs` loop can make the window a register
  waits for; `int *p = &d[(x > y) ? x : y].x` translated only because the dead original made that window
  early. Without the move, the overwrite refuses 8 probe functions HEAD translates (two of them proved).
- **T1 widens a documented false proof.** Two locals bound to two calls of one callee are distinct objects
  (banner entry 7; HEAD proves the false `al1` of `docs/PROVE_CALLRES_PLAN.md`, probe `r0f`). With the
  overwrite the same holds when the call's argument holds `?:`, `&&` or `||` (probes `r1f` to `r4f`: refused
  in HEAD, proved after T1).
- **T2.** On integer-only records the split translates what the in-prover copy does and one more function. Of
  the 100 surveyed definitions it translates 24.
- **S3's two hoists and its comma refusal are what keeps the split sound.** The mutant without the
  integer-read hoist and the one without the side-effect hoist each prove false claims, and neither fails a
  golden or the corpus; the alias generator (T2) finds both (16 and 19 functions on seeds 1 to 32). Without
  the comma refusal `d[(100 / k, k = 1, 0)] = d[2]` is proved (the store is hoisted before the division; probe
  `cm2`, found by round 5, corpus and goldens equal). The refusal on `?:`, `&&`, `||` never fires after
  lowering; the 8-operand limit and the `va_arg`, hoisted-type and empty-record refusals change no verdict
  (the prover refuses those itself; an empty record is zero stores). Run for every consumer, the split makes
  the evaluator trap on a copy of a record with an uninitialised member, so it stays in the prove consumer.
- **No other false proof found in the split**: the alias generator on seeds 1 to 32, 8901 functions per tree
  under four alias classes against gcc with ASan and UBSan, 1096 fully proved on the split; before it 72
  seeded runs (32,400 claims), about 30,000 more functions and about 550 hand probes with distinct buffers.
  Limits: the generator emits no call, no comma and no dead node; 20% of the proved functions are violated
  when parameters overlap, which the banner's first assumption excuses as read here (d == s, s == d + k, an
  int pointer into a record).
- **T3.** The first prototype had three false proofs, each found by a different means: an address read hoisted
  before the call (generator), a lost unsequenced goal for `d[i] = mk(i++)` (hand probe), and
  `struct R t = f(&t, x)` proved from the callee's `ensures p->i == 0` because the declaration path wrote no
  leaf (skeptic; no generator emits that shape). After the first two fixes: no false proof in 15,000 generated
  functions (1,747 fully proved of the first 11,400) and about 240 hand probes; the third was checked on the
  corpus and about 130 probes. It has two forms: refuse a call that names the declared local (the table's
  row), or give the declaration the assignment's path (C1 as written, tree `callres_v/t4`; 1360, 1152, 375,
  4189, 6116: `ev_add_data` and `lsp_cdiags_copy` then stop at a pointer leaf). 16 mutants: 12 fail the draft
  golden, one fails only a probe (`stores_first`), three fail nothing (`no_pun` changes text only;
  `no_args_post` and `decl_keeps_init` unexplained).
- **The three compose** (`comb/c1`, `c2`, built from the three prototypes without a conflict): tuples and goal
  lists equal to the separate prototypes' (three refusal texts differ, by N2); suite 2737 passed, 7 failed,
  the 7 being the goldens T2 regenerates; alias seeds 1 to 8 without a false proof; `--verify-cfg` without a
  finding on 1151 test files; verdict lines identical under `--prove` alone and with each of `--dump-cfg`,
  `--verify-cfg`, `--dump-asm` on 190 files (`call_void_cond.c` segfaults in HEAD under all three). Without
  the overwrite after the split, `path_refuse` and `pp_store` fail. `c1` still has the refusals and the limit
  S3 drops, and S1's leaf count.

## Rules

- **N1 Unplaced nodes are no-ops.** At the end of lowering (`tast_cfg`, after the mark, before every consumer)
  each node no placed block reaches is overwritten: `TO_NOP`, no kids; ids stay. The split, which adds nodes
  after lowering, is followed by the same overwrite. Every scan and walk over `e->nodes` is then over nodes
  that run, and the prover keeps no live set.
- **N2 A refusal waits for the fixpoint.** "a pointer register with no single allocation" is decided once,
  after the `make_addr`/`resolve_ptrs` loop in `scan_nodes`, never inside `resolve_ptrs`.
- **N3 Mid-body entry is read from the graph.** `nobind` is "the function has a label" (`labs.len > 0`); the
  pre-pass over label, case and default nodes goes. Those nodes are never placed, so N1 blanks them, and with
  the pre-pass kept `nobind_skip` is proved falsely. A switch needs no clause: the prover refuses every one.
- **S1 What is split.** A block statement that is a store of record type whose right side is a load of an
  lvalue, or a record local whose one initialiser is such a load. A copy that is an operand (cast to void,
  `?:`, a chained assignment, an initialiser list element) is not a statement and is left alone, as is one
  with an lvalue rooted in a register. The record is complete, not a union, packed or variably modified, and
  every member at any depth is an integer, a pointer, or such a record; no bit-field, named or not (test
  `FF_BITFIELD`, not `width`: `int :0` has width 0); no member, and neither lvalue's type, is `volatile` or
  `_Atomic` (tested before recursing). Anything else is left as it is and refused as today.
- **S2 One store per leaf.** `dst.leaf = src.leaf` in member order, pointers included, no temporaries and no
  cap: each leaf is its own array, read once and written once, and C allows only exact overlap or none
  (6.5.16.1p3; a cast view that overlaps partly is refused as today), so `a[i] = a[j]` and `*p = *p` need no
  ordering rule. A pointer leaf is HEAD's pointer-field store: the cell goes stale and a later load through it
  is refused.
- **S3 Addresses are evaluated once.** In either address, a subtree with a side effect (a `va_arg` is one),
  and an integer-typed read of memory (a load of anything but a register or a plain symbol), is hoisted to a
  fresh register before the first store: the destination's first, then the source's, each in operand order;
  only that subtree, since a register holding a whole address is a pointer register, which the prover refuses
  after a call. The rest is cloned per leaf (the prover refuses a node with two evaluated parents), with any
  number of operands (a vector, no `alloca`); a pointer-typed read stays in the clone, because only a
  pointer-leaf store changes a pointer cell and a read through that cell is then refused. The statement is
  left alone if either address holds a comma outside a subtree hoisted whole: a hoist would move an effect
  before the comma's left operand.
- **S4 Bookkeeping.** The pass appends nodes and replaces statements in the block vectors; it edits no
  existing node. Each statement it pushes takes the replaced statement's position, root register and sequence
  flag; a hoist is tagged with its own register, unsequenced. A local initialiser becomes the declaration
  without its initialiser, then the stores. `check` runs before the prove consumer, so nothing verifies the
  graph's statement count (`adj`) after the split, and the pass does not maintain it.
- **C1 A call result as the source** (T3). `dst = f(args)` and `struct T t = f(args)`, the call being the
  whole source: the call stays as an expression statement, its result is a fresh record local the call leaves
  free, and S2 copies it into the destination; a declaration becomes the declaration without its initialiser,
  the call, the stores. An assignment is left alone when the destination holds a memory read other than a
  local or symbol load, an effect, `?:`, a comma or `va_arg` (the callee may run before or after it), or an
  argument holds a store, an increment, an intrinsic, asm, a statement expression, `?:`, `&&`, `||`, a comma
  or `va_arg` (HEAD owes an unsequenced goal there); both forms for the records S1 leaves alone. A call that
  is indirect, unprototyped or variadic is refused by the call rule as today. A record call as a statement
  (`mk(x);`) is accepted as a discarded result.

## End-state fit

| Change | Where | Replaces | Deletes |
|---|---|---|---|
| overwrite of unplaced nodes (`cfg_compact`, static), the verify-cfg line "N node(s) neither placed nor a no-op" | `tcfg.c` (`tast_cfg`, `run_prove`, `check`) | nothing | the prover's `live` field, its marking and four tests, `seq_live`, the `seq_dead` guard on it, `bind_local`'s first-declaration return, the label pre-pass |
| the split: leaf walk, hoist-or-clone, the two rewrites; with T3 the call-result source | new `src/c/prove_split.c`, called first in `run_prove` | the refusals of the Goal for the shapes of S1 (and C1) | nothing |
| `cfg_clone`, `cfg_newn`, `cfg_tag`, `cfg_reg_load`, `cfg_set_stmt` (the register store `reg_set` builds, shared with the split's hoist) | `tcfg.c`, `tcfg_int.h` | statics, renamed and exported | nothing |
| tests | new `tests/prove/dead_window.c`, `struct_copy.c`, with T3 `struct_call.c`; new `tests/fuzz_alias.py` beside `fuzz_gcc.py`; a `tests/run.sh` row for flag independence; regenerated `unseq_reg` (T1), `call_unused_local`, `field_refuse`, `init_ptr`, `obj_init_mem`, `obj_refuse`, `path_refuse`, `pp_store` (T2) | | |
| guard | the verify-cfg line: the mutant "nodes without kids are not overwritten" (`var_m1b`) fails three `tests/cfg` goldens and `eval_sweep` through it, and no prove golden. No array or cell is created (`j_creators` covers `prove_*.c`) | | |

## Tasks

- **T1 Overwrite, on HEAD, before the split; two commits.** First N2 with `tests/prove/dead_window.c`
  (evidence `fix.diff`; the test passes before and after and fails once N1 lands without N2; no golden
  changes). Then N1, N3 and the deletions of End-state fit, as `n/ovw/h3` less the switch clause and the
  root-tag clearing (no verdict or goal list changes; without the switch clause 20 corpus functions with a
  switch name "a switch, computed goto or open block" as their refusal instead of an earlier one, so later
  text comparisons use `out/x_t1`), with `unseq_reg` regenerated. `r0f` to `r4f`
  (evidence `probes/ovw_v/v4.c`) join `unseq_reg.c` as pins of banner entry 7, expected proved. Checks that
  can fail: Measured T1's suite, corpus (`out/n_ovw_v_h3`) and eval-sweep results reproduce. Docs: the
  "Dead-clone hazard" paragraph of `docs/PROVE_CALLRES_PLAN.md` and line 85 of `docs/PROVE_UNSEQ_PLAN.md` get
  a pointer to this plan (the hazard is gone; `PARKED.md` has no such row).
- **T2 The split.** `prove_split.c` and the exports, as `n/comb/c1` with S1 and S3 as written here: the
  `FF_BITFIELD` test, no leaf count, no control-flow, `va_arg` or hoisted-type refusal, a vector for the operands (evidence `s4_vs_c1.diff`: the control-flow refusal gone, the comma
  refusal kept, the operand list dynamic but with `alloca`, which the repo does not use; the leaf-count, `va_arg`
  and hoisted-type cuts are `cut_f`, `cut_g` and `cut_h_vs_c1.diff`).
  `tests/prove/struct_copy.c`, true and false twin each unless a verdict is named: through a window both ways
  and at an unknown index; overlap, self-copy, `a[i] = a[j]`; a nested record; an empty record; `_Bool`, enum,
  mixed widths; 65 members; a local initialiser then either side modified; a local nothing names; a loop that
  copies, with a `requires` on the destination leaf's entry value, read after the loop; a destination address
  with a side effect (`d[k++ & 3] = s[3]`, claim on `k`); with the state pinned by a guard
  (`if (a[0].i != 0 || s->i != 1 || s->j != 7) return 1;`), a destination and a source address that read a
  member the copy writes (`a[a[0].i & 3] = *s`, `p[p->n] = *s`, a local array, an array member); a member read
  at another width before and after; a pointer member first, middle, last and alone; a load through a copied
  pointer, through a window and at a loop head (refused); an alias bound before the copy (proves); a pointer
  read in each address that the copy overwrites (the source side is refused; the destination side proves
  under the distinct-objects banner); a comma in an address, `cm1` and `cm2` of evidence
  `probes/rev5/cm.c` (refused); `va_arg` and a record-typed call in an address (refused by the prover); each
  operand form of S1 and a register-rooted lvalue (left alone); every record refusal of S1 including `int :0`,
  `volatile` two records deep and `int *volatile`. `tests/fuzz_alias.py` (evidence `alias/alias.py`). Checks
  that can fail: the `tests/run.sh` row runs `struct_copy.c` under the three flags and compares verdict lines
  with the plain run; every non-prove row of the suite unchanged; corpus verdict lines equal to
  `out/n_comb_c1`, except where `int :0` is now refused and an empty record translates; `fuzz_alias.py` seeds
  1 to 32 with no false proof, and at least one on each of the two hoist mutants (run at close and on a change
  to `prove_split.c`, about 5 minutes a seed, not in the suite).
- **T3 Call result**, as `n/comb/c2` with the declaration path of `callres_t4_vs_t3.diff`: C1,
  `tests/prove/struct_call.c` (evidence `callres/struct_call.c`, 45 cases, regenerated on the result, plus
  `x01`, `x02`, `y3`, `y4` of `callres/v3.c` and `v4.c` and probe `r2` of `callres/p8.c`, which fails
  `stores_first`). `fuzz_alias.py` gains the body shapes of `callres/gen4.py` and `gen7.py` (record-returning
  callees with contracts, call-first twins) and a callee given the destination's or the declaration's own
  address. Delete what `no_args_post` and `decl_keeps_init` mutate if no probe needs it. Checks: corpus equal
  to `out/n_callres_v_t4`; the generator finds the three first-prototype false proofs on their trees
  (`callres_t0_vs_cmpo.diff`, `callres_t3_vs_cmpo.diff`) and none on the result.
  Generator reach (review of T3): the shapes that discriminate by a destination read from memory (`cq`, `memread_dst`) and
  `cc++` can prove only on integer-only record types (seeds 7, 8, 15, 16, 23, 24, 31, 32: seed mod 8 equal to 0 or 7), so
  the T3 check runs those eight seeds; the hoisted-address mutant (tree `m_a2`: `!sp_inert` removed from the `sp_callres`
  guard, the destination rebuilt before the call) is found on seed 7 (`V48_0`, `V48_7`). `order_refused` in `struct_call.c` is
  the second guard for that class.
- **T4 Close.** `PARKED.md`: trim the struct-copy clauses of "Struct fields `--prove` does not model", "Local
  objects beyond L1" and "Array members `--prove` still refuses"; add rows, each with a trigger: a copy inside
  an expression; the pointer-store rule (evidence `gen3_vs_fb.diff`, +77 -1; open: the value-used assignment,
  no aliased-target probe); a compound literal as the source;
  `memset` and `memcpy` of a record; an array member in a copied record; a comma in a split address; banner
  entry 7 reaching calls with `?:` arguments (the row of 45fb898 covers it). The segfault on
  `tests/prove/call_void_cond.c` under the three dump flags (HEAD too) gets no row: it is fixed after this
  plan closes (request q5, 2026-12-14). Rules to `docs/PROVE_OBLIGATIONS_DESIGN.md`; Measured to `docs/PROVE_CORPUS.md`, with
  the next first refusals under the split (`memset`/`memcpy` of a record 130, a call result 104, by value 17,
  compound literal 16, pointer leaf 15). Mutation sample, each failing a named `struct_copy.c` or `struct_call.c` case by verdict:
  the whole address hoisted; the comma refusal removed; each `volatile` test removed; the statement test and
  the register-root test removed; the split run for a bit-field; the overwrite after the split removed (fails
  `path_refuse` and `pp_store`); the destination-inert and plain-arguments tests of C1 removed; the
  declaration without leaf stores. Known unpinned (review of T2): the non-integer test in `sp_leaves` and
  `TO_VA` in `sp_effect` fail no golden, and the packed and union tests fail only on refusal text; T4 adds a
  case for each or records why none can exist. An empty-record copy emits no stores, so it drops the bounds
  goals of its addresses (note in the design doc). Gate through `run.ps1`; one whole-branch review;
  `status: done`.

## Review log

Five rounds of Sonnet reviewers, a cut-only or consistency reviewer in rounds 1 to 3 and 5; between rounds 4
and 5 a survey with follow-up prototypes (2026-12-13, sixteen researchers and skeptics), the source of Decided
and Measured. Round 1 reversed the in-prover copy for the split. Round 2 found the spike's false proof (S3)
and the leftover-node defect. Round 3 found that skipping dead nodes is not neutral to HEAD. Round 4 corrected
S3's control-flow condition. The survey's skeptics refuted "no false proof" for the first call-result tree
(`f(&t)`), found the banner-7 widening and showed three "fuzz clean" claims vacuous. Round 5 (this text
against the trees): the comma false proof, which reversed "drop the comma refusal"; the switch clause, the
leaf count, the `va_arg` and hoisted-type refusals, the root-tag clearing and a second `check` cut as dead;
six wrong counts. No sixth pass was run on these corrections.
