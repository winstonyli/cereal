---
status: done
---

# `--prove`: string literals as allocations

Goal: stop refusing a string literal used as a call argument, indexed, or bound to a pointer local (`strcmp(s, "a")`, `"bwlq"[i & 3]`, `const char *p = "abc"`). Today `ev` `TO_ADDR` refuses `addr(str)` ("the addr operation") because `obj_base` (`prove_state.c:169`) accepts only a `TO_SYM` operand. Independent of `docs/PROVE_ADDR_PLAN.md` (C2/C3): the literal case lives in `scan_nodes` and `obj_base`, not in the `ev` `TO_ADDR` case that plan edits.

## Evidence (w3 survey and a round-1 re-run, 2026-11-27, `~/s6`, `~/s6r`)

- 41 functions in `~/surv5/addr3.json` have "op26" (the addr operation) in their reason (29 only that, 12 with others). `PROVE_ADDR_PLAN.md`'s "38" is that plan's own first classification of the 215 first-stop rows; the 41 is the file's count.
- Shape: `str <bytes> char[N]` then `addr` (type `char *`), then an optional `cast`; `N` includes the NUL; a wide literal is `str u4 .. int[N]`. Uses: call argument (nearly all), indexed (`suffix`), returned (`srcmgr_line_text`).
- Yield, re-run by the round-1 reviewer with a faithful proxy (each literal group replaced by a local `char L[N]` of the real constant length, one `--prove` run per function): of the 29 pure-op26 functions **23 translate, 22 reach a goal**; the 6 that stay out are `word_key`, `is_qualifier`, `attr_norm`, `rpc_log`, `memset_args` and `srcmgr_line_text` (a returned pointer, refused by `TK_RET` as "the address of a local"); of the 12 mixed functions 0 newly translate. The earlier 75-95 estimate (literals plus variadic) is superseded.

## Design

**One allocation per `addr(str)`.**

- `scan_nodes`, for a `TO_ADDR` node whose operand is a `TO_STR` and `!x->pool`, makes one `Alloc` through `make_alloc(x, SYM_NONE, et, PAR_OBJ, (uint32_t)str_node, ne, "a string literal")` with `ne` and `et` from `obj_shape(x, str_ty, &et)` (the literal's array type: `N` elements, integer element type). `poff` is unused for `PAR_OBJ` and holds the `TO_STR` node index as the key; a node seen twice makes one allocation (lookup first). Creating only under `TO_ADDR` leaves out the `TO_STR` kids of a local array's initialiser (`char b[4] = "ab"`) and lowering clones. Its `len` is the constant `N` (`prove_run.c:398` derives it from `nelem` as for a local array).
- `obj_base`, after its `TO_ADDR` unwrap, gains one branch: if the operand is `TO_STR` and `!x->pool`, return the allocation found by a four-line scan of `x->al` for `parent == PAR_OBJ && sym == SYM_NONE && poff == node` (beside `path_find`, whose `parent >= 0` guard cannot match it), else -1. The `!x->pool` test in both places is load-bearing: a spec tree (`spec_term` switches `x->L` to a callee's or the inherited stub, with different node numbering) must never resolve a literal to an unrelated allocation of the current function, so a literal in a callee's or an inherited prototype contract stays refused as today. A literal in the function's own `requires`/`ensures` lives in `x->L` (`pool` NULL) and is accepted: `$len("abc") >= 4` is sound there. A literal allocation adds an `FArr`, so `scan_syms`' "call plus `?:`/`&&`/`||` plus memory" refusal now also covers a function whose only memory is a literal (already true of the proxy behind the yield).
- Everything else follows with no change: `ptr_root` maps `TO_ADDR` to `obj_base`, so `ptradd(addr(str), i)`, `deref` and `cast` resolve; the `ev` `TO_ADDR` case sees `a >= 0` and returns a `V_PTR` at offset 0; `make_alloc` gives the char array its one `FArr` and `elem_bytes` (so `TO_PTRADD`'s stride test passes); `in_object` holds (a constant index in `[0, N)` owes nothing, any other owes `idx < N`); b1 does not apply (not `rec`); `ptr_compatible` refuses a callee with a usable contract given another element width.
- **Pointer locals:** `bind_local` binds an initialiser `addr(...)` whose `ptr_root >= 0`, so `const char *p = "abc"` becomes a static alias of the literal and `p[i]` and `f(p)` are accepted (sound: an alias is never reassigned). This was not the survey's assumption; corrected from "refused".
- The bytes feed only `$len`: `mem0` is free, so `"abc"[1] == 'b'` and `strlen("abc")` are unknown (sound; parked).
- **No `ro` flag and no store refusal.** A store through a literal is undefined behaviour and a proof ranges over executions without it, so modelling the literal as an ordinary writable array with free contents is a superset; the prover does not refuse stores to `const` locals either. A callee writing through a literal argument is covered by the `ev_call` havoc of every field array (`scan_syms` sets `stored` on each `FArr` when a call exists).
- **No banner change.** A local object (`PAR_OBJ`) sets no assumption bit in `make_alloc` and a literal does likewise: aliasing between a literal and a parameter is observable only through a write to it (UB) or a pointer comparison (refused). Entry 4 (no lifetime model) is unaffected: a literal has static duration.
- Unchanged and out of this plan: variadic calls (`t->width`), a pointer result, a pointer used as a condition (built since: `docs/PROVE_NULL_PLAN.md`), `?: between literals (it now fails as "a register of a type outside the subset" or the call-plus-conditional refusal, not "the addr operation": goldens that carried the old text change), a NULL argument (built since: the same plan), the comma operation, a compound literal `(char[]){"ab"}`, and returning a literal (`TK_RET` "the address of a local"). (Nullness is planned, not built: `docs/PROVE_NULL_PLAN.md`, draft 2026-11-29; this line holds until it lands.)

## Steps (each its own commit)

L1. The `scan_nodes` and `obj_base` branches. Tests (`tests/prove/lit_*.c`): `lit_basic.c` (`strcmp(a, "x")` to a contract-free callee: translated, no goal); `lit_index.c` (`"bwlq"[i & 3]` proved; `"bwlq"[i]` not proved at i unconstrained; `"bwlq"[4]` owes nothing; `"bwlq"[5]` not proved); `lit_callee_len.c` (callee with `requires $len(s) >= 4`: `"abc"` (N=4) proved, `"ab"` not proved); `lit_local.c` (`const char *p = "abc"; return p[i & 3]` proved, `p[i]` not proved); `lit_spec.c` (a prototype contract containing a literal, called from a caller, stays refused as "the addr operation"; a definition inheriting it likewise; a literal in the function's own `requires` is accepted); `lit_refuse.c` (variadic, pointer compare, `?:` between literals, NULL, return of a literal: reasons recorded in the golden). No existing golden changes (round 2 ran all 266 `tests/prove` and the `prove_sum` goldens with the change, `ptrlocal_alias` and `call_unused_local` included); the `lit_*` goldens are new.
L2. Closing: corpus rerun against `~/cp/ob2` (translated, reaching and proved separately; expect about +23 translated and +22 reaching on the 41, nothing lost), `bench/tools/gate.sh` through `run.ps1`, `docs/PROVE_CORPUS.md`, `PARKED.md`, `status: done`, one fresh reviewer.

## End-state fit

- Where: a literal is one more kind of `Alloc` made by `scan_nodes` beside parameter, call result, object and path; its resolution is in `obj_base`, the one function that answers "which local object does this operand name".
- Replaces: the `unsup("the addr operation")` refusal for `addr(str)`. No `ev` change, no new field, flag, table or banner entry.
- Deletes: nothing in code; the PARKED row for literals is rewritten when this lands (the stale "held for pointer locals" is already fixed).
- Guard: a test per changed refusal; the corpus "no function lost" comparison. No measurable drift class is removed, so no ratchet (stated, not omitted).
- Special-case check: none added; the literal is a local object whose name is its node.

## Not in this plan (to `PARKED.md` at L2)

- Literal byte values (`strlen("abc")`, `"abc"[1]`): trigger, a corpus function that needs a literal's contents.
- Variadic or no-prototype calls (`printf`, `sscanf`): the 42 variadic-only functions need both.
- `?:` choosing between literals (`Val.al` is static); a char array initialised from a literal; a compound literal.
- Returning a literal (`TK_RET`'s "address of a local" for a static-duration object): `srcmgr_line_text`.

## Review log

- Round 1 (fresh Sonnet adversarial and cut-only, 2026-11-27; the adversarial one re-ran all 41 proxy cases). Material: (1) lookup by node id inside a spec tree aliased another function's literal: `!x->pool` in `obj_base` too; (2) `const char *p = "abc"` is accepted, not refused (text and tests fixed). Cuts taken: `x->lit` and `lit_alloc` (the node index rides in `poff`; the scan is now the general `node_alloc`, shared with call results, `docs/PROVE_CALLRES_PLAN.md`), the `ro` flag and store refusal, the banner reword, the redundant refusal list. Minor, fixed in text: `"bwlq"[4]` owes nothing (the NUL value is unknown), `$len` of a cast literal is accepted (claim dropped), `TK_RET` (not `TO_RESULT`) refuses a returned literal, the `?:` reason changes, creation only under `TO_ADDR`, `srcmgr_line_text` listed as a seventh blocker.
- Round 2 (one fresh Sonnet adversarial, which implemented L1 in a scratch copy `~/s7q`, about 12 lines; 2026-11-27). Nothing material: no clash with the `poff` key, stores through a literal prove normally and soundly, `!x->pool` covers every non-own tree, `bind_local` binds correctly, all 266 goldens and `selftest prove` unchanged, the L1 expectations reproduce. Minors fixed above: own-spec literals are accepted (the `lit_spec` expectation), no existing golden changes, the `FArr`-and-`?:` refusal note. Two same-text literals hold independent contents (incompleteness, not unsoundness). Cosmetic witness wording ("a string literal") left.
