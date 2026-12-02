---
status: draft
---

# `--prove`: assigned integer parameters (k3) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** stop refusing an integer parameter that the body assigns (`n--`, `n = n / 2`, `n += k`, `while (n--)`), with every reader of the parameter reading the value the Spec gives it.

**Architecture:** a parameter's entry value is already a region-independent solver variable (`p<slot>_<name>`, made by `st_init`); a stored parameter's cell becomes an ordinary havoced cell at each loop head. Every contract reader already sees the entry variable except the ensures at an own return, which reads it through a copy of the state.

**Tech Stack:** C99 (`src/c/prove_*.c`), z3 through `prove_smt.c`, goldens in `tests/prove/*.c` + `.expected` run by `tests/run.sh`.

**Spec:** the q1 decision (user, 2026-12-01): requires and ensures read a parameter's **entry** value (as ACSL reads formals in an ensures); a loop invariant (`#pragma cereal invariant`) reads its **current** value at the loop head; a callee's contract at a call site binds its parameters to the argument values (`x->args`), entry values by construction; a counterexample witness (`p<slot>_<name>`) reports the parameter's input. Plus `docs/PROVE_CALLS_FIELDS_PLAN.md` T8 item 8b, which this plan supersedes (T2 Files). T2 moves this text to its home, `PROVE_OBLIGATIONS_DESIGN.md:23`. Pointer parameters that are reassigned (`fnv1a64`, `hash_bytes`) stay refused with the existing text (`ev_store`'s `slot_of < 0` branch, also reached by a store to a struct object: `PROVE_LOCAL_OBJECTS_PLAN.md:16`).

## Global Constraints

- `&n` of a parameter stays refused ("the addr operation", golden `addr_refuse` and others pin it); 8d (address-taken scalar as a one-element allocation) is out of scope.
- Goldens are regenerated only by running the binary and reading the diff; every changed golden is named in its task. A pin's outcome that the run does not give is a stop-and-report, never a guess at a different contract.

---

## Design (derived from the code)

What exists (verified 2026-12-01 against commit 7368029):

- `prove_state.c:st_init` names a parameter slot's cell `p<i>_<name>` in **every** region; `ps_var` interns by name, so the same name is the same variable. That is why every region sees the entry value today: a parameter is never stored (`prove_vc.c:ev_store`, TO_SYM branch, refuses `x->sl.data[i].param`).
- Spec readers (`ev_load` TO_SYM reads `s->loc[i]`, except under `x->args`, a callee's contract at a call: the argument values). `analyse` evaluates every requires (own and `x->inh`) once, in region 0, on `st_init(x, 0)`, where each parameter cell **is** the entry variable, into `x->reqt`, reused as a hypothesis in every region. Invariants (`arrive`, `analyse`) read the cell. Only the ensures at an own return (`do_term` TK_RET, `prove_run.c:256`) can meet a cell that differs from the entry value.
- A field array already has the rule this plan gives a parameter: `FArr.mem0` is its entry value, and `st_init` uses it in region 0 and in a loop region while `!stored`, else a fresh `M<i>_r<rg>` (`prove_scan.c:scan_syms` sets `stored`).
- `prove_run.c:put_model` prints only model variables named `p<digit>..._` whose slot has `param`, so the witness already reports entry values as long as a havoced cell does not take that name.

The mechanism, in four parts:

1. **`Slot.stored`** (`prove_int.h`): set by `scan_syms` for an integer parameter slot that a `TO_STORE` targets (`n = e`, `n op= e`, `++n`, `n++` all lower to `TO_STORE`, `tast.c:incdec`). Same meaning as `FArr.stored`.
2. **`param_entry(x, i)`** (`prove_state.c`): the variable `p<i>_<name>`; the one home of that name format besides its parser `put_model`. `st_init` gives a parameter cell `param_entry` when `rg == 0 || !stored`, else the local naming `v<i>_<name>_r<rg>`. A region start therefore over-approximates: the fresh cell is constrained only by the head's invariants, the entry variable only by `x->reqt` (a hypothesis in every region, speaking only of entry variables), and every execution at the head satisfies both. A stored parameter is havoced at every loop head, even one whose loop does not store it: storing before the loop makes the cell differ from the entry value (pin `param_region`), and "stored anywhere" is the rule `FArr.stored` uses.
3. **Ensures at an own return** (`do_term` TK_RET): evaluate on `St *e = st_copy(x, s)` with `e->loc[i] = param_entry(x, i)` for every slot with `param` (an unstored cell already is its entry variable, so no `stored` test; pointer parameters are never stored, they stay refused); the goal is added from `s` as today. Memory, hypotheses and `x->ret` stay post-state. No `Ctx` field, no change to `ev_load` or `spec_term`. (`n--` in a condition, `while (n--)`: TK_BR evaluates the condition on the state, then copies it for both arms, so the store is on both paths; pin `param_ops`.)
4. **`ev_store`** drops the `|| x->sl.data[i].param` test; the `i < 0` refusal and its text stay.

### Decide (A: how an own ensures reads a parameter's entry value)

Searched: removed a `Slot.v0` entry-term field mirroring `FArr.mem0` (the name is region-independent, so `param_entry` rebuilds the term); removed the `inspec` mode (`IN_ENTRY`/`IN_NOW`, a mode argument on `spec_expr_term`, node-kind derivation, an `ens_goals` change, an `ev_load` branch): requires are evaluated once on the entry state, invariants want the cell, a callee's contract goes through `x->args` before any mode test, so one reader is left; tried removing `Slot.stored` by havocing every parameter at each loop head: fails, an unstored parameter loses cell == entry and loop functions that read it under a `requires` regress.

- a1 **Entry view at the return** (recommended; Frama-C's `Pre` label narrowed to integer cells; not taken from a surveyed project in this form): parts 1-4. About 4 lines in one place.
    - Pro: `ev_load`, `spec_term` and `Ctx` are untouched; `x->reqt`, `x->args` and the witness need no change. Con: the parameter cells of the copy differ from the live state for one evaluation (no other cell does).
- a2 **Mode on `inspec`**: `bool inspec` becomes a three-valued enum, `spec_term` derives it from the node kind, `ev_load` reads `param_entry` under it.
    - Con: 15+ truth tests of `x->inspec` retyped, a mode plumbed to four sites, for the one reader a1 reaches directly.
- a3 **Copy-in local** (the compiler's lowering): the stored parameter is never stored; reads and writes of `n` go to a second, local slot initialised at entry.
    - Con: two slots per stored parameter and a redirect at every code read and write.
- a4 **Ghost `old` copy in the spec tree** (Why3/VCC). Rejected: a retained prototype spec is another function's tree (`x->pool`), shared and not rewritable.

### Scope note (unsequenced access)

Lifting the refusal exposes every newly translated function to the false proofs of unsequenced slot access (`a[n-- + n]`); T1's closing report says so in its Result. The fix is parked (T2 Step 1 row, the one home of the fix shape); pin `param_unseq` records the wrong answer so it flips when that lands.

---

## End-state fit

| Change | Target | Replaces | Deletes |
|---|---|---|---|
| `Slot.stored` | `prove_int.h` `Slot` | the refusal of a stored parameter | the `|| param` test in `ev_store` |
| `param_entry` | `prove_state.c`, beside `st_init` | the inline `p%zu_%.14s` format in `st_init` | nothing |
| entry view at return | `prove_run.c` TK_RET | nothing | nothing |
| docs and open items | T2 Files (spec meaning at its existing home, 8b becomes a link, new `PARKED.md` rows) | "A parameter is never assigned", 8b's text | those sentences |

Guard: no class of drift is removed, so no new check; existing guards (`tests/run.sh` size and self-proof) cover the touched files.

## Pins

Golden files (`tests/prove/<name>.c` + `.expected`); each names the false proof it guards against. T1 Step 1 writes the sources from this list; Step 4 compares the output line by line with the outcome here. Reviewers: attack this list; the pins carry the semantics (entry value in an ensures, current value in an invariant, a region's havoc, witnesses). Unless stated, a function returns `int` and takes `int *a` plus the named integers, and `requires` lists what is quoted; every `#pragma cereal` line is the first line of the function body (above the definition it is a hard error).

- `param_ens_entry` (T1), `requires n < 100`: `ens_entry` (`n = n + 1; return n - 1;`, `ensures return == n`) proved; `ens_final_bad` (`n++; return n;`, same ensures) **not proved** (an ensures reading the final value would prove it).
- `param_inv_current` (T1), `requires n >= 0 && n <= $len(a)`, `invariant n >= 0 && n <= $len(a)`: `inv_current` (`while (n > 0) { a[n - 1] = 0; n--; }`) three goals proved (holds on entry, bounds write, preserved); `inv_current_bad` (`int k` added, `requires` adds `n < $len(a)`, `invariant n >= 0 && n < $len(a)`, `while (k-- > 0) { a[n] = 0; n++; }`) "invariant preserved" **not proved**: an invariant reading the entry value would prove it.
- `param_region` (T1), `requires n <= $len(a)`, `invariant i >= 0 && i <= n`: `before_loop_bad` (`n = n * 2;` then `for (i = 0; i < n; i++) a[i] = 0;`) "bounds write" **not proved** ("invariant holds on entry" is also not proved: n may be negative); reusing the entry variable as the cell would prove the bounds write. The witness line for that goal shows `n` as the entry value (a havoced loop cell must not take the `p<i>_` name, `put_model` would print it).
- `param_call` (T1): `callee` (`int callee(int n) { n++; return n; }`, contract `requires n > 0 && n < 100`, `ensures return == n + 1`) proved; `caller` (`return a[callee(4)];`, `requires $len(a) == 6`) 2 proved (requires of callee, bounds read); `caller_bad` (`$len(a) == 5`) requires of callee proved, bounds read `a` **not proved** (`$len(a) = 5`): a callee ensures read at the final value would mis-bind.
- `param_proto` (T1): prototype `int dec(int m)` with `requires m > -2147483647` and `ensures return == m - 1`; definition `int dec(int n) { n--; return n; }` proved (the requires keeps the INT_MIN wrap out); `dec_bad` (`ensures return == n`, `return --n;`) not proved.
- `param_ops` (T1): `cond_dec` (`requires n >= 0 && n <= $len(a)`, `invariant n >= 0 && n <= $len(a)`, `int s = 0; while (n--) s += a[n]; return s;`) three proved; `compound` (`requires k > 0 && n >= 0 && n <= $len(a)`; `n /= k; ++n; n += -1; n -= 1; return n >= 0 ? a[n] : 0;`) divisor and bounds proved; `narrow` (`int narrow(int *a, char c)`, `c += 100; return c - 100;`, `ensures return == c`) not proved, with `c = 28` (the return type must be `int`: with `char` the return conversion wraps back and it proves).
- `param_unseq` (T1), `requires n == 1 && $len(a) == 2`: `unseq_bad` (`return a[n-- + n];`) prints **proved** (bounds read), though the other operand order indexes 2: a KNOWN false proof (comment in the `.c`; Scope note).
- `call_arg_order` (T1, existing): `arg_order` (`h(i++, i)`) is removed, `ok_args` stays (its refusal was the parameter store).
- `unsup_multi_eval` (T1, existing): `int x = 3;`-style store becomes `p = 0;` on a new pointer parameter (`int h(int x, int *p)`), keeping the golden's point (a later refusal is reported on its own); `.expected` keeps the same refusal text (prototype-checked: `p = 0;` prints "an assignment to a parameter or a pointer"; the old `x = 3;` source translates after the change, so the rewrite is needed).
- `src/hash.h` (T1, not a golden): `m61_pow` gains the loop invariant `b < 0x1FFFFFFFFFFFFFFF && r < 0x1FFFFFFFFFFFFFFF` (it assigns `b` and `e`, so it is translated for the first time); all its goals must prove.

---

## Task 1: assigned integer parameters

**Files:**
- Modify: `src/c/prove_int.h` (`Slot.stored`; prototype of `param_entry`)
- Modify: `src/c/prove_state.c` (`param_entry`; `st_init`)
- Modify: `src/c/prove_scan.c` (the three `Slot` initialisers zero `stored`; `scan_syms` marks stored parameter slots)
- Modify: `src/c/prove_vc.c` (`ev_store` TO_SYM: drop `|| param`)
- Modify: `src/c/prove_run.c` (TK_RET: ensures on the entry view)
- Modify: `src/hash.h` (`m61_pow` invariant)
- Test: `tests/prove/param_ens_entry.c`, `param_inv_current.c`, `param_region.c`, `param_call.c`, `param_proto.c`, `param_ops.c`, `param_unseq.c`, each + `.expected`; `tests/prove/call_arg_order.c` + `.expected`; `tests/prove/unsup_multi_eval.c` (+ `.expected` if its output changes)

**Interfaces:**
- Produces: `PsT param_entry(Ctx *x, int i)`; `Slot.stored`.

- [ ] **Step 1: Write the seven new goldens' `.c` files** from Pins, remove `arg_order` from `call_arg_order.c` and change `unsup_multi_eval.c`.
- [ ] **Step 1a: Build.** `bash .sync.sh` (rsyncs the Windows tree to `~/cereal-s1` in WSL and runs `make`; `docs/S1_PLAN.md` "Closing a slice"); z3 on PATH: `export PATH=$PATH:/home/winstonyli/tools/z3/usr/bin`. Rerun `.sync.sh` after each source edit; run every command below in `~/cereal-s1`.
- [ ] **Step 2: Run** each with `../../cereal check --target=x86_64-linux-gnu --prove <f>.c; echo "exit $?"` from `tests/prove` (before Step 3's edits: the base binary). Expected: every function that stores an integer parameter is "unsupported: an assignment to a parameter or a pointer".
- [ ] **Step 3: Implement Design parts 1-4.** `scan_syms`: in its `TO_STORE` loop, a `TO_SYM` target whose `slot_of(x, sym, false)` is a `param` slot sets `stored`. `st_init`: `sl->param && (rg == 0 || !sl->stored)` takes `param_entry(x, i)`, else the local naming. TK_RET: the entry view of Design part 3.
- [ ] **Step 4: Run** the seven files. Expected: exactly the Pins outcomes. Write `.expected` from the output and check each line against its pin.
- [ ] **Step 5: Give `m61_pow` its invariant** (Pins), run `cereal check --target=x86_64-linux-gnu --prove -Isrc src/hash.h` and expect `m61_pow` all proved, then launch the gate alone through the wrapper (its `run` stage is `tests/run.sh`, its `san` stage reruns the goldens under sanitizers): `powershell -NoProfile -File "$env:USERPROFILE\.claude\runs\run.ps1" -Kind gate -Name k3-t1 -Command "wsl -e bash -c 'cd ~/cereal-s1 && export PATH=\$PATH:/home/winstonyli/tools/z3/usr/bin && taskset -c 0-11 sh bench/tools/gate.sh'"`. Expected: the gate's `1run` section `N passed, 0 failed`, the rest as `docs/S1_PLAN.md` "Closing a slice" lists it. Expected suite change: only `call_arg_order` and possibly `unsup_multi_eval` changed, plus the new goldens; update both; any other golden that moves: stop and report. `prove/self src/hash.h` and `src/c/prove_fuzz.c` pass with the allowlist unchanged (without the invariant, `prove/self src/hash.h` failed: 3 `m61_pow` goals not proved).
- [ ] **Step 6: Commit** `prove: assigned integer parameters (k3 T1)` (`git diff --stat` first).

## Task 2: docs and parked rows

**Files:**
- Modify: `docs/PROVE_OBLIGATIONS_DESIGN.md:23` (in place: "A parameter is never assigned" becomes the Spec meaning; link this plan), `docs/PROVE_CALLS_FIELDS_PLAN.md:72` (8b: "superseded by docs/PROVE_PARAM_STORE_PLAN.md"), `docs/PROVE_POINTEE_PLAN.md:53` ("the old-value meaning is undecided" becomes "integer parameters: decided by q1 (this plan); pointer parameters stay refused"), `PARKED.md`, this plan's front matter (`done`).

- [ ] **Step 1: PARKED rows** (what, why parked, trigger, evidence, status): "an invariant that names a parameter's entry value, or an ensures that names its final value" (no `$old`/`\at` form; trigger: a function whose ensures needs it); "havoc only the cells a loop stores" (a stored parameter, every local and every stored field array is havoced at every loop head; trigger: a not-proved goal a per-loop set would prove); "unsequenced slot access, all slots (parameters now included)" (the evaluator reads left to right, so a proof holds for one order of two C allows; evidence at T1: `a[n-- + n]` with `requires n == 1 && $len(a) == 2`, `h(i++, i)`, and at 7368029 `int i = m; return a[i-- + i];` for a local; fix shape: one check over every slot, whose collector must follow a `?:`/`&&`/`||` value through its `store(TO_REG r, e)` definitions and the `TK_BR` conditions with visited sets, not a depth cap (an 8-deep nest slipped past a cap of 6), and must also cover `init_kids` and statement expressions; `a[n++ + (c ? n : 0) - 1]` proves without it; it over-refuses call-free code that translates today (`unbind_to`), so count first; oracle for the pins: `~/k3plan/fix/cereal`; trigger: a corpus or user report; `parked`).
- [ ] **Step 2: Docs check**: the three lines in Files are the only hits for "never assigned" / "assignment to a parameter" (checked 2026-12-01); `PROVE_CORPUS.md` survey counts are dated history and stay.
- [ ] **Step 3: Commit** `docs: k3 assigned parameters (spec meaning, parked rows)`.

---

## Review log

- Rounds 1-5: history is in the Decide A Searched line and Design.
- Round 6 (6 findings): applied in full after re-checking each against the code (guards at `tests/run.sh:1075,1099`, `prove_run.c:424` filter, doc hits); nothing rejected.
- Round 7 (4 findings): applied all. Pin return type (`char` return proves, `int` gives `c = 28`) and pragma placement (above the definition is a hard error; `caller_bad` goal lines) re-run on `~/k3plan/fix/cereal`; `k3suite.sh` cut (`bench/tools/gate.sh:16` runs `tests/run.sh` as its `run` stage); the memory-unsequenced PARKED row dropped (no pin or task depends on it; belongs in `PARKED.md` on its own if wanted). Rejected: none.
