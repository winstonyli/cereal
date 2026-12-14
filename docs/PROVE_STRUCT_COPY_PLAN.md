---
status: done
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
  lowering; the 8-operand limit and the `va_arg` and hoisted-type refusals change no verdict
  (the prover refuses those itself). The empty-record refusal does: zero stores drop every goal of the addresses (the whole-branch review,
  2026-12-14), so it is back (`!nl`). Run for every consumer, the split makes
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

N1 to N3 (unplaced nodes, the refusal after the fixpoint, mid-body entry), S1 to S4 (the split) and C1 (a call
result as the source) are stated in full in `docs/PROVE_OBLIGATIONS_DESIGN.md` section 13; the other sections of
this plan cite them by those names.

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
  to `prove_split.c`, about 3 minutes for seeds 1 to 32, not in the suite).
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
  `tests/prove/call_void_cond.c` under the three dump flags (HEAD too) gets no row: it was fixed after this
  plan closed (q5, 2026-12-14: `rebuild` in `tcfg.c` yields no node for an operator over a void `?:`; `tests/cfg/void_cond.c`). Rules to `docs/PROVE_OBLIGATIONS_DESIGN.md`; Measured to `docs/PROVE_CORPUS.md`, with
  the next first refusals under the split (the figures are in `docs/PROVE_CORPUS.md`, which says which are reproducible). Mutation sample, each failing a named `struct_copy.c` or `struct_call.c` case by verdict:
  the whole address hoisted; the comma refusal removed; each `volatile` test removed; the statement test and
  the register-root test removed; the split run for a bit-field; the overwrite after the split removed (fails
  `path_refuse` and `pp_store`); the destination-inert and plain-arguments tests of C1 removed; the
  declaration without leaf stores. Known unpinned (review of T2): the non-integer test in `sp_leaves` and
  `TO_VA` in `sp_effect` fail no golden, and the packed and union tests fail only on refusal text; T4 adds a
  case for each or records why none can exist. An empty-record copy emits no stores, so it dropped every goal
  of its addresses: refused after the whole-branch review (design doc, S2). Gate through `run.ps1`; one whole-branch review;
  `status: done`.

## Mutation sample (T4, 2026-12-14)

Each mutant is a copy of the final tree of q5 (2026-12-14, after `71ac75a`) with one edit to `src/c/prove_split.c` (line numbers of that
tree; `tcfg.c` for the overwrite), run against `struct_copy`, `struct_call`, `path_refuse`, `pp_store` and `dead_window` as `tests/run.sh`
runs them. Verdict means the function's line changes between proved, not proved and unsupported; a change of refusal text alone is not
one. The first run of the table was on the tree at 1884777 (T4); q5 re-ran every row on the current code (the rewritten `sp_leaves`, the
shared `sp_stores`, the register refusal and the empty-record refusal of `d9d663c`), and added the last three rows.

| Mutant | Edit | Fails by verdict | Text only |
|---|---|---|---|
| whole address hoisted | l.118: hoist every dirty subtree, not only an effect or memory read | `eff_*`, `dadr_*`, `sadr_*`, `paddr_int_*` (proved to refused: a pointer register), `order_call_first_t`, `order_call_first_g` | `cm1_refused`, `cm2_refused`, `rt_*`, `va_*` (`_refused`) |
| comma refusal removed | l.125-128 deleted | `cm1_refused`, `cm2_refused` (refused to 7 proved) | |
| volatile record member | l.45 `sp_q(L, f->ty) \|\|` dropped | `rf_vol_record_member_refused` (refused to translated) | |
| volatile leaf | l.49, `sp_q` of a leaf dropped | none | `rf_vol_member`, `rf_vol_deep`, `rf_vol_ptr`, `rf_atomic`, `rf_init_vol` (`_refused`) |
| volatile source lvalue | l.189, source type test dropped | `rf_vol_source_refused` | |
| volatile destination lvalue | l.192 | `rf_vol_lvalue_refused` | |
| volatile result of C1 (destination) | l.266 | `volatile_refused` (`struct_call.c`) | |
| volatile record type of a declaration | l.189, `sp_q(ty)` dropped | none | none in these files (the `vol_decl` probe changes text) |
| volatile record type, C1 declaration | l.264 | none | none |
| statement test | l.303 `TO_STORE` test dropped | `discard_t`, `discard_f` (`struct_call.c`: proved to refused) | |
| register root, source | l.192 | none | `reg_src_left`, `reg_init_left`, `cond_refused` |
| register root, destination | l.192 | none | `reg_src_left`, `reg_init_left` |
| register root, both | l.192 both | none (`reg_empty_*` no longer fail: an empty record is refused by `!nl`) | the three above |
| register root, C1 | l.266 | none | `cond_refused` |
| bit-field | l.42 `if (0)` | `rf_bitfield_refused`, `rf_zero_width_refused` | |
| overwrite after the split removed | `tcfg.c` l.1069 | `path_refuse` `copy_inner`, `pp_store` `copy`, 10 functions of `struct_copy` (`alias_*`, `paddr_dst_*`, `paddr_int_*`, `ptr_alone_*`, `ptr_first_*`), 33 of `struct_call` | |
| C1 destination-inert | l.266 `!sp_inert` | `order_refused`, `order_effect_refused`, `ptr_read_refused`, `ptr_read_idx_refused`, `cond_dst_mem_refused`, `cond_dst_post_refused` | |
| C1 plain arguments | l.266 `!sp_plain_args` | `args_refused`, `args_store_refused` | |
| declaration without leaf stores | l.201 and l.288 `decl ? 0 : nl` | `self_i_f`, `self_ij_f`, `self_off_f`, `self_copy_f` (not proved to proved: false proofs), `init_dst_true`, `init_src_true`, `unnamed_true`, `unnamed_false` | |
| non-integer leaf | l.49, type test dropped | none: float, double, `_Complex`, `__int128`, vector, array-member leaves all refuse the same text | none |
| `TO_VA` in `sp_effect` | l.78 | none (an empty record is refused by `!nl`, so `va_empty_refused` no longer fails it) | none |
| packed | l.37 `RF_PACKED` | `rf_packed_member_refused` (a packed member of a plain record) | `rf_packed_refused` |
| union | l.37 `RF_UNION` | `rf_member_union_refused` (refused to translated) | `rf_union_refused`, `rf_init_union_refused` |
| register refusal in `sp_inert` (`d9d663c`) | l.221 `k != TO_SYM && k != TO_REG` | `cond_dst_mem_refused`, `cond_dst_post_refused` | |
| register refusal in `sp_plain_args` (`d9d663c`) | l.243 `TO_LOAD` of a `TO_REG` dropped | none: no golden of the five files, and none in all 192 `tests/prove` goldens, changes (`cond_arg_post_refused` stays refused with the same text); fuzz seeds 4, 7, 8, 15 find no false proof | none |
| empty-record refusal `\|\| !nl` (`d9d663c`) | l.67 `\|\| !n` dropped, callers let an empty list through | `empty_div_refused`, `empty_false`, `empty_true`, `empty_unseq_refused` | `va_empty_refused` |

Deletion candidates (reported, not deleted): a clause is one when no input changes a verdict without it, because the prover refuses the
same shape itself or the split never sees it.
- The leaf `sp_q` test (l.52): a leaf store's field node carries the leaf's own type, and `field_chain` refuses a volatile or atomic one
  (`prove_scan.c:69`, `qual_why`, l.7). Text only on five goldens.
- The record-type `sp_q(ty)` tests for a declaration (l.164, l.244): `obj_shape` refuses a volatile or atomic local object
  (`prove_scan.c:129`), so the declaration is refused either way ("the object t of a type outside the subset").
- The non-integer test (l.52): a float, complex, vector, `__int128` or array leaf has no integer array, and `farr_of` refuses with the
  same text (`prove_state.c:136`); the shapes tried are in `struct_copy.c`'s `rf_float` and `rf_array` and the probe set of 2026-12-14.
- `sp_in_reg` on the source, on the destination, and on C1's destination, each alone: a register of record type stays in the placed
  nodes (the statement that fills it is itself left alone or split into field stores of that register), and the scan refuses any register
  that is neither integer nor pointer (`prove_scan.c:463`, `prove_vc.c:360`). Only the pair, with an empty record, changes a verdict
  (`reg_empty_*`); C1's own test cannot (an empty record is refused there, `!nl`, and a non-empty register stays).
- `TO_VA` in `sp_effect` and the packed and union tests change a verdict only on the shapes the new cases name.

Closed as kept: text (q5, 2026-12-14): none of these candidates is deleted; each changes only which refusal the user reads and keeps the
split from emitting stores the prover then refuses for a less direct reason.

## Closed (T4, 2026-12-14)

Suite 2752 passed, 0 failed (run `2026-12-14-t4-suite`); corpus unchanged at 3777 functions, (1360, 1152, 375, 4189, 6116) (`out/x_t4`
against `out/x_t3fix`: nothing lost, no goal list changed); `fuzz_alias.py` seeds 1 to 32 on the final binary: 14,591 functions, 1,149
fully proved (48 of them call-result bodies), no false proof. Teeth: the integer-read hoist removed finds false proofs on seeds 7 (2)
and 8 (2), the side-effect hoist removed on 7 (4) and 8 (1), C1's destination-inert removed with the destination rebuilt before the call
(`m_a2`) on 7 (`V48_0`, `V48_7`), plain arguments removed on 4 (`V57_0`, `V57_3`), a declaration without leaf stores on seeds 4, 7, 8, 15
and 16 but not on seed 1 (the plan's earlier seed). Gate `2026-12-14-t4-gate`: globals "37 mutable globals, all allowed", run "2752
passed, 0 failed", verify dg 2 / c-c++-common 1 / cpp 0 differ, san "2749 passed, 0 failed" and "findings 0", callgrind 3,801,400,318
(header 3.801G), exit 0. The mutation table above is the T4 sample; four pinned-by-text clauses got verdict cases
(`rf_vol_record_member_refused`, `rf_packed_member_refused`, `reg_empty_*`, `va_empty_refused`, `discard_*`), the rest are the deletion
candidates listed there. Left to the main session: the whole-branch review and `status: done`.

Re-run after the whole-branch review fix (`d9d663c`), the void `?:` fix and the `prove_split.c` cleanups (q5, 2026-12-14, tree `71ac75a`):
suite 2759 passed, 0 failed (run `2026-12-14-q5-suite`; 2752 plus the `tests/cfg/void_cond.c` golden and the six `call_void_cond.c` flag
rows); corpus `out/x_q5` against `out/x_t4fix`: 3777 functions, (1360, 1152, 375, 4189, 6116), `cmpdir` 0 changes of any kind (refusal
text included); `fuzz_alias.py` seeds 1 to 32 on the final binary (run `2026-12-14-q5-fuzz-32`): 32 seeds ran, 14,612 functions, 1,150 fully
proved (51 of them call-result bodies), no false proof (the first run, `2026-12-14-q5-fuzz`, lost seed 11 to two `int cv` declarations
in one generated body; the two shapes now exclude each other); the mutation sample above was re-run on the current code (the table's rows are current); gate `2026-12-14-q5-gate`:
globals "37 mutable globals, all allowed", run "2759 passed, 0 failed", verify dg 2 / c-c++-common 1 / cpp 0 differ, san "2756 passed,
0 failed" and "findings 0", callgrind 3,800,805,670, exit 0 (another session's `prove` jobs were running on the machine during it).
Unpinned (found by the sample): the register test in `sp_plain_args` fails no golden and no fuzz seed tried (4, 7, 8, 15), so it is a
deletion candidate only a new case or a proof of redundancy can settle. Settled 2026-12-14: deleted. The destination test covers every
shape it guarded (design doc section 13, C1), and it over-refused `t = mk(c ? 1 : 0)`; the weak false twins `paddr_dst_false` and
`paddr_int_false` were rewritten the same day so that only their `ensures` fails (they now turn proved under a mutant that drops the
last leaf store; `unnamed_false` and `ptr_alone_false` keep their text, since their bounds goal is the property).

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
