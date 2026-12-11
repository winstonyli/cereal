---
status: done
---

# `--prove`: pointer loads and write-only pointer stores (pointee c1)

Goal: translate the functions that only **load** through a `T **` and the functions that **store** a pointer into a field or element without reading it back, with no pointer-valued memory. Decision c1 (user, 2026-12-10) on the re-measurement in `PROVE_POINTEE_PLAN.md` (Evidence, "Re-measured on the built G1a"). That plan's G2 (pointer cells) stays parked for what this leaves; its G1b is not needed here (a stored NULL is never read).

Three changes:

- **U (shared bytes):** a member that shares its bytes with another member is refused. A fix to today's tree; W needs it, and L would widen what it closes.
- **L (loads):** a pointer to pointers is an allocation of pointer elements. Its elements are loaded as today's per-load-site element paths.
- **W (write-only stores):** a pointer store changes no memory term; it makes its cell **stale**, and a stale cell cannot be loaded. Stale is the marker G1a already has for offset entries (`stale_carried`, `merge`).

## Evidence

Corpus: 204 files, tree e99f970, base 1070 translated / 880 reaching / 337 fully proved of 3777 names. Probe `docs/probes/pointee/g2r4/` (`g4patch4.py` to `g4patch9.py`, `g4rb.py`, result `readback.txt`; raw `~/g2r4/out/rb`, `u`, `i`), 6 to 8 s a corpus run. The opaque build (pointer stores ignored, `T **` allowed) translates 106 more functions, 92 of them reaching. Each is classed by what its stores and loads need:

| Class | Translated | Reaching | Needs |
|---|---|---|---|
| no pointer store | 45 | 44 | L alone |
| stores, and no load anywhere of a stored cell | 27 | 23 | W, a scan-time rule would do |
| loads of a stored cell, all in region 0 before the store | 17 | 11 | W with the stale marker |
| loads in a loop region, every store outside all loops and placed after the loop head | 7 | 5 | W with the head rule (W5) |
| a load that a store can precede (read-back) | 10 | 9 | pointer cells (G2), not this plan |
| a store whose holder is unresolved | 0 | 0 | |

So L is +45 / +44 and W up to +51 / +39; 10 / 9 stay refused. A store on a sibling branch counts as preceding, so read-back is over-counted. L's count is of the real mechanism (the probe's flag `b` is the change itself); W's is a bound from the opaque build. Fully proved: +2 (L), +7 (W classes), 1 read-back. Rules that cost nothing here: U (flag `u` against base: all six counts equal); W1's element-holder refusal (0 of the 106 store through one); W6 (flag `i`, wider than W6: it also refuses a `char a[512] = ""`, and loses only that one function, `opt_mismatch`, from base and from the 106).

## U: one model per byte

`field_chain` refuses a named union's member but not an anonymous union's, which is reached through the enclosing struct: two members then model the same bytes apart. Today `struct V { union { char *p; char a[8]; }; }; s->p[20] + s->a[20]` proves the bounds of `a[20]` (the array member takes the pointer field's path allocation); with W, `s->l = 1; s->p = 0; return 10 / s->l;` over `union { char *p; long l; }` would prove the divisor (round 1). U: `field_chain` calls `member_alone` for every field of the chain and refuses "a member that shares its bytes with another member"; the separate `member_alone` condition in `scan_nodes` goes. The check runs after `field_chain`'s existing ones, so a named union keeps its refusal text. `member_alone` becomes one count: the named leaves of the base record that overlap the member's bytes, descending through unnamed struct and union members at their summed offsets (lookup flattens them into one field node); an unnamed non-record field is padding and no leaf; alone means exactly one. A member of unknown or zero size shares nothing (a flexible array member keeps today's refusal). Prototyped as specified (`g4patch9.py`, round 4): it refuses the two functions above, an integer pair, a union nested in an anonymous struct and a union of a struct and a scalar; an anonymous struct, `int : 0;` padding, a one-member anonymous union and nested named structs translate; the corpus loses nothing.

## L: a `T **` is an allocation of pointer elements

- `make_alloc` (`prove_scan.c`) makes an allocation with no integer array for a pointer pointee only when `nelem` is set (an inline array member). L drops that condition: a `T **` parameter, field, call result or element gets an allocation (`elem_bytes` 8, a free `len`).
- Nothing else changes. An element load is the existing path keyed by its load site (`path_key`'s `TO_DEREF` case, `ev_load`), with the bounds goal on the holder; the entry-carry rule for element loads in loops (`stale_carried`) applies as it is. An integer load or view through it and (until W) a store through it refuse in `farr_of`. Checked on the probe build (the cases are T2's golden).
- **Known limit, already in the banner (entry 6, "an element loaded twice is two objects"):** `int *x = *pp; int *y = *pp; x[0] = 1; y[0] = 0; return 10 / x[0];` proves the divisor, as does the same through a copy `q = pp`. True today for an inline pointer array; L makes it reachable from any `T **`. Decision h below.

## W: a pointer store makes its cell stale

- **W1 Cell.** A cell is `(holder allocation, byte offset)`; for a holder of pointer elements the offset is 0 and the cell is every element. It covers every index of the holder (`p[i].f = q` and `p->f = q` are one cell: a pointer field of an indexed element is not loadable anyway). The scan makes one slot per cell the function stores a pointer to. It **refuses a pointer store whose holder it cannot resolve** (as it does an integer store today), and one **whose holder is, or lies under, an element-site allocation** (`ss[0]->p = q`: another load of `ss[0]` is another allocation, so its `->p` would be another cell and read as present; round 2). With those, distinct holders are distinct memory (banner entries 0 and 6) and no integer array shares a cell's bytes (U), so a store touches one cell and nothing else.
- **W2 State.** The slot's term is either present (the cell still holds its entry object) or absent (stale, term 0), the convention `ptr_entry` and `merge` use: a join with a stale side is stale. No value is kept. Stale is written and tested directly, never through `seq_pois`, which returns a fresh term for a slot a sibling may write and would make a stale cell present (round 3). A call changes no slot (`call_writes`), which is banner entry 6 as today; the address of a pointer field reaches no callee (`prove_call.c`, "the address of a pointer field") and no pointer local.
- **W3 Store.** `lv = v` with `lv` a field or dereference of pointer type (`++p->f` and `p->f += k` lower to one): evaluate `v` (a pointer or an integer; its goals are owed, its value dropped), evaluate the target address as an integer store does (the checks of today first: a struct allocation viewed through a dereference and a field through another type still refuse; then the bounds goal), log the write on the cell's slot for the unsequenced-access check, set the slot stale; the store's value is `v`. **The evaluated `(allocation, offset)` must have a slot, else refuse**: the scan's `ptr_root` is a hint and the evaluator the authority, as for offset entries. A pointer stored through an integer allocation (`*(char **)buf = q`) refuses.
- **W4 Load.** `path_load` and the element arm of `ev_load` ask one helper: if the cell has a slot: refuse if it is stale; log the read; refuse if a sibling may write it (`seq_pois` returns another term). The refusal reads "a pointer read after the function may have re-pointed it". A cell with no slot is stored by nothing the walk runs (W1, W3, W6), so it reads as today. Specs go through the same two sites, so an `ensures`, invariant or callee `requires` that names a re-pointed field refuses.
- **W5 Region start.** At the start of the loop region with head `H`, a cell is stale iff some store to it lies in a block that is in any loop body or is placed before `H` (`CBlk.pos`, the order the walk runs). Region 0 starts with every cell present. Argument: let a store be in block `B` outside every loop with `pos(B) > pos(H)`, and suppose a path `B ->* H`. Take its first edge `u -> c` that goes below `pos(B)`. Every node before it is placed at or after `B`, so `B` reaches `u` without passing `c`; the edge retreats, so `c` is a head and `B` is in its natural loop (`find_loops`' backward closure): a contradiction. So the store has not run when control reaches `H`, and inside a region the walk itself orders stores and loads.
- **W6 Initialisers.** A struct or array local's initialiser refuses when it puts a pointer into the object: an element of pointer type that is not a constant (after casts), or a record- or array-valued element whose type has a pointer member or element at any depth (`struct S u = t;`, a nested compound literal). Today `init_kids` evaluates and drops these, and `struct S o = { q, 0 }; o.p[0] = 0; return 10 / q[0];` (after `q[0] = 1`) proves the divisor in today's tree, as do its nested, array-member and copied forms (rounds 2 and 3). A refusal, not a store: an initialiser's elements have no store node and no single cell key (an array member's elements are loaded through the member's own allocation).
- **An alias taken before the store is still the old object:** `char *b = s->buf; s->buf = a; b[100]` reads the entry object (bound at the declaration), which is right.
- **Known limit, already in the banner (entry 6):** a function that stores a parameter into a field hands its callee two names for one object. With `g(a, b) { b[0] = 1; a->p[0] = 0; return b[0]; }` under `ensures return == 1` (proved in `g`, which assumes them apart), the caller `a->p = b; return 10 / g(a, b);` proves its divisor (round 1, probe). Nothing checks entry 6 at a call today; W makes such callers translatable. A callee whose `requires` names the field refuses the call (W4). Parked with this plan (T4).

## Searched

Tried and removed: cell values (allocation, NULL, unset) and with them G2's join rule, conditional-store refusal, call-makes-unset rule, loop-carry dominance rule and type closure (a stale cell needs none: it is never read); G1b's nullness term (a stored NULL is never read); a symbolic "re-pointed" bit owed as a goal (needs a Bool slot and an `ite` join where the stale marker already joins); a separate cell table after the field arrays (`seq_pois` and `store_cell` number cells as slots then field arrays, and a slot is already never call-written); a call rule (no code); a scan-time rule on cells sharing bytes with an integer array (U removes the cause, and an existing false proof with it); treating an initialiser's pointer elements as W3 stores (round 3: two blockers in keying them, for no corpus function); marking an element holder's ancestor cell stale instead of refusing the store (a second lookup in W4 for no corpus function); a stateless reachability query "can a store of the cell run before this load" (it would drop the slots and W5, and needs a second statement order beside the walk's, for `p->f = p->f->next` and for operands). Tried and kept as an option: no state at all (decision f2). Nothing else removed.

Novel: W is derived from the corpus tally (51 of 61 store functions never read back, and none stores at a constant index, the shape G2 was drawn for); no surveyed design does it. Rivals: pointer-valued memory as state (this repo's G2 and Design A; a typed memory model with one map per pointer field, as Frama-C WP and VCC use). They also cover the 10 / 9 read-back functions and lost on cost: G2 is +150..250 lines with four rounds of soundness defects, W reuses one marker.

## End-state fit

- **Where:** U in `field_chain` and `member_alone` (`prove_scan.c`). L in `make_alloc`. W: cell slots made in `scan_nodes` beside `resolve_ptrs` (before `x->cell` is sized); `store_cell` returns a pointer store's cell slot, so the `scan_syms` store loop and `writer_keys` (`prove_pois.c`) see a known cell; the store arm in `ev_store` and the load helper in `prove_vc.c`; W6's refusal in `init_kids` (`prove_run.c`); the head rule in `stale_carried` (`prove_run.c`), which becomes "what is stale at a head" for entries and cells; `st_init` gives a cell slot a fixed present term and no name from `sym_name`.
- **Replaces:** the refusal "the pointer X to a non-integer" for a pointer pointee, and `farr_of`'s refusal for a pointer store with a resolved holder (in the `scan_syms` store loop and in `ev_store`). `Slot.reg` and `Slot.ptr` become one `Slot.kind` (integer, register, pointer entry, pointer register, cell); `slot_of` and `pslot_of` keep their signatures and `Slot.param` stays. A cell slot has no symbol (`SYM_NONE`, which no lookup matches), width 64, `al` its holder and a new `off`. Done first, as its own commit (a third flag would be the third of a shape).
- **Deletes:** the `nelem &&` condition; the `member_alone` condition in `scan_nodes`.
- **Guard:** a golden per lifted refusal and per refusal that stays (lists under Tasks); the corpus no-function-lost comparison (`~/cp/cmp10.py`). No measurable drift class is removed, so no ratchet (stated).

## Tasks

Tasks assume f1, g1 and h1; under f2, T0 and T3's slots drop.

- **T0 Slot kind.** `Slot.reg`, `Slot.ptr` to `Slot.kind`. No behaviour change; goldens unchanged. The readers (grep, round 3): `slot_of`, `pslot_of`, `alloc_of_sym`, `st_init`, `stale_carried`, `writer_keys` (which leaves out both register kinds), the scan's three writers and its `mark` test.
- **T1 U.** Golden `tests/prove/anon_union.c`: refuse the two functions under U above and an integer pair (`union { int a; unsigned b; }`); refuse a union nested in an anonymous struct; must still translate: a nested named struct, two anonymous structs, `struct { int a; int : 0; int b; }`, a one-member anonymous union. Existing goldens that change: `array_member` (`anon_union`) and `ptr_elems` (`anon_union_holder`); `flexible` and the named-union goldens must not. Corpus: no function lost.
- **T2 L.** The `make_alloc` change. Golden `tests/prove/pp_load.c`: translate `pp[i][j]`, `*pp`, `s->names[i][0]`, a `T **` call result, `p[0][0][0]`, a loop over `pp[i][0]`, `$len(pp)` in a spec; refuse `*(long *)pp`, an element load in a spec, a `T **` passed to a callee with a contract, and (until T3) `*out = q`; pin the limit (`y[0] = 0` form, and through `q = pp`) under h1. Corpus: expect about +45 / +44, no function lost.
- **T3 W.** W1 to W6. Golden `tests/prove/pp_store.c`. Translate: constructor copies, a list link (`x->prev = c->top; c->top = x;`), free-then-clear with the store after the loop, a NULL store, `*out = q`, an alias bound before the store, `++p->f` (then stale), a store used as a value (`if ((s->p = q))`). Must refuse or not prove: `s->buf = a; return s->buf[100];`; `if (c) s->buf = a; return s->buf[100];`; a store in a loop body and a load in the next iteration; a store in an outer loop body and a load in an inner loop; a store before a loop and a load in it; `out[i] = q; return out[0][5];`; `ss[0]->p = q;` and `ss[i]->p = q;` (element holder); W6's function and its forms (`{ { q, q }, 0 }` into an array member, `.a = { q }`, `struct S u = t;`, a nested compound literal), while `{ 0, 0 }` and `long v[3] = { 1, 2, 3 }` still translate; two sibling stores of one cell in an initialiser list, then a read; `g(a->p, a->p = q)` in both operand orders; an `ensures`, an invariant and a callee `requires` naming a re-pointed field (three code paths); `*(char **)buf = q`; `((char **)s)[1] = q` on a struct that also stores `s->p`; `p->f++` on a pointer field; `g(&s->buf)`; struct copies (refused today).
- **T4 Close.** Corpus comparison against base (expect about +96 / +83, no function lost, no fully-proved function lost); `--prove` goldens and the WSL gate (`docs/S1_PLAN.md`, "Closing a slice"); one whole-branch soundness review (Sonnet: the branch is under 300 lines). Docs: `PROVE_POINTEE_PLAN.md` decision and G2; `PARKED.md` rows "The pointee model (g2)" (what is left: read-back 10 / 9, G1b, Design A), "Re-binding a pointer field after a write" (z43), "Array members" and the g1 nullness row, plus a new row for the stored-parameter limit; `docs/STATUS.md` and `docs/ROADMAP.md` name none of this (grep, 2026-12-10); the banner text only if h2; the `g2r4` README line lists `g4rb.py` and `readback.txt` and says the `g4*.py` scripts need `~/proto-runs/cmp.py`.
- Size (inference, no prototype of W): T0 about 30 changed lines, U about 10, L about 5, W about 70 to 100 (W6 about 10 of them).

## Decide

**Decide (W's state)**
Searched: cell values, a goal-owed bit and a stateless reachability query were tried and removed (Searched above); these two survived.
- f1 **Stale marker** (recommended; novel): W1 to W4, with the region rule g picks. (W6 is needed under either option.)
    - Pro: +44 / +34 before the head rule, reusing `merge`'s stale join; Con: one slot per stored cell and the load helper.
- f2 **Scan-time rule only** (novel): no slot; a function that stores a pointer cell may not load that cell anywhere.
    - Pro: no state, about 20 lines; Con: +27 / +23, and it loses every list link and free-then-clear.

**Decide (region start, if f1)**
Searched: nothing removed.
- g1 **Head rule W5** (recommended; novel, from the placed order): stale at a head only when a store is in a loop body or placed before the head.
    - Pro: +7 / +5 (free-then-clear, grow-then-assign); Con: its soundness rests on the placement argument in W5.
- g2 **Stale in every loop region**: a stored cell is stale at every head.
    - Pro: no argument to trust; Con: loses those 7 / 5.

**Decide (an element loaded twice)**
Searched: one object per holder (every element one allocation) was tried and removed: `pp[0]` and `pp[1]` would share a length and contents. No novel option survived.
- h1 **Keep per-site** (recommended): the existing rule and banner entry 6, unchanged.
    - Pro: no new case; Con: L's known-limit function proves a false divisor from any `T **`.
- h2 **One object per constant index**: element loads of one holder at the same constant index share an allocation, through copies of the holder too; variable indices stay per site.
    - Pro: closes that function; Con: an element's key is its load node today (`path_find`, `stale_carried` read it), so this needs a tagged key and changes in both (about 25 lines), a banner wording change, and `pp[i]` read twice, or against `pp[j]`, stays an assumption.

## Decision (user, 2026-12-10)

f1 **Stale marker**, g1 **Head rule W5**, h1 **Keep per-site**. U and W6 land first as their own commits (abb3825, 0a4f94c), then T0 to T4.

## Built (2026-12-10, commits abb3825..585560b)

Corpus (same 204 files, `~/g2r4/out/base` against `~/g2r4/out/c1`, `g4an.py` and `~/cp/cmp10.py`): translated 1070 -> 1166 (+96), reaching 880 -> 966 (+86), fully proved 337 -> 346 (+9), proved goals 2968 -> 3177; no function lost in translation, reach, proved-goal count or full proof. Estimate was +96 / +83. Changed source lines: about 250 (T0 30, U 45, W6 30, L 4, W 140, against an estimate of 115 to 145 without U's recursion). Goldens: `anon_union`, `init_ptr`, `pp_load`, `pp_store` new; `array_member`, `ptr_elems`, `path_refuse`, `obj_init_mem`, `unseq_reg`, `ptrloc_renew`, `unsup_multi` changed (three of them rewritten without a pointer initialiser so they still pin their own rule).

Deviations: the evaluator also refuses a store whose evaluated cell differs from the scan's (`ev_store`), because the region rule reads the scan's; `struct S o = { "ab", 0 }` is refused (a string literal is a non-constant pointer element).

## Review log

- Round 1 (two fresh Sonnet reviewers, soundness with the probe build and cut-only, 2026-12-10): one blocker (an anonymous union overlays a pointer and an integer field; closed by U, which also closes a false proof in today's tree) and seven material findings (the same overlay through an array member; a cell slot keyed by an offset in the symbol namespace; "no slot" read as present without the two refusals of W1 and W3; a known-limit example that was a true proof; a wrong reason in Searched; missing sites in End-state fit; the `PARKED.md` rows).
- Round 2 (two fresh reviewers on the revision): four material findings (a store through an element-site holder is not seen by another load site, now refused in W1; a struct initialiser's pointer element is a store nothing recorded, now W6, also a false proof in today's tree; U as probed refuses anonymous structs; `array_member.expected` changes) and minors (pre-increment translates, the struct-view check order, the cell's width, cross-references, cuts). The table, the sums, W5 against `find_loops` and the reader list of W4 were rechecked and stand.
- Round 3 (two fresh reviewers): two blockers, both in round 2's W6 as a store (a copied or nested record carries pointers no element names; an array member's elements load through another cell), so W6 is now a refusal; material: stale must bypass `seq_pois`, U's check order and the goldens it changes, the initialiser forms in T3's golden. The readers of the two slot flags were listed and five kinds cover them.
- Round 4 (two fresh reviewers): W, L and W6 stood (every route that observes or writes a pointer in memory was traced to a rule or an existing refusal; W5 re-derived against `find_loops`). One material finding, on U: "pass over an anonymous struct" could not be implemented as worded, and its natural reading let a union inside an anonymous struct through. U is now one leaf count, prototyped and run on the reviewers' cases, the four goldens and the corpus. Minors taken. No round 5: the one changed rule was checked by running it.
- Final whole-branch review (one fresh Sonnet reviewer on `8b161c1..585560b`, 2026-12-10): about 330 probe functions in 30 files (`~/g2r4/rv/c1final`) across holders, loop shapes (backward `goto`, `continue`, stores in a loop condition), unsequenced forms, initialisers, unions and contracts; no false proof, crash or wrong refusal. Gate run `2026-12-10-c1-gate2`: suite 2731 passed, sanitizer suite 2728 passed with 0 findings, globals all allowed, verify 2 / 1 / 0 differ, callgrind 3.8007 G. The first run (`2026-12-10-c1-gate`) failed on the `check_int.h` self-proof row (now 34 / 50) and an unlisted selftest global from ae928f5; both fixed.
