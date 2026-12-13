---
status: done
---

# `--prove`: the address of a place reached through a pointer

Superseded in part by `docs/PROVE_WINDOW_PLAN.md` (2026-12-12): the opaque call argument (`opaque_arg`) and its refusals are gone; the address of a member is a window, an ordinary pointer value.

Goal: stop refusing `&lvalue` when the lvalue is reached through a pointer and the address is only given to a call (`f(&p->m)`) or is a plain element address (`&p->data[i]`). "The addr operation" is the first stop of 215 corpus functions; 141 of them reach it through a dereference (the other 74 are `&scalar` out-parameters 30, string-literal decay 38 and aliases 5, not addressed here). Builds on `docs/PROVE_LOCAL_OBJECTS_PLAN.md` (done).

## Evidence (2026-11-27, `~/surv5`, `~/surv6`; 465 functions stopped first by "the addr operation" or "the pointer local")

- Of the 141 dereference-reached functions, by the addressed thing: nested inline struct 95 (almost all `type_x(&c->tt, ..)`, mostly through the macro `TT`; also `bdd_and(&cx->m, ..)`, `mutex_lock(&x->m)`), element of a pointer field's array 17 (`&tt->ents.data[i]`, `&c->reqs[i]`), integer scalar 7 (six atomic wrappers), inline array member 22 (20 are the implicit decay of `t->w[i]`, not a written `&`), pointer-typed field 0.
- By use (most frequent site per function; 140 of 141 classified): **109 pass the address as a call argument**, 108 of them to an in-corpus function with a body (the other: `atoll`); 11 return it; 2 compare the decayed array; 18 index the decayed array. **No function binds it to a pointer local that is then dereferenced.**
- First-stop counts are an upper bound: 111 of the 143 `&p->f` functions have no other listed reason, 29 do.
- One refusal text for every shape, but not one fix: the call-argument and element-address shapes need no memory model; the decayed inline array needs one (parked below).

## Design

Two rules; neither adds a value kind.

1. **`&*e` is `e`** (`ev`, `TO_ADDR` with a `TO_DEREF` operand). `&p->data[i]`, `&p[i]` and `&*(p+i)` lower to `addr(deref(ptradd(...)))`; the value is `ev` of the dereferenced pointer, a `V_PTR` into an allocation the prover already tracks, so every consumer (return, argument, `ptr_compatible`, b1) applies unchanged. No goal for the address itself (it reads nothing); `e`'s own effects and goals stay because `e` is evaluated. Covers 17 functions. `&a[i]` of a local array is newly accepted through this rule (a `V_PTR` into the object; returning it is still refused by `under_obj` in `TK_RET`); `T *q = &p->data[i]` stays "the pointer local" (`ptr_root` of `addr(deref)` is -1, unchanged).
2. **An opaque address as a direct call argument** (`ev_call` only). An argument that, after peeling pointer-typed `TO_CAST`s only (an integer or `_Bool` cast stays refused), is `TO_ADDR` of a `TO_FIELD` chain (`&p->f`, `&p->m`, `&p[i].m`, `&p->q->x`, the decayed `p->w`, `&local.f`) is not passed to `ev`. Its field chain is evaluated by the shared helper `field_base`, the argument is marked opaque, and it never becomes a `Val` that outlives the call. Every other use of the same address (return, compare, store, cast to integer, pointer local, `!&p->a`, nested in another expression such as `f(g(&p->m))` or `f(c ? &p->m : 0)`) still reaches `ev` `TO_ADDR` and keeps its one refusal. This avoids the audit a new value kind would need (`cnd`, `bv`, `TO_CAST`, `TO_CMP`, `TK_RET`, `TO_RESULT`, `ev_slice`, `TO_LEN`, `ev_load` with `x->args`, `TO_LOCAL`).

`field_base(x, s, fld, &off)`: the front half of `field_access` (`prove_vc.c:248`) split out and shared: `field_chain`, `chain_base`, `ptr_compatible(p.al, the deref's type)` (which already holds the record-type test; `nd(d)->ty` is the dereferenced record type, so it is right for `&p->m` and for a local object); it returns the base `V_PTR`. `field_chain` accepts a record- or array-typed final field, so dropping the struct-copy test is all the opaque path needs. `field_access` keeps the struct-copy refusal, `farr_of` and `access`; `ev_call`'s opaque path takes only the base and its goals. A type-punned base (a cast pointer of another element type) is refused as `field_access` refuses it.

What the call owes for an opaque argument: the b1 check, as if the base pointer itself were passed. The callee's proof assumes a struct-pointer parameter points at one element; the nested struct `&p[i].m` exists only if `p+i` does. So the base `V_PTR` joins the existing b1 loop (`a[j].k == V_PTR && rec && !in_object` owes `off < len`), and `&p->nx->m` with an empty `nx` is not proved. The alias, "pointer beside a field of it" and `ptr_compatible` loops skip opaque arguments.

If the shape matches `addr(field)` but `field_base` refuses it (`&getp()->m`, a volatile field, a union base, a type pun), the refusal is `field_base`'s own text ("a dereference of a non-pointer", "an access of another element type", the `field_chain` reason), not "the addr operation": `unsup` longjmps, so there is no fallback to `ev` (ruling at C2, 2026-11-27; the more specific reason costs nothing).

Refusals specific to rule 2 (two new, one unchanged):
- the callee has a usable contract (`req` or `ens`) and any argument is opaque: "an interior address given to a callee with a contract" (conservative: a contract that never names that parameter would be sound; no corpus callee has one, see PARKED);
- the addressed field is itself pointer-typed (`&p->next` as an out-parameter: the callee re-points a pointer field, contrary to banner entry 6): 0 corpus sites; a decayed array of pointers (`&p->ptrs`) passes this test, harmlessly (a load of `p->ptrs[i]` is supported (see PROVE_ARRAY_MEMBER_PLAN.md); its address is refused);
- a callee whose contract is declared after the call is treated as contract-free (existing banner clause, `tests/prove/call_defined_after.c`), so the contract refusal does not see it; this is the existing "contract not in view" gap, not a new one;
- `scan_fields` already notes a volatile field, a union member and a bit-field: unchanged.

Soundness. A call makes every field array fresh (`prove_vc.c:507`), so an interior pointer given to a callee adds no write the havoc does not cover; a callee re-pointing pointer fields inside a nested struct it was given is banner entry 6's assumption exactly as passing the struct pointer itself already is; the escape of an address (the callee keeps it, `&local.f` outlives its block) is unmodelled, as for `V_PTR` (banner entry 4). No new banner entry. Review runs showed `usep(p+i)` owes `valid pointer` and `usep(p->nx)` owes it with `$len(p->nx)`; rule 2 reuses that path, so the same shapes stay unproved.

## Decide (settled 2026-11-27: u2 chosen at x2, then y1; u1 is the build)

**Decide (how an interior address reaches a call)**

Searched: a new `V_ADDR` kind (the first draft; cut by review: every `Val.k` consumer becomes a refusal site, five of which mishandle it silently, and the opaque value never needs to exist outside `ev_call`); a `V_PTR` at the parent with the field offset dropped (fails: `&p->m == (void*)p` would prove equal, and `q = &p->f; *q` reads the wrong storage); a deref-able view `V_PTR` + field array + index (works, ~40 touch points, zero corpus sites); a child allocation coupled to the parent's array (fails: two memory arrays for one storage); merging rules 1 and 2 (they share no code and fire on different operand shapes). Removed from the draft: `V_ADDR`, the A2 audit, the second Decide group.

- u1 **Syntactic opaque argument in `ev_call`** (chosen, y1): as above. Pro: no value kind, one shared helper, every non-call use refused for free; Con: an address that is stored or compared stays refused (about 2 of 141), and a dereferencing use later needs a view.
- u2 **Deref-able view allocation** (chosen at x2, superseded by y1 after round 3): `V_PTR` into a view `Alloc` whose `farr_of` redirects to the parent's field array. Round 3 found the redirect serves only an inline read `*&p->x` (no corpus site), stores through a view stay refused (`ptr_root` would duplicate path allocations, banner 6), and the 109 corpus call-argument sites get the same result as u1; so it costs a `scan_nodes` case, an `Alloc` flag and a `farr_of` branch for no yield. Revive it if a corpus contract needs an inline read of a field address.
- u3 **`V_ADDR` value kind**: Pro: reads naturally in `ev`; Con: `cnd` makes it a zero-width constant, `bv` refuses it before `ev_call` can accept it, the contract loops skip it, `TK_RET` and `TO_RESULT` pass it unchecked: each needs its own refusal and test.

A callee with a usable contract is refused (the alternative, inventing a fresh allocation for its parameter, is decided against: it fabricates a length).

## Steps (each its own commit)

C1 (done 2026-11-27, ee58247; suite 2598/0, no existing golden changed). Rule 1 in `ev` `TO_ADDR`. Tests (`addr_elem.c`): `&p->data[i]` returned and passed, with `i` out of range (int-element path: no goal; struct-element path: b1 owes `i < len`); `&a[i]` of a local array passed (accepted) and returned (refused); `&p->data[g()]` refused by `unseq` (the load of `p->data` beside a call); `T *q = &p->data[i]; use q` still refused.
C2 (done 2026-11-27: split 996ca66, rule 2 next commit; suite 2606/0, no existing golden changed). `field_base` split out of `field_access` (mechanical; the suite is the check), then rule 2 in `ev_call` with its two new refusals. Tests (`addr_arg.c`, `addr_refuse.c`): `use(&p->m)` to a contract-free callee proved, a field read before and after the call not equal; `use(&p[i].m)` with `i` unconstrained not proved, constrained proved; `use(&p->nx->m)` with `requires $len(p->nx) >= 1` proved, without not proved; `&p[g()].m` proved with the call's havoc applied, `&p[i++].m` with a local `i` keeps the store (a parameter `i` is refused by `ev_store`); a decayed `p->w` passed; `&local.f` passed; a callee with `requires` given `&p->m` refused; `&p->next` refused; return, compare, store, `(long)`, `!&p->a`, `if (&p->a)`, `f((long)&p->m)`, `f(g(&p->m))`, `f(c ? &p->m : 0)` each refused with "the addr operation".
C3. Closing: regenerate the goldens whose text changes (only "the addr operation" refusals that now succeed; check each diff), corpus rerun against `~/cp/ob2` (expect nothing lost, translated and reaching up; record the delta), `bench/tools/gate.sh` through `run.ps1`, `docs/PROVE_CORPUS.md` result paragraph, `PARKED.md` rows, `status: done`, one fresh reviewer on the branch (Sonnet, under 300 changed lines).

## End-state fit

- Where: rule 1 is one case in `ev` `TO_ADDR` (`prove_vc.c`); rule 2 lives in `ev_call`, its only consumer, and shares `field_base` with `field_access`, so field-chain evaluation has one owner.
- Replaces: the single `unsup("the %s operation")` for `TO_ADDR` operands that are not a local object, for these two shapes; `obj_base`'s "alias stays refused" is untouched.
- Deletes: the front half of `field_access` (moved into `field_base`). No value kind, no flag, no per-field-kind branch: integer, struct and element take the two paths by operand shape.
- Guard: one test file per refusal reason, and "no function lost" in the corpus comparison. No measurable drift class is removed, so no ratchet check (stated, not omitted).

## Not in this plan (to `PARKED.md` at C3, with these reasons)

- Indexing the decayed inline array member (`t->w[a/64]`, 18 functions) and comparing it (`ch->p != ch->buf`, 2): (built since, 2026-11-30: `PROVE_ARRAY_MEMBER_PLAN.md`) an inline array in a struct is not an allocation in the model; an access problem, not an address problem. The decayed array as a call argument (2) is covered by rule 2.
- A pointer local bound to `&p->f` then dereferenced (0 corpus sites); returning a field address (1).
- A callee with a contract given an interior address (no corpus callee; deciding against a fabricated allocation).
- `&scalar` out-parameters (30), string-literal decay (38), call-result pointer locals (139): separate blockers.

## Review log

- Round 1 (two fresh Sonnet, 2026-11-27: one adversarial against the source, one cut-only). Cut-only: remove `V_ADDR` and its audit, decide opaque arguments syntactically in `ev_call`; merge the contract refusal into the one `ev_call` commit; drop the other Decide options. Adversarial, five material findings against the first draft, all fixed above: (6) a field address owes the b1 valid-pointer check (`usep(p+i)` shows it); (7) the chain's base expression must be evaluated so its effects (`p[g()]`, `i++`) are kept; (8) `cnd` would turn a `V_ADDR` into a zero-width constant; (9) `bv` refuses before `ev_call` can accept; (10) the contract refusal must land with the first commit. Also fixed: a pointer-typed field address refused (12), the type-pun check shared through `field_base`, the evidence counts (140 of 141 classified; 74 other first-stop shapes), the A1 test text for struct-element paths, `&a[i]` of a local named. Not fixed, by decision: a contract that never names the opaque parameter is refused anyway (11).
- Round 2 (one fresh Sonnet, 2026-11-27, adversarial plus implementability; existing-behaviour probes `~/scratch-addr2`). Nothing material. Lowering confirmed (no node between the call and its `addr` argument, `TT(c)` included); `unseq` runs before `ev_call`, so the syntactic skip does not bypass it; call havoc is total, including local objects; aliased arguments to a contract-free callee are already accepted today, so rule 2 adds none. Fixed (minor): the `field_base` description (the record test is inside `ptr_compatible`, not `path_key`); pointer-typed casts only; fallback when `field_base` refuses; "two new refusals"; two wrong tests (`&p->data[g()]` is refused by `unseq`; `i++` needs a local); the decayed-pointer-array note; the declared-after contract gap named as existing. Full pass clean after the fixes: no further round (the findings were plan text and test design, no design change).
- Round 3 (two fresh Sonnet on the view-allocation design u2, 2026-11-27, adversarial and cut-only). Not clean; the design was then replaced by u1 (y1), so its findings are history: stores through a view are refused, coverage splits by base (only a parameter or local-object base can prove the valid-pointer goal; a path base goes from unsupported to not proved), unions and atomic wrappers stay refused, and the view buys nothing over u1 for the corpus.
- Round 4 (u1): not needed (rounds 1-2 reviewed it); see round 5 below.
- Round 5 (C3 final review, Sonnet adversarial, ~120 probes, 2026-11-28): nothing unsound introduced; three low findings parked (cast to a larger pointee, pointer field wrapped in a struct, contract declared after the call). Repros: `use_big((struct Big *)&p->m)` proved, same as `(struct Big *)p` before this change.
