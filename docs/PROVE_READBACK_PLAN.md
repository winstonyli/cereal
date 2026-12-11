---
status: draft
---

# `--prove`: reading back a stored call result (length as state)

Goal: translate a function that stores a call's pointer result into a field and then reads the field (`if (!c->ci) c->ci = xcalloc(..); return c->ci;`). Decision j1 (user, 2026-12-10) on the survey and prototype in `PROVE_POINTEE_PLAN.md` (Evidence, "Read-back by shape" and "Length as state, prototyped"). It replaces that plan's G2 (a per-cell allocation index) for this shape; G2 stays parked for the rest.

The idea: such a store does not change **which** allocation the field's cell names. The cell keeps its path allocation `P`; what changes is what the model knows about `P`: its length and its integer contents become fresh. A join or a loop head then merges terms, which the state already does, and never has to merge two allocation identities.

## Evidence

Prototype `docs/probes/pointee/j1/j1proto.patch` on 0c61085 (92 lines), 204-file corpus against the c1 run: translated 1166 -> 1170 names, reaching 966 -> 969, proved goals 3177 -> 3186, fully proved 346 -> 346, nothing lost. Newly translated: `ci_get`, `ev_of`, `kids_get`, `macros_grow`, and the second `rehash`. Still refused, by rule: `htab_insert` (a local alias of the old buffer, F1), `lexer_seek` and `px_cond` (the value is not a call), `text_name` (NULL). The probe file `j1t.c` pins three false-proof shapes as "not proved": a `requires` on the old length, a content written before the store, a `requires` on the old pointee's field.

The gain is translation and reach, not proofs: the stored object's length is unknown (N1 below), so its bounds goals read "not proved" until a `requires` or a callee contract speaks of them.

## Rules

**F1, a fresh store (static, read off the tree).** A store node is fresh when all hold:

- its target is a pointer field (a field chain) of a struct allocation `H`, and the path allocation `P` of that field exists (some load reads it);
- its value is a call, under any casts;
- nothing else names `P` in the function: no allocation has `P` as parent (a child path, an array member, a pointer element), no bound alias holds `P` (`LBind`), and no pointer local or register slot is over `P`.

Any other pointer store is as today: its cell goes stale. The third condition is what makes the rule sound without tracking identity: after the store, every pointer the function holds to the old object would be a pointer to the new one in the model. With no such pointer, `P` is reachable only by loading the cell.

**F2, the length is state.** A path allocation with a fresh store gets a length slot (slot kind `SK_LEN`, 64 bits, keyed by the allocation). Its entry term is the allocation's length variable, so a `requires` on `$len(s->buf)` still speaks of the entry value. Every read of an allocation's length goes through one accessor, `alen(x, s, al)`: the slot's term in state `s` when the allocation has one, else the static variable. The slot is marked stored, so a loop region starts it fresh, as it does any stored slot.

**F3, what the store does** (in `ev_store`'s cell tail, state `s`):

- the pointer through which it stores must be at constant offset 0 (element 0, the only element a path allocation exists for); else it refuses;
- `P`'s length slot takes a fresh term (N1);
- every integer array of `P` takes a fresh array;
- the cell is present (not stale), and the access log takes the cell write as today;
- the store expression's value is `P` at offset 0, so the call's own result allocation never reaches a local or another cell.

**F4, loops.** `stale_cells` skips fresh stores: the cell's identity never changes, so it is not stale at a loop head. What a loop head forgets is the length (F2) and the contents (the function has a call, so every field array already starts fresh in a loop region).

**F5, nullness.** `ptr_isnull` reads the length through `alen`, so it and `cnd` take the state (6 callers of `cnd`). The prototype dropped the `len == 0` conjunct for such an allocation instead; that is weaker and stays out.

**F6, sequencing.** An unsequenced sibling that reads `P` must load the cell, and the load logs a read of the cell the store writes, so the existing conflict check covers it. Pinned by a golden (`f(s->buf[0], s->buf = mk())`), not assumed.

**N1, the fresh length is unknown.** The call's result has a length of its own, in the callee's element units; carrying it over (when the element sizes match, so that `ensures $len(return) >= n` reaches the field) is additive and parked with its trigger: a wanted function whose read-back bounds a contract could close.

No new banner entry: the last one ("the object a call returns is a new object each time") already states what F1 rests on, and "a call does not re-point a field" what lets the length survive a call.

## Searched

- Tried folding the length into the cell's own state term (no new slot kind). It fails on a cell with only ordinary stores: a loop region would start the term fresh and lose the `requires` on the length that `clear_after` (golden `pp_store`) proves from. A slot only where a fresh store exists keeps that.
- Tried making every allocation's length a slot (no accessor fallback). It adds a slot per allocation for no function gained; rejected.
- Removed from the prototype: making the cells held by `P` stale at the store. F1 forbids any allocation under `P`, so such a cell can never be loaded.
- Re-tested G2's allocation index against this: it reaches `kids_get`, `lexer_seek` and `px_cond`, and loses the two lazy initialisers and the two loops. It stays parked for alias stores.
- Prior art (separation-logic tools, CBMC) models the heap cell's value. No surveyed tool keeps the cell's identity and re-versions the pointee's size; that is this plan's own shape.

## End-state fit

- Where: the classifier `fresh_store` beside `store_cell` in `prove_scan.c`; the slot in the existing slot table; `alen` beside `path_find` in `prove_state.c`; the store's tail in `ev_store` (`prove_vc.c`), which 15a2cb9 made one place.
- Replaces: eight direct reads of `Alloc.len` in the evaluator, the call and `ptr_isnull`; the stale marking of a fresh store.
- Deletes: nothing. `Alloc.len` stays as the entry term.
- Guard: golden `tests/prove/pp_fresh.c` with one case per lifted shape, per kept refusal (alias local, bound alias, child path, indexed element, non-call value, value kept in a local) and per false-proof pin; the corpus no-function-lost comparison. A grep check that no file but `prove_state.c` and `prove_run.c` reads `.len` of an allocation (allowlist of the two; it can only shrink) runs with the suite's lint step.

## Tasks

- **T0 Length accessor** (own commit, no behaviour change): `alen`, the eight read sites, `ptr_isnull` and `cnd` take the state; the grep guard. Check: goldens 181 of 181, corpus byte-identical.
- **T1 Fresh store**: `fresh_store`, the `SK_LEN` slot and its entry, `ev_store`'s tail, `stale_cells`; golden `pp_fresh.c`, written first and seen to fail. Check: goldens, then the corpus matches the prototype (1170 / 969, nothing lost).
- **T2 Close**: `PARKED.md` (N1 as a new row; the re-binding row z43 and the pointee row updated), `PROVE_POINTEE_PLAN.md` link, `PROVE_CORPUS.md` entry, one whole-branch review by a fresh reviewer running probes against the binary, the gate.

## Decide

**Decide (aliases of the re-pointed allocation):**

- p1 **Refuse statically** (recommended): F1's third condition as written.
    - Pro: no identity tracking, and the corpus loses one function to it (`htab_insert`); Con: `old = s->buf; s->buf = mk(); free(old);` stays refused.
- p2 **Stale the aliases**: pointer locals and registers over `P` go stale at the store and at a loop head; a bound alias still refuses.
    - Pro: translates a store whose alias is dead afterwards; Con: `htab_insert` still refuses (it reads `old` after), so the corpus gains nothing, for a second stale rule at loop heads.

## Review log
