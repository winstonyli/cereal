---
status: done
---

# `--prove`: inline array members as child allocations

Superseded in part by `docs/PROVE_WINDOW_PLAN.md` (2026-12-12): an array member is an array window over its parent's arrays, no longer a child allocation with arrays of its own.

Goal: stop refusing "the addr operation" on an inline array member of a struct (`t->w[a & 3]`, `t->w` as a value, `&t->w[i]`, `ch->p != ch->buf`) and a pointer comparison between two pointers.

## Evidence (survey and two scratch prototypes, 2026-11-30, WSL `~/cp/cr_arr`, `cr_pro`, `cr_pro2`; a Sonnet agent's figures, the final build re-run by the author)

- 31 corpus functions (by unique name; the parked row said 20) stop first on "the addr operation" applied to an array member, 2 more earlier on a store through a decayed member. 20 index an int or char element array, 2 compare (`chain_free`, `kids_free`), 9 index a pointer- or struct-element array.
- Built as below, against the base (`cr_e2`): translated 667 -> 686, reaching +16, fully proved 262 -> 265, proved goals 1120 -> 1159, no function lost (`~/cp/cr_arrfin`, gate 2617/0, san 0, run `2026-11-30-arrmember2` in `docs/runs.md`).

## Design

- **A member is a child allocation of its parent.** Where a decayed array member (`TO_ADDR` of a `TO_FIELD` of array type) occurs, `scan_nodes` makes one allocation (`make_alloc`, `sym = SYM_NONE`, `parent` the struct's allocation, `poff` the member's byte offset, `nelem` the declared length), found again by `path_find`. `ev` of the address returns it at offset 0; `ptr_root` roots stores and aliases at it. Everything downstream (`access`, `in_object`, field arrays, call havoc, `ptr_isnull`) is unchanged: the child has `nelem`, so a constant in-range index owes no goal and its nullness is false.
- **When a member is an allocation (`scan_nodes`).** The field chain is rooted at a parameter's dereference or a local object, the parent allocation's struct is the type the chain dereferences (`rec_of`: a cast to a larger struct finds no member), and the member is a named field and the only one over its bytes (`member_alone`: the members of an anonymous union share bytes with a scalar, which would be a second model of one memory). Both holes were found by the review round (`cast_small`, `cast_local`, `cast_content`, `anon_union` in `tests/prove/array_member.c`); `ev` needs no check of its own, since `path_find` finds only what was scanned.
- **A path parent owes `0 < len(parent)`, like a pointer-field load** (`valid pointer for ...`); a parameter struct (`param_rec`) and a local object owe nothing.
- **Pointer equality.** `==` and `!=` between two pointers: one allocation compares as the two offsets; two allocations are a fresh Bool (`peq<n>`, objects can be adjacent, a one-past-end pointer equals the next object's address), so nothing is proved of either branch. `<` and `>` stay refused. Nullness compares are unchanged.
- **Banner entry 6** now also names the array member: a pointer field can point into a member of its own struct (`ch->p = ch->buf`), and the model treats the two as distinct allocations, so a proof is false where they alias. The member is a child of a parameter or object, so it carries bit 64 whenever one exists (the one banner phrase in 20 goldens changed).

Searched: (1) a strided field array of the parent (`k*N + j`, no new allocation) removed nothing: it gives no pointer value for a compare, an alias or a call argument, and covers only `p[k].w[j]`, which stays refused; (2) a per-pointer-field "may point into" relation removed nothing and is the pointee model (parked). Nothing removed.

## End-state fit

- Member lookup lives beside `path_find` and `make_alloc` in `prove_state.c` (the one table of allocations); `ev` `TO_ADDR` and `ptr_root` are the only readers. Nothing new in `Alloc`, `Val`, `FArr` or `St`.
- Replaces the refusal "the addr operation" for an array-typed `TO_FIELD` and "a pointer comparison" for `==`/`!=` of two pointers. Deletes nothing else; the refusal tests that named these shapes (`field_refuse` `arr`, `obj_refuse` `member_array`, `lit_refuse` `compare`, `null_value` `ptr_ptr`/`ptr_off`) moved to `tests/prove/array_member.c`.

## Not built (parked rows in `PARKED.md`)

- Arrays of pointers: loads built afterwards (section below); stores, copies and the address of an element stay refused, pointers to pointers wait on the pointee model (g2).
- `p[k].w[i]` for `k` other than 0 ("an array member of an indexed element"), flexible array members, arrays of arrays, unions: refused.
- Interior pointer locals (`int *q = &x->tab[i]`): refused as for an array object (a local alias is at offset 0).
- A callee contract on a member's length: the length is now known, but nothing applies it.
- Initial values of a local struct's member (L2): free contents, as for any local object.

## Pointer elements (loads only, 2026-11-30)

- **Built:** `p->ptrs[i]` (an inline array of pointers) gets the member's child allocation like an integer member (`obj_shape` admits a pointer element for a struct member only, no `FArr`), and a load of an element is a path allocation keyed `(member allocation, the DEREF node)`: the same `path_key` / `make_path` / `path_find` as a pointer-field load, so one load site is one object whatever the index or iteration. Nullness and bounds follow the existing rules; no new `Alloc`, `Val` or `FArr` field.
- **Refused:** a store into an element, a struct copy, the address of an element, a union holder (all by existing refusals, plus "the address of a pointer element"). The change gives reach, not proofs: the loaded pointer's length is free, so its dereference is never proved.
- **Limits (banner entry 6):** two loads of one element are two objects (`two_loads`: a false proof of a branch that is live in C when the two alias), an element is distinct from every parameter (`alias_param`), a call does not re-point an element. A pointer field does not have the first limit (two loads of `p->f` share one allocation).
- **Measured** (run `2026-11-30-ptrelems`, `docs/runs.md`): translated 686 -> 689 (`mt_free`, `file_binding`, `cbind_type`), proved goals 1159 -> 1161, fully proved 265, nothing lost; `ident_by_id` and `srcmgr_file` stop on pointers to pointers, `probe` on an element's address, `cenc_arena` unchanged. A first prototype with an `Alloc.pelem` flag (+69/-7 lines, 8 special-case sites) gave the same corpus; this form is +49/-12 with no flag.
- **Searched:** a per-member allocation without a bounds goal removed nothing (the index needs the declared length). Both small cuts were tried 2026-11-30 and left: dropping `obj_shape`'s `member` argument moves the pointer gate to the local-object call site (diff +6/-6, no net cut, and a plain pointer local must then be refused there too); `ptr_elems` cannot fold into `farr_of`, which refuses where `ptr_elems` answers a question.
