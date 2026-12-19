<!-- agent report, e3 rep, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/e at the time -->

HEADLINE: "address of an integer local" is the only refusal of 146 corpus functions now (not 113). d1 added 34 of them: 33 previously stopped on "variadic call; the addr operation". All 146 are out-parameters passed to a call. A throwaway unsound prototype that gives `&n` a one-cell allocation of its own translates +120 functions and reaches +116, with +26 fully proved and +1304 proved goals of +1699 new goals. I recommend design D1 (below): an address-taken integer becomes a one-cell object keyed by symbol, forgotten at every call. I built nothing for real and did not touch the checkout or ~/cereal-s1.

COUNTS (measured, on ~/g2r4/x/d1/out_c)
- Only-reason "the addr operation": 146 distinct function names. Re-count of the old baseline ~/g2r4/out/le_t1 with the same script gives 112, so the survey's 113 holds there.
- First-reason "the addr operation": 162.
- A name-keyed count overstates slightly where two functions share a name (see init_elems below).

CLASSIFICATION OF USES
I added a debug print to my own tree at scan time (no behaviour change: corpus tuple identical to baseline). Counts are address-of-integer-symbol uses in the 146 only-reason functions.
- **Out-parameter to a call:** 212 direct plus 23 through a `(void *)` or similar cast, in 146 of 146 functions, so 100%. The local is a plain local in 225 uses and a parameter in 10.
  - 90 functions have one such use, 40 have two, 16 have three to six.
  - 133 functions use a single callee.
  - Callees are project functions, not scanf: `type_size(tt, ty, &ok)` (37 uses, 31 functions), `srcmgr_linecol(&line)` (35, 14), `mk(&id)` (13), `pq_linecol` (12), `slen`, `srcmgr_line_text`, `plus_split`, `getc_at`, `req_pos_in`, `unwidened`, `ttext`.
  - Examples (file:function, variable): src/c/ccall.c:bt_cmp (ok1), src/c/cattr.c:cdecl_line_start_loc (line), src/c/tast.c:load (id), src/lsp/features.c:lsp_folding (l1), src/c/eval_libc.c:put_string (n), src/c/cwarn_expr.c:ptr_plus_warn (pn), src/c/cidxstore.c:store_project_id (build_id, a parameter).
- **Pointer local aliasing it (`p = &n`):** 0 in the only-reason set.
  - Across all functions, 8 stores of an integer local's address: 3 into a lowering register (src/c/cspec.c:specs_visit `nl`, src/c/eval_run.c:lazy_fill `one`, src/main.c:parse_one `tast_bad`), 2 through a cast into a register (src/c/csymidx.c:cindex_rename_plan `d`, src/c/eval.c:ev_node1 `a`), 2 into a field (src/lsp/indexsum.c:indexsum_main `cancel`, src/main.c:main `run_status`), 1 into a symbol (src/c/type.c:type_size `dummy`).
  - These functions also have other refusals, so none is a lone-reason case.
- **Compare or arithmetic on `&n`:** 0 anywhere.
- **Overflow builtins:** 40 functions pass `&n` to an intrinsic (`__builtin_*_overflow`), e.g. src/c/casm.c:ia_binop `sr`. The intrinsic is refused separately ("the intrin operation"), so D1 would not unblock them alone.
- **Wider picture, all functions:** `&n` as a call argument occurs in 777 uses in 415 functions. Most of those functions have other refusals.
- **Other kinds counted separately:** `&p` of a pointer local (111 functions, the pointer-cell problem), global arrays and records.

HOW --PROVE MODELS THIS TODAY (read, prove_scan.c, prove_state.c, prove_vc.c, prove_call.c)
- An integer local or parameter is a *slot*, an SMT value in `s->loc[i]`, with no address.
- A struct or array local is a symbol-keyed object allocation (`PAR_OBJ`, `make_alloc`). Its contents are field arrays in `s->mem[]`.
- `obj_base` finds an object for `&obj`. For a slot it returns -1, and `ev1`'s `TO_ADDR` raises "the addr operation".
- `prove_call` sets every field array fresh at every call: "callee may store to anything it can reach". Slots are never havocked, because they have no address.
- The parked row "Local object call-forget" (PARKED.md:391) is "decided against" (corpus effect 0). It means every call forgets every local object's fields, and that is sound.
- Pointer locals bind statically to an allocation (`bind_local`, PARKED:318). A pointer local that aliases `&n` would therefore work for free once `&n` names an allocation.
- Key fact: `obj_shape` already accepts a scalar integer as a 1-element object. A one-cell object needs no new allocation kind, only a decision to build it for address-taken scalars.

UPPER-BOUND PROTOTYPES (throwaway trees ~/g2r4/x/e/e3/tree_u and tree_u2, corpus on 204 files; tuples are functions, translated, reaching, fully proved, proved goals, goals)

| | translated | reaching | fully proved | proved goals | goals |
|---|---|---|---|---|---|
| Baseline | 1577 | 1358 | 426 | 6385 | 8861 |
| U1: `&n` gets a dummy one-cell allocation; the slot is made fresh only at calls that receive `&n` | +120 | +116 | +26 | +1304 | +1699 |
| U2: same, but every call forgets every address-taken slot (the D1 call model) | +101 | +97 | +26 | +769 | +1012 |

- No function lost translated, reaching or proved-goal status in either run.
- The one "lost fully proved", `init_elems`, is a name collision. A different `init_elems` (src/c/eval.c) is now translated, with 46 proved and 8 not proved.
- Of the 146 only-reason functions, U1 translates 123 (32 fully proved, 1210 of 1592 goals proved) and U2 translates 105.
- Remaining refusals after U1:
  - 14 are "a loop changes a cell the loop scan missed". In U2 this is 32 of 41, so it comes from forgetting a slot at a call inside a loop. I infer it is an artifact of storing the cell as a slot, since the loop scan already models calls changing field arrays. That is unmeasured.
  - 4 are "a pointer assigned two allocations": fold_flush, add_case_label, bitnot_cmp (bitnot_cmp is a function name that appears in U2's list).
  - 3 are `h_strcpy`, `h_strncpy` and `h_strcat`, "a call with a pointer result".
  - 1 is `plowered` ("addr operation", an address I did not classify).
  - 1 is `goto_flips` ("a pointer put into a local object by its initializer").
- The U1 and U2 proof counts are upper bounds only. The prototype is unsound: stores through `&n` are not tied to the slot.
- False proof witnessed on U1 (`p/b.c`): `int a[4]={0}; int n=0; int *p=&n; *p=100; return a[n];` reports no failing goal. The same read with `n = 100` directly is "not proved (sat)", and the baseline refuses.
- Other holes in U1: it makes one allocation per `&n` occurrence, so `f(&n, &n)` would bypass "aliased pointer arguments". D1 keys by symbol and removes this.
- A sound build lands between U2 and U1. I infer +100 to +120 translated and +770 to +1300 proved goals; a real build would measure it.

DESIGN OPTIONS (ranked)

Searched: I asked what would have to be true for a separate "address-taken slot" concept not to exist. The answer is that the scalar is just a 1-element object, which `obj_shape` already accepts. I also re-tested the opaque-pointer option against it.

- **D1 One-cell local object (recommended).**
  - What it is:
    - Pre-scan the symbols whose address is taken (`TO_ADDR` over `TO_SYM`, integer type).
    - For those symbols, `scan_nodes` makes a `PAR_OBJ` allocation (`make_alloc`, nelem 1) instead of a slot.
    - `ev_load` and `ev_store` for `TO_SYM` route through the existing deref load and store path at (alloc, offset 0). `obj_base` already gives `&n`.
    - A parameter's cell is initialised from its entry value, a local's from its initialiser store, and an uninitialised local is free.
    - Calls forget it through the existing "every field array fresh" rule.
  - Cost: about 60-100 lines (inferred, not built): a deref helper shared with the `TO_SYM` branches, the scan change, entry initialisation, and a look at `prove_frame.c` and the cell scan.
  - Subsumes: `&param` and `p = &n` (the existing `bind_local` path); compare and arithmetic on `&n` as plain pointer values; the 8 alias stores; and, if keyed by global symbol, scalar globals and statics (see below). It does not subsume the 40 overflow-intrinsic functions, which refuse on the intrinsic.
  - False-proof risk:
    - A callee that retains `&n` is covered, because every call forgets every cell. This is the same model as local structs.
    - There is no lifetime model, so `&n` escaping its block is not caught. The banner already says so for local objects.
    - It is an exact model, not an approximation, once forgetting happens at every call.
    - Cost of precision: `n` is forgotten at calls that never see `&n`. U2 measures this at about 40% of U1's proved-goal gain (769 vs 1304). The U2 slot hack is not D1's mechanism, so D1 itself may do better.
  - Pro: the end state has fewer concepts (one object kind). Con: the largest of the three, and it touches the hot load and store path.
- **D2 Slot-backed one-cell allocation (novel; not used by the surveyed designs or by this code today).**
  - What it is: `&n` names an allocation flagged as backed by the slot, and a deref reads or writes `s->loc[slot]` directly, with no SMT array. Calls forget the slot.
  - Pro: no extra SMT arrays; loops treat it as an ordinary slot. Con: a second storage backing for allocations. The 14-32 "loop changes a cell" refusals show the loop scan would need to be taught about call effects on slots. That adds a special case, which is why I rank it below D1.
- **D3 Opaque out-parameter (the U1 shape made sound).**
  - What it is: `&n` is allowed only as a direct call argument (an escape scan refuses every other use), the pointer is never dereferenced by the function, and the slot is made fresh at that call.
  - Cost: about 25-40 lines. It needs a banner assumption that a callee does not retain the pointer. Without that assumption every call must forget the slot, which gives U2's numbers.
  - Covers: all 146 only-reason functions (212 of 212 uses are direct call args) and nothing else. It would be thrown away when D1 lands, so it is not an additive stepping stone.
- **D4 Do nothing.** Not recommended: the PARKED trigger of 20 functions is met several times over (146).

GLOBALS AND STATICS (same unification?)
Measured with a second debug print on the "the global, static or function P" refusal. Over all functions, 516 distinct names have it; 172 have it as their only reason. Kinds among the 172:
- 79 global arrays, mostly constant tables (e.g. punct_ent, is_decl_keyword).
- 42 function symbols used as values (`bdd_vars`, `hygiene_fork`, `include_fork`, `was_taken`). These are function-pointer values, not objects, so this mechanism does not touch them.
- 21 scalar integers (rnd, alloc_redecl, acc_replay).
- 20 pointer scalars (bdd_selftest, attr_ctx_item, check_format_literal, csum_new). These need pointer-cell machinery.
- 10 records (mt_slot, bt_attr, mir_row, tok_at).

A symbol-keyed object with free initial contents, forgotten at every call, is the same mechanism for locals, parameters, statics and globals. It covers about 110 of the 172 only-reason functions (79 arrays, 21 ints, 10 records). The scalar cell on its own gives only the 21 integers. Const tables whose initialisers are known would also need contents (a separate gain). Extra false-proof risks for globals: a parameter pointer may alias a global, so the banner's "pointer parameters are distinct allocations" assumption must be extended (stated, not a hole); threads and signal handlers are outside the partial-correctness model.

RECOMMENDATION
1. D1, keyed by symbol so it can later serve globals and statics. Run it as a Decide group before building, since it is an architectural choice.
2. Take a first number with D1 on locals and parameters only, and compare it with the U2 row above (+101 translated, +769 proved goals).
3. A sound D1 should be checked with the aliased store probe (`p/b.c`) and a retained-pointer probe.

SUGGESTED PARKED-ROW UPDATE (not applied): PARKED.md:350 should say 146 only-reason, 100% direct out-parameters, and cite this survey's numbers. Row 400 (globals) can note that about 110 of the 172 only-reason functions are arrays, records or integer scalars.

DEVIATIONS
- I rebuilt in my own tree three times (one debug tree and two prototype trees). Several corpus runs used the lock.
- One prototype corpus run (first U1 run) was invalid: I launched it without z3 on PATH, so it showed 227 translated. I discarded it and reran.
- My first `nohup setsid` background launch died silently, so I relaunched under the Bash tool's background mode.
- I ran three single-file probes outside the corpus lock.
- No processes left running (checked). Build artefacts are in ~/g2r4/x/e/e3 only.

FILES (WSL)
- ~/g2r4/x/e/e3/an.py, an2.py, an3.py, an3b.py, an4.py: analysis scripts.
- ~/g2r4/x/e/e3/patch1.py through patch5.py: patches for the debug and prototype trees.
- ~/g2r4/x/e/e3/tree: debug-instrumented tree. tree_u: U1 prototype. tree_u2: U2 prototype.
- ~/g2r4/x/e/e3/out_u, out_u2: corpus outputs. u_tuple.txt, u2_tuple.txt: their tuples.
- ~/g2r4/x/e/e3/err_dbg, err_g: the use-classification and global-kind logs.
- ~/g2r4/x/e/e3/only.txt: the 146 function names and their files.