---
status: done
---

# `--prove`: objects that may alias share one memory

Follows the q2 survey of banner entry [7] and the pick r1 "Classes, all objects" (2026-12-14). The candidate was
built and measured as one tree on repo HEAD c6a4758, kept in WSL until T4 closes: `~/g2r4/r6/final`
(`final_src.diff`, `final_tests.diff` against HEAD) and, for T1, `~/g2r4/r4/fin/t1a.diff` and `t1b.diff`. T3's
source change is the difference between `~/g2r4/r4/fin/t1/src` (HEAD with T1) and `final/src`. From the test
diff take the `.c` files only, without `slot_span.c` and `slot_stride_true.c` (they kill no mutant), and
regenerate every `.expected`; drop `tests/lsp/*/.cereal`.
Banner entries are numbered as `assume_txt` in `src/c/prove_run.c` indexes them, from [0].

## Goal

A proof no longer rests on "an object a call returns, or a pointer field or element holds, is distinct from every
other object". Today each allocation has its own SMT arrays, so a store through `id(a)` cannot reach `a`; ten
claims in five goldens are proved although gcc shows each false. After this plan they are "not proved (sat)" with
a witness, entry [7] is gone, and entry [6] says only what the model still assumes.

Not goals: one memory read at two integer widths (needs byte-level memory), pointer cells keyed by address, a
contract word for a fresh result. Each is parked below.

## Evidence

A probe is a C function with a gcc `-O0 -fno-strict-aliasing -DTRUTH` harness whose callees return any pointer
their contract allows. A false proof is a claim proved (all goals, or its `ensures`) that gcc shows false.

| build | hand probes (153) | random (3200) | corpus tuple | suite |
|---|---|---|---|---|
| HEAD c6a4758 | 72 | 169 + 167 + 77 | (3777,1360,1152,375,4189,6116) | |
| candidate | 10 | 0 | (3777,1360,1152,375,4213,6161) | 2772 passed, 0 failed |

The tuple, the goldens and the suite are of the combined tree. The probe and random columns were measured on its
two halves (classes with the two-level array; call rule, alignment and banner), which gave identical per-function
summaries; T3 reruns both sets on the whole.

- The ten left are on HEAD too: a pointer field changed through another struct type or view (p58 p59 c01 v01
  v02), one memory at two widths or through a pointer misaligned by a cast (p70 p71 p72 p90), and span_f (two
  parameters that are halves of one array, which entry [0] excludes). The call and loop probe files add one
  family, a call that re-points a pointer field. Entry [6] names all three.
- Goldens: 28 verdict lines change in 5 files (`path_cycle` self_cycle; `pp_load` twice, twice_copy; `ptr_elems`
  alias_param; `struct_copy` alias_proves, paddr_dst_true, paddr_dst_false; `unseq_reg` r0f to r4f). The two
  `paddr_dst` functions become refused ("a pointer read after the function may have re-pointed it"), a precision
  loss; the other ten are the false proofs.
- Corpus against HEAD: 91 changed verdict lines (46 new "unsequenced access" goals, 43 count lines, 2 lost).
  One function loses proofs: `srcmgr_add_linemap`, 2 goals, because `realloc`'s result may be `f->nlinemap`
  under contracts alone. Nothing is lost in translated, reaching or fully proved.
- An existing HEAD defect surfaced: the term store is a DAG, but six walkers and the printer recurse as over a
  tree. `~/g2r4/r4/fin/cost/ch_p1s32.c` (32 increments of `a[1]` through an `int *`) gets no answer from HEAD in
  20 s and takes 0.3 s with T1.

## Design

**Searched:** per-type class key (removed: views of another sign, windows and record-against-plain arrays stayed
false proofs in spike r1; width classes delete the key); pairwise disjointness facts (removed: "unknown" from 5
parameters in spike r2; slots need none); a 128-bit flat index, and a 64-bit one with a length fact (removed:
each loses two quantified-loop proofs HEAD has, and the second assumes objects under 2^47 bytes); a z3 option,
`smt.relevancy 0` (removed: it trades two loop proofs for two others); one 64-bit array per fixed slot plus one
for free space (not built: at SMT level it searches up to 12 times slower than the flat index; it is the parked
lead for search cost); a two-level array for every field array (removed: `copy_int`'s invariant goes unknown);
`class_bases`, `stride_of`, `same_holders`, `held` as functions and `FArr.rep` as a field (removed by review
round 2: one caller each, or derivable from `cmask`); a class gate by use and the spikes' env switch (removed: no
verdict depends on either); banner entry [7] and bit 128 (removed: nothing is assumed of a call result; one kept
across loop iterations is already refused by `stale_carried`).

1. **A class is an integer width.** Every integer leaf array of one width (8, 16, 32, 64 bits), whatever its
   record, field, sign or window, is one SMT array per width once a free allocation (a call result, or an object
   a pointer field or element holds) has an integer of that width. `Ctx.cmask` holds the class widths; `farr_of`
   returns the first field array of a class width.
2. **An address is a slot and a unit offset.** A class array has sort `(Array slot32 (Array idx64 bv_w))`
   (`PS_ARR2`). `aaddr` returns `Addr {slot, idx}`, `idx = base + leaf_offset/w + element * (stride/w)` mod 2^64;
   `mem_sel` and `mem_put` are the only readers and writers of a field array. A window is its owner's address
   plus an offset, so the two agree by construction.
3. **Fixed roots have constant slots; free roots choose.** A parameter, local object or string literal has its
   allocation number as slot and no base. A free root gets, on first use in `aaddr`, a free slot
   `as<alloc>_<w>` and a free base `ab<alloc>_<w>`: which object it is, or overlaps, is the solver's choice, and
   no disjointness is stated. Argued, not mechanised: given entry [0] and aligned accesses, every real execution
   in which no free object spans two fixed ones is a model, whatever the lengths (index arithmetic mod 2^64 is a
   ring homomorphism).
4. **One fact.** `class_fit`: `len0 <= (2^64 - 1) / K` for a variable-length allocation whose element holds
   `K > 1` units. Without it two elements of one object can share an index by wrap and a true claim is lost
   (pin `slot_stride_wrap`). C bounds an object by `SIZE_MAX`, so a `requires` beyond the bound has no execution
   and the banner gains no sentence (argued).
5. **One alignment check.** `aaddr` refuses "an integer not aligned to its width" when the leaf offset, the
   stride or the pointee type's alignment (`Alloc.align`) is not a multiple of the width. All three are needed
   (a window of 5-byte packed records inside an aligned home passes the other two).
6. **Pointer cells stay keyed by record and offset** (`cell_owner`): struct objects of one record share cells
   when one of them is free, and reading a cell a store may have re-pointed refuses the function.
7. **A call discharges the callee's entry [0].** In `prove_call.c`, a call is refused ("aliased pointer
   arguments") when two of its pointer arguments include a free root, whatever their widths. Two fixed roots
   pass under the caller's own entry [0]; a callee that reaches a held object through a struct argument is the
   parked two-width family.
8. **Term walks visit a node once.** `prove_walk.[ch]`: `PsSet`, `ps_walk`, `ps_any`; the walkers become
   callbacks, `ps_subst` is memoised, and the printer let-binds a node used twice as `_s<node>`.

Cost of item 2: the two-level array and the flat indexes of the Searched line give the same verdicts everywhere
measured. The two-level array keeps every quantified-loop proof of HEAD; it pays in counterexample search
through many free-root stores (16 fixed and 16 free: 31 to 43 s ending "unknown", against 1.1 s flat; shared
machine). No corpus verdict differs between the encodings.

### Banner afterwards

Entries [0] to [5] keep their text. Entry [7] and bit 128 are deleted. Entry [6] (bit 64, setters unchanged)
becomes: "for the objects and arrays held by pointer fields or elements, or returned by a call: a call does not
re-point a pointer field, a pointer field is changed only by a store through its own struct type at its own
offset, and one memory is not accessed, by the function or a callee, as integers of two widths or through a
misaligned pointer".

## End-state fit

| Change | Home | Replaces | Deletes |
|---|---|---|---|
| DAG walks, let printer | new `src/c/prove_walk.[ch]` (194 + 25 lines) | tree recursions in `prove_smt.c` (878 to 816 lines) | bodies of `ps_has`, `ps_print`, `declare`, `mark_bound`, `beyond_abv`, `var_mul`, `ps_subst` |
| class build | `prove_scan.c` `class_build`; `Ctx.cmask`, `Ctx.abase`, `Alloc.align` in `prove_int.h` | one array per (allocation, field) for class widths | nothing |
| addresses | `prove_state.c` `aaddr`, `mem_sel`, `mem_put`, `class_fit`, `farr_sort`, `cell_owner`; `prove_vc.c` `field_access` gains the leaf offset | `p.t` as the index at the array sites and in `ev_slice` | nothing |
| sort | `PS_ARR2` in `prove_smt.h`, printer case in `prove_walk.c` | | nothing |
| sequencing | `prove_seq.c`: `Acc` holds an `Addr`; `owe` and `same_acc` compare slot and index | index-only compare | nothing |
| call rule | `prove_call.c`, in the argument loop | nothing (new refusal) | nothing |
| call sites | `farr_sort` at the fresh-array sites of `prove_call.c` and `prove_pois.c`; the `class_fit` loop in `prove_run.c`; `AFREE`, `wix`, `Addr` in `prove_int.h` | | |
| guards | `tests/run.sh` `j_arrayterms`; `tests/fuzz_alias.py` oracle | the oracle's "entry [6] excuses member aliasing" | |
| banner | `prove_run.c` `assume_txt`; `prove_scan.c` `make_alloc` | entry [6] text | entry [7], bit 128 |
| rule text | `docs/PROVE_OBLIGATIONS_DESIGN.md`: one new section, line 37 links to it | this plan's Design | the "distinct" sentences at line 37 |
| deferred work | `PARKED.md` | rows at 351, 355, 367, 373 reworded | rows at 353 and 383 |

The candidate is +386 lines over HEAD in `src/c` before the round-2 cuts; largest `prove_*.c` 816 lines (guard
1000). No env switch. One new refusal text ("an integer not aligned to its width").

## Tasks

Each task: test first, watch it fail for the stated reason, change, targeted check (seconds), commit. The suite
and the corpus run through `run.ps1` (memory-capped, rows in `docs/runs.md`) after T1, T3 and T4 only. Corpus
baseline: `~/g2r4/out/x_s2`, byte-identical to HEAD.

- **T1 Walks and printer** (independent of classes; lands first).
    - Test: `prove_smt_test.c`, a 40-link store chain through one array prints and is decided; a golden
      `chain_store.c` from `ch_p1s32.c` (claim `t == 32`). Confirm "no answer on HEAD" for both with a 20 s
      watchdog.
    - Commit 1 (`t1a.diff`) moves `ps_has`, `op_name`, `ps_print` and `put_sort` (renamed `ps_put_sort`) to
      `prove_walk.[ch]`. Commit 2 (`t1b.diff`) is the visited-set walk, memoised substitution and let printer.
    - Check after each: the 192 existing goldens and all 204 corpus outputs byte-identical, witness lines
      included.
- **T2 Tests for classes**, failing first. Flip the ten proofs above to "not proved (sat)"; in `struct_copy`
  add `paddr_bound_true/false` (`struct T *d = t->self; *d = *s;` then read `d->a`) and keep the `paddr_dst`
  pair as refused pins. New pins and the mutant each kills (all built and run on the candidate):

  | pin | kills |
  |---|---|
  | `paddr_bound_false` (control `_true`) | last leaf store dropped in `sp_stores` (`j + 1 < nl`) |
  | `slot_align` (packed, `aligned(1)`, `pack(1)`, stride 5) | alignment check removed |
  | `slot_params_false` (control `_true`), `slot_neg`, `slot_cross` | a free root given a constant slot |
  | `slot_stride_wrap` | `class_fit` removed |
  | `slot_unseq` | slot test dropped in `owe` |
  | `slot_loop` (copy loop reading a call result) | class arrays made flat again |

- **T3 Classes, call rule, banner**, as commits in this order. T2 lands in the classes commit (alone it is red).
  Each commit blesses `.expected` with its own binary, so the old banner stays until the banner commit.
    - Classes and addresses (items 1 to 6): the source change without `held` and its argument loop in
      `prove_call.c` and without the banner hunks (the `farr_sort` line of `prove_call.c` belongs here). Then
      the round-2 cuts: bases made in `aaddr`; `stride_of`, `same_holders` inlined; `FArr.rep` replaced by a
      scan of `cmask`. Check: the class pins pass; no other golden verdict line changes; goldens byte-identical
      before and after the cuts (measured for the first cut only).
    - Call rule (item 7). Test first, added here and not in T2: `call_held_args` (3 true controls, 4 false
      twins; it fails if the rule is removed). Then the argument loop, with `held` inlined as `AFREE` of each argument's home.
    - Banner: the `assume_txt` hunk of `prove_run.c` and the `| 128` in `make_alloc`; regenerate goldens. Check: verdict diff empty;
      only banner lines change, plus the stdout/stderr interleave of `ens_ptr` that the shorter banner moves.
    - Then: corpus tuple (3777,1360,1152,375,4213,6161) with the 91 lines above; memo-on output equals
      memo-off, also with a memo directory filled by HEAD; the probe and random sets of Evidence give 10 and 0
      (`tab5`, `rzfin`, `rz3fin` in `~/g2r4/r4/fin/s`). The suite and these are the check of the unbuilt cuts.
- **T4 Guards, docs, gates.**
    - Lint `j_arrayterms` in `tests/run.sh` beside `j_creators`: array select and store terms (`PS_SEL`,
      `ps_store`) are built only in `mem_sel` and `mem_put`, outside `prove_smt.c`, `prove_walk.c` and
      `prove_smt_test.c` (written and tried on the candidate: `~/g2r4/r6/s/lint.sh`).
    - `tests/fuzz_alias.py`: its oracle excuses member aliasing whenever entry [6] prints. Split that class by
      width (same width is a false proof; mixed width stays excused) and port the callee model of
      `~/g2r4/r4/fin/s/rgen3.py` (a callee returns any pointer its contract allows). It runs when a slice closes
      (8 seeds), not per edit; a false proof outside the families of entry [6] fails it.
    - Docs and `PARKED.md` as in End-state fit; dated `PROVE_*_PLAN.md` files that quote old entries stay as
      history. Then one Opus whole-branch review, and the suite, sanitizer gate and corpus of
      `docs/S1_PLAN.md` "Closing a slice".

## Review focus

1. A function with no free allocation: verdict lines identical to HEAD (tried on the candidate).
2. Witness lines: `$len` values in "with" lines change in 10 goldens (re-blessed) and 158 corpus files.
3. Two class widths in one loop: the loop-head havoc covers each class array once (tried on the candidate).
4. The call rule has no corpus evidence: no corpus call to a contract callee has two pointer arguments.

## Parked by this plan

Rows go to `PARKED.md` in the commit that makes each true; this list only names them.

- Pointer cells keyed by address (p58 p59 c01 v01 v02). Spike r3 refused 53 corpus functions and doubled time.
- Two integer widths over one memory, also through a callee that reaches a held object of a struct argument,
  and a pointer misaligned by a cast.
- Counterexample search over two-level arrays (Design, cost of item 2).
- A local that never escaped is distinct from every free root (the `lo01`, `ca06` precision losses).
- The whole-function refusal on a stale pointer cell (`paddr_dst` pair).
- A fresh-result contract for allocators (`srcmgr_add_linemap`).
- The Int tier still builds a tree image of a shared term (spike r2; T1 does not reach it).

## Review log

- Round 1 (three Sonnet lenses: facts, build, cut): 22 material findings. Banner numbering was off by one; sizes
  and doc targets were wrong; the spike base was five commits stale; a quantified copy loop ran 7 times slower;
  three tasks were foldable. It also proposed dropping the call-argument refusal and the alignment refusals;
  spike rounds 4 and 5 showed both wrong (four false proofs return; packed members reach the check).
- Round 2 (facts, a first build of the whole candidate, cut): the whole builds warning-free and matches the
  promised tuple, goldens and suite. About 30 findings: the T1 test shape was one HEAD decides in 1 s; three pin
  rows named pins that kill nothing; the lint was not expressible as worded; soundness sentences were stated as
  fact where the spikes only argue them; four functions and one field were cut; three tasks folded into one.
- Round 3 (adversarial and cut readers, read-only): the cut reader found nothing material; the other found 8,
  all in how T3 splits the candidate diff into commits (a class hunk filed under the call rule, the diff base,
  a pin blessed before its rule, a file count the commit order breaks).
- Round 4 (one adversarial reader, read-only): round 3's fixes landed; 2 more of the same kind (T2 is red
  until the classes commit and each commit blesses with its own binary; the probe scripts were not located).

## Outcome (2026-12-15)

Landed as 56c8035..38b251d on `main` (T1 walks and printer; T2 classes, call rule, banner; T3 fuzzer oracle; T4 lint,
section 14 of `PROVE_OBLIGATIONS_DESIGN.md`, PARKED). Corpus (3777, 1360, 1152, 375, 4213, 6161), 91 verdict lines against
c6a4758, as the candidate predicted (`PROVE_CORPUS.md`); hand probes 72 to 10 false proofs, random sets 246 to 0; memo on
equals memo off (run `2026-12-15-alias-memo-probes`). Whole-branch review: one critical finding, fixed in cf24612 (a fresh
store kept the old object's slot and base; `tests/prove/slot_fresh.c`), one parked (PARKED "A free struct that is a member
of another record"). Gate on the final tree: suite 2773 passed, sanitizer 2770 passed with 0 findings, callgrind 3.802 G
(run `2026-12-15-alias-final-gate`; its verify stage printed `KeyError: 'g'` for gcc.dg under load and gave 2 / 1 / 0 when
rerun alone). Leftovers are the PARKED rows that cite this plan.
