---
status: done
---

# `--prove`: reading back a stored call result (length as state)

Goal: translate a function that stores a call's pointer result into a field and then reads the field (`if (!c->ci) c->ci = xcalloc(..); return c->ci;`). Decision j1 (user, 2026-12-10). Survey, prototype and numbers: `PROVE_POINTEE_PLAN.md`, Evidence ("Read-back by shape", "Length as state, prototyped"); the prototype is `docs/probes/pointee/j1/j1proto.patch` (version 2, the rules below). It replaces that plan's G2 (a per-cell allocation index) for this shape; G2 stays parked for alias stores.

The idea: such a store does not change **which** allocation the field's cell names. The cell keeps its path allocation `P`; what changes is what the model knows about `P`: its length becomes a fresh state term, and its integer contents are already fresh because the stored value is a call. A join or a loop head then merges terms, which the state already does, and never two allocation identities.

Expected on the corpus: the prototype's figures in that evidence line (+4 translated names, +3 reaching, +9 proved goals, nothing lost per function or per proved-goal count). The gain is translation and reach; a read-back bound is proved only where a `requires` rules out the storing path (as in a lazy initialiser), because the stored object's own length is unknown (parked, T2).

## Rules

**F1, a fresh store (static, read off the tree).** A store node is fresh when all hold; any other pointer store is as today (its cell goes stale):

- (a) its target is a pointer field (a field chain) of a struct allocation `H`, and the path allocation `P` of that field exists (some load reads it);
- (b) its value is a call, under any casts;
- (c) `H` is named at offset 0 by construction: the chain's base is a local object, or a dereference of a load of a parameter, of a bound alias, or of a pointer field. A pointer sum, a pointer local with an offset slot, any register, or a call as the base makes the store ordinary. (`ev_store` still checks the evaluated offset is the constant 0 and refuses otherwise; with (c) that refusal is a guard, not a path a function takes.)
- (d) nothing else names `P` in the function: no allocation has `P` as parent (a child path, an array member, a pointer element), no bound alias holds `P`, and no pointer local or register slot is over `P`.

(d) is what makes the rule sound without tracking identity: with no other pointer to `P` in the function, `P` is reachable only by loading the cell. Each part of (d) was removed in turn by the cut review and each removal gave a false proof (`review1/adv.c`, `adv2.c`); removing (c) turns six shapes that translate today into refusals, and removing the evaluator's check as well gives a false proof (`c0_fp`).

**F2, the length is state.** A path allocation with a fresh store gets a length slot (slot kind `SK_LEN`, 64 bits, keyed by the allocation). Its entry term (`Cell.entry`, set in `st_entries`) is the allocation's length variable, and it is **not** marked stored: a region starts it at the entry term unless F4 resets it. Every read of an allocation's length goes through one accessor, `alen(x, s, al)`: the slot's term in state `s` when the allocation has one, else the entry variable. `ptr_isnull` is one of those readers, so it and `cnd` take the state (8 calls of `cnd`).

**F3, what the store does** (in `ev_store`'s cell tail): `P`'s length slot takes a fresh term; the cell is present (not stale), and the access log takes the cell write as today; the store expression's value is `P` at offset 0, so the existing refusals for a pointer argument beside a pointer field of it see `P`. `P`'s integer arrays need no step: the value's call has already made every field array fresh (`prove_call.c`, the havoc loop), and a spec cannot name a pointee's contents.

**F4, loop heads** (superseded 2026-12-17 by `docs/PROVE_LOOP_ENTRY_PLAN.md` E4: a length slot is freed only when the loop's own body makes a fresh store to its allocation, so the position test and the resets described below no longer exist; kept as history). The pass that today makes cells stale at a region's start (`stale_cells`: every store in a block placed before the head or inside any loop body) treats a fresh store differently: it leaves the cell present and gives `P`'s length slot a fresh term. A loop with no fresh store placed before it or in any loop keeps the entry length, so its proofs from a `requires` on the length stand (`review1/snd_l.c` `l2`, `l5`). The test is by position, as for cells: a store in a returning branch before the loop, or in a later loop, also resets the length (not proved where exact reachability would prove; never a regression, since such a function is refused today).

Not rules, but relied on: the banner's "the object a call returns is a new object each time" (F1's soundness) and "a call does not re-point a field" (the length survives a call, which the entry now also covers for a field the function itself stored fresh: before, such a cell was stale); no new banner entry. An unsequenced sibling that reads `P` must load the cell, which conflicts with the store's logged write; pinned by a golden.

Known limit, parked in T2: a counterexample prints the entry length (`$len(s->buf) = 101`) even when the goal failed on the fresh one, which has no name.

## Searched

- Tried folding the length into the cell's own state term (no new slot kind). A cell with only ordinary stores would then start its length fresh in every loop region and lose proofs that rest on a `requires` (`review1/snd_l.c` `l1`). A slot only where a fresh store exists, reset only where one can have run (F4), keeps them.
- Tried the length as a field array: a call makes every field array fresh, and the length must survive a call.
- Tried a length slot for every allocation (no accessor fallback): a slot per allocation for no function gained.
- Tried deciding F1(c) in the evaluator (an indexed store falls back to an ordinary one while the head rule still treats it as fresh). One more function shape translates and no probe fails, but its soundness is an over-approximation argument across two passes that classify one node differently; the static condition keeps them agreeing.
- G2's allocation index, re-tested: it reaches `kids_get`, `lexer_seek` and `px_cond` and loses the two lazy initialisers and the two loops.
- Prior art (separation-logic tools, CBMC) models the heap cell's value. No surveyed tool keeps the cell's identity and re-versions the pointee's size; that is this plan's own shape.

## End-state fit

- Where: the classifier `fresh_store` beside `store_cell` in `prove_scan.c`; the slot in the existing slot table; `alen` beside `path_find` in `prove_state.c`; the store's tail in `ev_store` (`prove_vc.c`); the head rule in `stale_cells` (`prove_run.c`).
- Replaces: the eight direct reads of an allocation's length (`prove_call.c` 1, `prove_vc.c` 6, `ptr_isnull` 1); the stale marking of a fresh store.
- Deletes: nothing. The field is renamed `Alloc.len0` (the entry length), so a direct reader no longer compiles.
- Guard: a row in the `--prove` block of `tests/run.sh` that fails when `len0` appears outside `prove_int.h`, `prove_state.c` (`alen`, `st_entries`) and `prove_run.c` (where it is made, and the b1 hypothesis); the allowlist can only shrink. Golden `tests/prove/pp_fresh.c`; the corpus comparison per function and per proved-goal count.

## Tasks

- **T0 Length accessor** (own commit, no behaviour change): rename to `len0`, `alen`, the eight sites, `ptr_isnull` and `cnd` take the state, the guard row. Check: goldens 181 of 181, corpus byte-identical to the c1 run.
- **T1 Fresh store**: `fresh_store`, the `SK_LEN` slot and its entry term, `ev_store`'s tail, `stale_cells`. Golden `pp_fresh.c` first, seen to fail:
    - translates: lazy initialiser (read proved under a `requires`, and not proved without one), store then loop, store in a loop, a fresh store after an ordinary one to the same field, a struct pointee whose field is written and read;
    - stays an ordinary store (same output as today): `s[i].buf`, `s[0].buf`, `(s + 1)->buf`, a pointer local with an offset (`review1/snd_o.c`, `b.c` `idx4`);
    - stays refused: a bound alias read after the store, an entry alias (`o++`), a child path, an indexed fresh store after an ordinary one, a non-call value read back (`review1/adv.c` `lb_fp`, `pt_fp`, `c0_fp`; `adv2.c` `child_fp2`; `pp_store` `read_back`);
    - not proved (false-proof pins): a `requires` on the old length, a content written before the store, a null test after the store under `requires $len >= 1` (`adv6.c` `f5`), an unsequenced read beside the store (pinned on its "unsequenced access" line; later goals on that path are conditional on it);
    - stays proved: a loop before the store and a loop in a function whose store comes later (`snd_l.c` `l2`, `l5`), a nullness fact before the store.
  Check: goldens (a goal on a fresh store's value is now labelled by the field, not the call; no existing golden has one); corpus against c1 gives the expected figures and loses nothing.
- **T2 Close**: `PARKED.md` (new rows: the stored object's length from the call's own result or contract, trigger a wanted function whose read-back bound a contract could close; the witness's unnamed fresh length; and the Decide outcome below as a decided-against line; the re-binding row z43 and the pointee row updated), `PROVE_POINTEE_PLAN.md` (link), `PROVE_CORPUS.md` entry, one whole-branch review by a fresh reviewer running probes against the binary, the gate.

## Decide

**Decide (aliases of the re-pointed allocation):** j1 as put to the user said local aliases "go stale"; the prototype refuses them statically instead, so this is the user's to confirm.

- p1 **Refuse statically** (recommended): F1(d) as written.
    - Pro: no identity tracking; Con: `old = s->buf; s->buf = mk(); free(old);` stays refused (`htab_insert`).
- p2 **Stale the aliases**: pointer locals and registers over `P` go stale at the store and at a loop head; a bound alias still refuses.
    - Con: measured by dropping each part of (d): the corpus gains no function (`htab_insert` and `is_sys` read the alias after the store), for a second stale rule at loop heads.

## Decision (user, 2026-12-11)

p1 **Refuse statically** (put to the user as l1); build T0 to T2.

## Built (2026-12-11, commits fbb4b2f and faa9047)

Corpus (204 files, base `~/g2r4/out/c1`, new `~/g2r4/out/t1`, scripts `docs/probes/pointee/g2r4/g4run.sh`, `g4an.py` and `~/cp/cmp10.py`): translated 1166 -> 1170 names, reaching 966 -> 969, fully proved 346 -> 346, proved goals 3177 -> 3186 of 4648; no function lost translation, reach, a proved goal or full proof. The reports are byte-identical to prototype version 2's. Newly translated: `ci_get`, `ev_of`, `kids_get`, `macros_grow` and the second `rehash`. T0 alone left the corpus byte-identical. Goldens 182 of 182 (`pp_fresh` new, 29 functions). Gate `2026-12-11-readback-gate` on faa9047: suite 2733 passed, sanitizer suite 2730 passed, findings 0, globals 37 allowed, verify 2 / 1 / 0 differ, callgrind 3.8007 G.

Deviations from the rules above: none. After the final review the guard row moved out of the suite's solver branch (it needs no z3), and `pp_fresh` gained five cases (the function's own `ensures`, an invariant on the length, a path holder, a local-object holder).

## Review log

- Round 1 (three fresh Sonnet reviewers: soundness with about 705 probes including 428 generated programs checked against a sanitizer oracle, claims against the code, cut-only with 10 one-edit variants of the prototype each run on the corpus). No false proof, crash or assertion. Material: the slot marked stored function-wide lost loop proofs the unpatched binary makes (now F4); the evaluator's offset refusal turned four shapes that translate today into refusals (now F1(c)); the prototype's nullness shortcut lost proofs before the store (F5 folded into F2 and prototyped); the `clear_after` counter-example in Searched did not prove; one of the three false-proof pins was "unsupported", not "not proved" (a spec cannot name a pointee's contents); the grep guard could not be written and its lint step did not exist (now the `len0` rename and a suite row). Cuts taken: the array and child-cell resets, the `st_init` branch, the Evidence section (a link), F6 (a golden). All taken into this text and into prototype version 2, which passes the 181 goldens unchanged, the reviewers' regression probes and the same corpus figures.
- Round 2 (two fresh Sonnet reviewers on this text and prototype version 2: soundness of the three changed rules with about 330 hand-written probes, 570 generated goto and loop programs against a sanitizer oracle and a differential pass over 150 programs plus the corpus and goldens; cut and consistency with four cut variants built). No false proof, no regression against the unpatched binary, nothing material. Minor, all taken: F4's wording (the test is positional), the banner entry's wider reach, the `cnd` count, the guard's allowlist, the golden list, a stale T2 clause, the changed goal label. One cut offered and not taken (Searched, F1(c) in the evaluator). A full pass found nothing further.
- Final review (one fresh Sonnet reviewer on the built branch: about 210 hand-written probe functions, 360 generated programs against a sanitizer oracle, the goldens under a sanitizer build): no false proof, crash, regression or code defect. Minor, taken: the guard row ran only with z3; the classifier comment named two of four conditions; five uncovered shapes added to the golden.

Follow-up: the stored object's length from the call's contract is `docs/PROVE_STORED_LEN_PLAN.md` (built 2026-12-11).
