---
status: active
---

# `--prove`: a call's pointer result as an allocation

Goal: a pointer-returning call used anywhere (`lookup(c)->k`, `getbuf(c)[i]`, `use(&lookup(c)->m)`, `T *d = lookup(c)`) is evaluated to a fresh allocation, so functions that stop at "a call with a pointer result" or "a field of a pointer that is not a parameter plus an index" translate. Decisions (user, 2026-11-28): **a1** no validity assumption; **b1** one mechanism for the inline call and the call-result local.

## Evidence (survey of `~/cp/arg1`, 2026-11-28, Sonnet, sample of 65 per reason)

- "a field of a pointer that is not a parameter plus an index" is first-stop for 513 functions, 253 with no other reason. A field of a call result is 32% of the sample, 18 of 65 with no other scan-time reason: about 142 functions, 95% interval roughly 90 to 195. Of 14 bodies read, 9 looked translatable, 5 hit a later blocker.
- It is a scan-time ceiling. P1's ceiling was 127 and gave 8; P3's about 185 gave 99. Expect 15 to 50%, **lower** after the prototype (below): compound assignment (`->k += 1`, `->k++`, `[i] |= 1`) and a result passed to a `void *` parameter (`memcpy(d, getbuf(c), 4)`, `free(lookup(c))`) stay refused.
- Today a call-result local owes a bounds goal it cannot prove (`ptrlocal_call.expected`: `bounds read d`, `$len(d) = 0`). Under a1 so does an inline result: most newly translated functions **translate and report "not proved" on each dereference of a returned pointer**, their other goals proving. The corpus "reaching" count overstates proofs; the report states proved goals separately.

## Design

**One allocation per call node.** The result of a direct call returning a pointer is the `PAR_LOCAL` allocation keyed by that call node, whether the call is a local's initialiser or sits inside an expression.

- **Home: one `node_alloc(x, parent, node)` replaces `lit_alloc`** (`prove_state.c`): the four-line scan matching `parent`, `sym == SYM_NONE`, `poff == node`, with the single `x->pool` guard (spec-stub node numbers belong to another function). A string literal is `node_alloc(PAR_OBJ, TO_STR node)`, a call result `node_alloc(PAR_LOCAL, TO_CALL node)`.
- **Type.** `make_alloc(x, SYM_NONE, et, PAR_LOCAL, call_node, 0, name)`. `et` is the call's own pointee when it is non-void. A `void *` result (`malloc`, `generic()`) takes the pointee of the first non-void pointer `TO_CAST` above it, found when the scan reaches that cast (lowering makes every implicit conversion an explicit `cast`, and kids precede parents). No pre-pass, no `top[]`. Cost: `char *p = (char *)lookup()` with `lookup` returning `struct N *` keeps the allocation typed `struct N`, so the use through `char *` is refused like a cast of a parameter (`ptr_compatible`); checked on the corpus in R1. A void pointee with no non-void cast above makes **no** allocation, guarded explicitly with `tkind(pt) != TY_VOID` before `make_alloc` (otherwise `make_alloc` notes "the pointer X to a non-integer" and changes the refusal text), so `malloc(8);` and `f(malloc(8))` keep refusing "a call with a pointer result".
- **Scan.** `scan_nodes` makes it at a pointer-typed direct `TO_CALL` when `!x->pool`. No direct/variadic test in the scan: `ev_call` already refuses those, and a never-evaluated allocation is harmless.
- **Name.** `<callee>()@line:col` of the call (for example `bounds read lookup()@12:5`, `$len(lookup()@12:5)`). Plain `<callee>()` was ambiguous (two calls to one callee printed identically in the prototype). `scan_fields` (prove_state.c:564) prints `al.name`, not `sym_name(alloc.sym)`, for every node-keyed allocation (it printed "unnamed").
- **Evaluation.** `ev_call` replaces its `bound` test by `r.al = node_alloc(x, PAR_LOCAL, n)`; a pointer result with no allocation refuses as today. The V_PTR is offset 0. `ptr_root` gains `case TO_CALL: return x->pool ? -1 : node_alloc(...)` so `deref`, `ptradd`, field chains (`chain_alloc`, `path_key`) and `make_path` on a field of the result resolve unchanged.
- **Call-result locals become aliases.** `bind_local`'s `TO_CALL` branch is deleted. Its alias branch is entered only when the peeled initialiser is `TO_LOAD` or `TO_ADDR` (prove_state.c:457), so the condition gains `TO_CALL` (the `while (TO_CAST)` peel there stays: the condition tests the peeled op). **Deleted with it:** `Ctx.inbind`, `bindcall`, `bindal` (`prove_int.h:61-63`), the `own` block in `do_stmt` (`prove_run.c:202-210`) and its resets (`do_stmt` :212, `guard` :269), the "pointer local used in its own initializer" test in `ev_load` (`prove_vc.c:329-330`: reading a local inside its own initialiser is indeterminate, so undefined behaviour, which a proof ranges over executions without), and `ev_call`'s `bound`. **Kept:** the `do_stmt` check that a bound local's initialiser evaluates to its allocation at offset 0, now for both alias kinds: it refuses live declaration clones.
- **Banner.** Entry 7 becomes "the object a call returns is one new object per call site (the same one in every iteration of a loop), distinct from the parameters and from local objects". Nothing is assumed about the pointer's validity: a dereference owes `i < len` for a free `len` and is not proved unless a contract gives the length (a1).
- **Stale text to fix:** the `Alloc` comment (`prove_int.h:31`, "PAR_LOCAL for the object a call returns into a local"), the `make_alloc` and `bind_local` comments, the `PAR_LOCAL` enum comment.
- **Unchanged:** a pointer used as a condition or compared stays refused (nullness is parked, P2); two effectful operands stay refused by `unseq` (`lookup(a)->k + lookup(b)->k`); a call in a spec is already rejected at parse ("a spec must not have side effects").
- **Newly accepted, intended:** a discarded pointer call (`lookup(c);`, `(void)lookup(c);`) translates, owing only the callee's `valid pointer` goal; `return lookup(c);` and `return getbuf(c)+1;` translate (a `PAR_LOCAL` is not `under_obj`); `int *p = getself(p);` translates with no goals (the self-initialiser check is gone; undefined behaviour, as above).
- **Refusal text shifts (expected):** `char **`, union and incomplete-struct results read "the pointer getpp() to a non-integer / union / incomplete struct" instead of "a call with a pointer result"; `(long)lookup(c) != 0` reads "a comparison or pointer used as a value"; the `scan_syms` refusal "a call in a function with a conditional expression value and memory" now also fires for a function whose only memory is a call result (204 functions stop there today; the count rises, not measured).

Soundness. A call makes every field array fresh (the `ev_call` havoc loop), so a read through one call's result after another call carries no stale fact. Two results are distinct allocations although a callee may return the same pointer twice: banner entry 7 covers it, and the one case that proves a false thing needs two returned pointers aliasing with a write through one read through the other (`al1` today proves `ensures return == 1` over two `lookup(c)` locals written 1 and 2: unchanged, documented). The inline form cannot show it, since each statement's call havocs memory. No validity is assumed, so a NULL or short result shows as a not-proved bounds goal.

**Dead-clone hazard (latent).** `tcfg.c` `rebuild`/`clone` reuses unchanged kids, so a call node whose arguments contain `&&`, `||` or `?:` can have a dead original and a live clone, each with an allocation; `bind_local`'s first declaration could bind the dead copy's, and the `do_stmt` check then refuses the live initialiser (PROVE_POINTER_LOCALS_PLAN round 4). Eight probes could not reproduce it: all were refused earlier ("a register of a type outside the subset", or the hascall+hasreg+memory rule). Node-keying relies on those refusals; the failure mode is a refusal, not a wrong proof. PARKED row added in R2 with the trigger "those refusals are lifted".

## Decide (settled 2026-11-28: a1, b1)

Searched: assuming validity for typed results (a3) and all results (a2) (rejected: a `malloc` NULL check missed would report proved); a local-keyed allocation beside a node-keyed one (b2) (two mechanisms for one job); a new `Alloc` field for the key (`poff` is free for `PAR_LOCAL`, as for `PAR_OBJ`); a table of call sites (not needed: the scan is four lines); an `ensures`-driven length (no corpus callee has a contract); a `top[]` pass for the outermost conversion (cut: scan order gives the same, at the cost of one refused idiom); a separate `call_alloc` (cut: one `node_alloc`). Removed from the first draft: `top[]`, `call_alloc`, the scan's direct/variadic tests, three test files.

## Steps (each its own commit)

R1. The mechanism and the unification: `node_alloc` (replacing `lit_alloc`), scan, `ptr_root`, `ev_call`, `bind_local` (+ `TO_CALL` in its condition), `scan_fields` name, the deletions, the banner text and stale comments. Tests (TDD: watch each fail first), three files:
- `callres_inline.c`: `lookup(c)->k` read and write, `getbuf(c)[i]`, `use(&lookup(c)->m)`, `lookup(c)->next->k`, `*getbuf(c)`, a call in a loop (one allocation, havoc each iteration), two statements reading different calls (independent values; a callee returning its argument proves no equality), `return lookup(c);`, a discarded `lookup(c);`: translated, each dereference not proved with `$len(lookup()@..) = 0`, other goals proved.
- `callres_cast.c`: `(struct N *)generic()`, `struct N *n = malloc(..)`, and `char *p = (char *)lookup()` (refused or accepted as the build decides, recorded).
- `callres_refuse.c`: `malloc(8);`, `f(malloc(8))`, `lookup(c)->k += 1`, `memcpy(d, getbuf(c), 4)`, a condition on a result, a compare, `lookup(a)->k + lookup(b)->k`, a variadic call, an indirect call.
Existing goldens regenerated, each diff read (prototype: exactly these, nothing else): `ptrlocal_call` (names only: `d`→`lookup()@..`, `b`→`getbuf()@..`, `n`→`malloc()@..`, and banner entry 7); `call_refuse` line 3 (`ptr_result` now translated, `bounds read ptr()`); `ptrlocal_refuse` lines 17-18 (`call_deref`, `call_nested` translated), 23 (`self_call` translated, 0 goals), 24 (`int_to_ptr`: message "a cast to a pointer" → "the pointer local q"); `prove_fuzz.c` one refusal message. Check: the suite, `prove_sum` and `hash.h` unchanged, and a corpus rerun against `~/cp/arg1` (translated, reaching, proved separately; nothing lost; count of `char *p = (char *)call()` shapes).
R2. Closing: gate through `run.ps1`; `docs/PROVE_CORPUS.md` (proved-goal delta separately); `PARKED.md` (compound assignment on a result, a result to a `void *` parameter, the dead-clone note, `char *` view of a typed result); docs with old wording: `PROVE_CALLS_FIELDS_PLAN` item 8e (mark built, note that a1 owes a bounds goal where 8e said none) and line 55, `PROVE_OBLIGATIONS_DESIGN:24`, `PROVE_POINTER_LOCALS_PLAN:14-19`, `PROVE_LOCAL_OBJECTS_PLAN:11`, `PROVE_LITERAL_PLAN` (says `lit_alloc` was cut; now `node_alloc`); `status: done`; one fresh reviewer.

## End-state fit

- Where: `node_alloc` in `prove_state.c` (literals and call results, one lookup); the scan in `scan_nodes`; the result in `ev_call`; the resolution in `ptr_root`.
- Replaces: `lit_alloc`; the "a call with a pointer result" refusal for a non-void result; the local-keyed call allocation and its `inbind/bindcall/bindal` state.
- Deletes: `lit_alloc`, three `Ctx` fields, the `own` block, the self-initialiser check, `bind_local`'s call branch and cast peel.
- Guard: tests per refusal; the corpus "no function lost" comparison. No drift class is removed, so no ratchet (stated).
- Special-case check: none added; a call result is one more node-keyed allocation, like a literal; one mechanism covers inline and local.

## Not in this plan

- Nullness and a pointer used as a condition (378 first-stops; `PARKED.md` P2, held).
- A returned length from a contract, `$result` of a pointer result.
- Compound assignment and increment through a result (lowering spills the lvalue into a `TO_TMP`), and a result passed to a `void *` parameter.

## Review log

- Round 1, cut-only (Sonnet): design near minimal; cut `top[]` (C1), merged `lit_alloc`/`call_alloc` (C2), dropped the scan's duplicate tests (C3), folded tests to three files (C4); confirmed the deletions by grep and that the `do_stmt` offset-0 check must stay.
- Round 2, adversarial with an R1 prototype in WSL (Sonnet): the literal R1 built in about 60 lines, 3 golden files differ (listed above), no soundness hole. Caught: the alias branch needs `TO_CALL` in its condition (1); an explicit void guard (2); unlisted golden flips and `self_call` (3); ambiguous witness names (4); `scan_fields` "unnamed" (5); `x->pool` in `ptr_root` (6); dead-clone hazard (7); refused idioms lowering the ceiling (8); newly accepted shapes (9); stale comments and docs (10). All folded in above.
