---
status: done
---

# Obligation generator and `--prove` (stage 3b of `PROVER_DESIGN.md`)

Drafted 2026-11-15, revised after review round 1 (two reviewers; findings in section 11). Decided 2026-11-15: t1 (user-written invariants only, no inference), u1 (a new module `src/c/prove_vc.c` over `Cfg`), v1 (one array per pointer parameter), d1 (three dedicated spec ops), e3 (cut points from layout order), y1 (consumer table first). Decisions are in section 9. This document is how a function's `Cfg` plus its `#pragma cereal` specs (stage 3a, `SPEC_DIRECTIVES_DESIGN.md`) become solver goals and a per-obligation report. Syntax and the spec language are `SPECS.md` sections 3 and 6; the memory model is `PROVER_DESIGN.md` decision A (a1); the solver layer is `prove_smt.h`. None of that is restated.

## 1. What exists (read 2026-11-15)

- `tast_cfg` (`tcfg.c:869`) builds one `Cfg` per function (`tcfg_int.h`): blocks of statement nodes (`st`), a terminator (`jmp`, `br`, `swtch`, `ijmp`, `ret`) and a value node. Expressions that hide control flow (`&&`, `||`, `?:`, statement expressions) stay inside their block. After the build it calls the consumers: `mark`, `eval_keep` (`--eval`), `x86_func` (asm), the dump and `check` (`--verify-cfg`).
- Specs are `TO_SPEC` statements (aux: requires/ensures/invariant, one expression kid). `tcfg` pushes them as ordinary block statements (`tcfg.c:417-420`); `eval.c:1966` and `cgx86.c:1955` skip them by case, so those consumers do receive the spec's kid nodes. Contracts lead the entry block; an invariant leads its loop's head block (`do`, `for(;;)`) or body block (`while`, `for`), per `tests/cfg/spec.expected`. `==>` is already `!a || b`.
- `return`, `$len(p)` and slices parse and check (`N_SPEC_RESULT`, `N_SPEC_LEN`, `N_SLICE`; `cexpr.c:411-413`) but tast does not lower them: the function is "unsupported" (`PARKED.md`, "Spec directives"; golden `tests/cfg/spec`). The checker requires a slice's parent to be a bare `==` or `!=` (`cspecform.c`), and nothing about the other operand.
- `TO_INTRIN` is not free-form: `intrin()` (`tast.c:75-80`) finds a row of `cintrin.h` by name, and the verifier (`tast.c:2147-2175`) and the dump index that row; `$result` and friends have none.
- A comparison node's `ty` is its result type (`cmp >= #1 #2 int` in the dump); the operand types are the kids'.
- `prove_smt.[ch]` has Bool, 8- and 64-bit bit-vectors, Int, byte arrays (64-bit index, 8-bit element), `forall`, substitution, the BV-to-Int rewrite (64-bit only, `prove_smt.c:100-103`) and `ps_valid` over one z3 pipe. It has no signed compare, subtraction, resize, element-typed arrays or model extraction.
- The S6/S7 spikes (`docs/spikes/prover/s6.py`) are the working reference: text-level over the dump, 64-bit values, hand-written specs, Houdini. This stage replaces the text parsing with the node graph, the hand-written specs with the pragmas, and drops Houdini (t1).

## 2. Scope: what a function must be for `--prove` to say anything

A function is analysed only if every statement and expression in it is in the subset below; otherwise the report has one line `unsupported: <why>` for the function (the same discipline as `tcfg`'s `why`) and no goals. Never a partial analysis that skips a statement.

- Parameters: integers of 8 to 64 bits (signed or unsigned, `_Bool`), and pointers to such integers or to structs. Each pointer parameter is its own allocation (v1); a struct-pointer parameter points to at least one element, and each integer field is an array of its own (`docs/PROVE_CALLS_FIELDS_PLAN.md`, closed 2026-12-07). An integer parameter may be assigned (`docs/PROVE_PARAM_STORE_PLAN.md`, q1, 2026-12-01): `requires` and `ensures` read its **entry** value (as ACSL reads formals in an ensures), a loop invariant reads its **current** value at the loop head, a callee's contract at a call binds it to the argument, and a counterexample reports the input. A pointer parameter is never assigned (refused).
- Locals: integer scalars of those types, no address taken, assigned by `=`, `++`, `--`, compound assignment of `+ - *`. Pointer locals: only the P1 shapes (an offset-0 alias, including one initialised from a call, bound once; `docs/PROVE_POINTER_LOCALS_PLAN.md`); a direct call's pointer result, inline or in a local, is one allocation per call node (`docs/PROVE_CALLRES_PLAN.md`). Struct and constant-length array locals are allocations of known length, reached by field access, `a[i]`, `&s` and aliases (`docs/PROVE_LOCAL_OBJECTS_PLAN.md`); their initial contents are free.
- Expressions: `+ - * & | ^ ~ << >> / %` (bitwise, shifts and division: bit-vector tier only, no Int image; refused inside a spec; a shift count is owed `< W`, W the promoted left width, judged at the count's own width; a divisor is owed `!= 0`, truncating as C, remainder with the dividend's sign), comparisons, `! && ||`, casts between integer types, constants, `?:`, `&&`, `||` and comparisons in value position (a slot per lowered register; a comparison is `ite(c, 1, 0)`, exact tier only; refused in a spec), and `p[i]` / `*(p + i)` where the pointer is a parameter plus an integer, consumed directly by a load or store. A direct call to a function with a prototype is modelled by the callee's contract (`requires` owed at the call, `ensures` assumed after it; `docs/PROVE_CALLS_FIELDS_PLAN.md`). Anything else (floats, a call without a prototype or with a variable argument list, `&x` of an integer, `p - q`, a pointer that is stored or compared, function pointers, `switch`, `goto` outside a loop's own jumps) is unsupported with the node's op named. None of those is needed by the copy loop; each is a separate rule.
- Control: `if`, `while`, `do`, `for`, `break`, `continue`, `return`.
- Specs: C expressions over parameters and locals in the subset above and the integer fields of a struct-pointer parameter (`p->n`), `return` (an `ensures` only; a pointer result since 2026-12-11, `PROVE_STORED_LEN_PLAN.md`), `$len(p)` of a pointer parameter or of its pointer-field path (`$len(p->buf)`), and a slice equality `p[lo:hi] == q[lo2:hi2]` (or `!=`; the other operand must itself be a slice, else unsupported). No load `p[i]` in a spec (a spec's loads have no uniform meaning under `!`, `||` and `==>`; slices carry their own bounds, section 3). Spec `+` and `-` are allowed only on operands of at most 32 bits, at most three operators deep, and are computed exactly (each operand widened to a signed 64-bit value first, so an unsigned `a - b` may be negative; a spec operation is accepted when its value range (`ps_range`) fits signed 64 bits, so `r * c` over two `int`s is a signed 64-bit value, and a result that may pass it, a 64-bit operand included, is an exact Int the Int tier alone proves; docs/NARROW_INT_PLAN.md "As built"). A pointer-valued `return p` in the code is accepted and its value unconstrained: `return` in an `ensures` is integer-only. Slices over different element types are unsupported. Comparisons in a spec follow the C conversions, as in code.

## 3. Translation (`prove_vc.c`)

**Values.** Integers are bit-vectors of their own C width (8, 16, 32, 64; `_Bool` 8), arithmetic wraps. Signedness is read from the operand kids' types, not from the comparison's result type: `bvslt`/`bvsle` for signed, `bvult`/`bvule` for unsigned, after the checker's conversions (already explicit `TO_CAST` nodes, so a mixed `int < unsigned long` compares at 64 bits after a sign extension). A pointer is just its offset in elements (a bit-vector of 64 bits); the allocation is known at translation time (the parameter it walks from), so there is no tag. Booleans are Bool terms, converted at `br`, `!`, `&&`, `||`.

**State.** `env`: local symbol ref to value; `mem`: per allocation, an array term indexed by element holding element-width bit-vectors; `facts`: the path condition. A load is one select and a store one store. `$len(p)` is a fresh 64-bit variable `len_p` (elements of the allocation; a pointer of another pointee size scales it, `PROVE_STORED_LEN_PLAN.md` S2), a free input.

**Bounds goals.** A load or store at `(a, idx)` yields `idx <u len_a`, with `idx` extended to 64 bits from its own signedness first, so a negative index is out of bounds. Once checked, the access is assumed in bounds for the rest of its path (the report's line for a later goal is "given the earlier accesses"), which stops one missing fact from failing every later goal. The UB goals are `bounds read`, `bounds write`, `valid pointer for`, `divisor`, `shift count` and `unsequenced access`; no other UB class gets one (signed overflow wraps and the result holds provided none occurs, section 5). These and a call's `requires of f` and `ensures of f at its arguments` are assumed on their path once owed, so a goal after a failed one on that path reads vacuously proved; `ensures` and invariant goals are not assumed. An uninitialised local is a fresh variable.

**Sequencing** (x1, `docs/PROVE_UNSEQ_PLAN.md`; under the banner's assumptions; which objects may alias is section 14). The evaluator logs each access to a cell (a slot, or a field array at an address, section 14 A2) with its path condition, and an operation with unsequenced operands owes one `unsequenced access` goal: no two of its operands' accesses to one cell, one a write, meet on a path (C11 6.5p2; a store's own write is checked only against unsequenced writes in its operands, 6.5.16p3). Where C leaves the order only unspecified (a call's body against its sibling operands, 6.5.2.2p10; initializer elements, 6.7.9p23) nothing is owed; `seq_mark` (`prove_pois.c`) poisons instead: an operand's access to a cell a sibling call may write (every field array, as after a call) reads a fresh value (a store to it is havoced after its goals), a call's contract sees fresh field arrays for what its siblings may write and a stale cell for each pointer field one may re-point, so a contract that reads such a field is refused (`seq_hide`; 2026-12-11, `tests/prove/pp_store.c` `sib_*`: through v0.37.0 `add(need9(s), (s->p = a)[0])` proved `need9`'s `requires $len(s->p) >= 9` though the store may run first), a comma's operands are sequenced and are no siblings of each other, and an initializer element is poisoned by the other elements' writes, so what proves holds in every order. The parts of `?:`, `&&`, `||`, a valued split comma and a statement expression count, for both rules, as part of the operand that uses their value. In code (not in a spec), a noreturn call's kill applies to what is sequenced after it and not to its unsequenced siblings (r2, 2026-12-04): it is one more cell in the sibling sets (`seq_mark`), a goal or callee `ensures` is excused on the dying path only where the kill is outside its node's sibling set (`seq_dead`), and the full expression's end still ends the path (`seq_kill`); a sibling that may run first owes its goals (`tests/prove/kill_scope.c`). A write that never takes effect is no sibling write and leaves the walk's state alone (b5, 2026-12-11, `unseen` in `prove_pois.c`, `tests/prove/kill_hide.c`): what a noreturn call itself writes, and a store or a call's body with a noreturn call sequenced before it, in its own operands or in an earlier operand of a comma above it; so `add2(need9(s), (my_exit(1), (s->p = a)[0]))` proves `need9`'s `requires`. The store still owes its goals and its access is still logged; leaving the state alone is what keeps an initializer element walked later from reading the dead store's value (`init_*` there: the first build dropped the write from the sibling sets only, and proved `{ (my_exit(1), x = 1), 100 / x }`). A jump out of a statement expression whose value is used, or a label inside one, is refused (r2 stage 3, `tests/prove/jump_out.c`), since the path would end there. A value gcc folds stays an expression when the fold drops an operand that varies, or evaluates an undefined operation on constants alone (`1 << 40`, `10 / 0` under a comma, `__builtin_clz(0)`), so it owes its goals or is refused (TAST_DESIGN section 1; c1 and b1, 2026-12-05), and a comma owes its left operand's goals (`tests/prove/fold_ub.c`; at y1 the corpora kept 34 such values unfolded in 26 functions, none in cereal `src`, mostly `(void)p->m` in macro commas and `&p->m - p`, run `2026-12-04-z1-foldub`). Signed overflow on constants (`INT_MIN / -1`) is not owed, under the banner. Its gaps are the PARKED rows dated x1 T2/T3 (2026-12-03, false alarms), r1 (2026-12-04: a refusal that predates x1) and that refusal; the fold's is the row dated a1 (2026-12-05: `&p->m - p` refused). A floating or unbound pointer initializer (or element) owes its integer operands' goals and drops its value (`prove_run.c` `ev_drop`, `tests/prove/float_init.c`, 2026-12-05).

**Spec goals.** `requires`: assumed at entry. `ensures`: a goal at each `ret`, with `return` bound to the returned value. `invariant`: several of one kind are one conjunction; per loop head h, a goal on each edge into h from outside the loop (established) and on each back edge (preserved), and an assumption in the havoced head state. A loop with no invariant has the invariant `true`, so its bounds goals usually fail (t1: a missing invariant is a user error, not inferred). An invariant means "holds at the head", so it is evaluated in the head's state (a snapshot taken at the head block's first statement), not at its textual position, where the condition's side effects may already have run. At a head, hypotheses are `requires`, the invariants, and every path fact whose variables the loop does not assign.

**Slice equality** `a[lo:hi] == b[lo2:hi2]` is `B && E`, with `B = lo <=u hi && hi <=u len_a && lo2 <=u hi2 && hi2 <=u len_b && hi - lo == hi2 - lo2` and `E = forall k <u hi - lo: a[lo + k] == b[lo2 + k]`, every bound first extended to 64 bits from its own signedness (a negative `int` bound becomes huge and fails `B`: the checker inserts no cast, `e_slice` only requires an integer). `==` is `B && E`; `!=` is `B && !E` (not `!(B && E)`, which an out-of-range slice would satisfy). Out of range is therefore false for `==` and `!=` alike, with no polarity rule. This is the only quantifier the generator emits.

**Loops.** Decision e3: no loop construct is read. A cut point is the target of a retreating edge (an edge to a block whose `pos` is at most the source's), which every cycle contains; an edge into a cut point c from c's strongly connected component is a back edge, any other an entry edge; a spec belongs to the cut point with the smallest component containing the spec's block. At a cut point the region starts from the merge of the states that reach it by forward edges (each with a selector hypothesis when there are several), and only the cells the loop's own body stores are replaced: a fresh variable for a stored slot or field array (every field array when the body has a call), stale for a pointer cell stored by an ordinary store; a field array whose every store in the loop writes an address the same at every iteration keeps its arrival memory with only those addresses fresh (its frame). Regions run in the placed order of their heads, so every arrival is in before its region starts, and each forward arrival carries the invariants of the region it left; a back-edge check refuses a loop that changes a cell the scan left kept, or stores outside a frame (`docs/PROVE_LOOP_ENTRY_PLAN.md`, E1–E7, 2026-12-17). Acyclic regions between cut points (entry, heads, `ret`) are executed forward; a `br` forks the state with its condition on each side; blocks run in placed order, and the states that reach one block (no cut point between) are merged into one (decision v1, 2026-11-23): after the hypotheses they share, each path's own `R_i` become the disjunction `R_0 or ... or R_n`, and a slot or allocation that differs is `ite(R_0, v_0, ite(R_1, v_1, ... v_n))`. The goals of one source position are the conjunction over blocks of `hypotheses => goal`, reported once. A load or store in the right operand of `&&`, `||` or `?:` carries the left operand's value (or its negation) as a hypothesis. There is no path cap: a join costs one `ite` per differing slot, and a goal that contains an `ite` has no Int-tier image (it goes to the exact tier).

**Solver.** One `ps_prove` per goal (`ps_valid`, with the Int tier over a product or after `unknown`), hypotheses = `requires`, path, head invariants. Built 2026-11-15: the `int *` copy loop was the risk from S6 and it is real in cost, not in kind: z3 proved the "invariant preserved" goal over 4-byte elements only after 5.5 s and 50M resource units (0.1 s for bytes). Fixed 2026-11-18: `ps_valid` first skolemizes the goal's quantifiers and instantiates the assumed ones at those constants (`prove_smt.c`, the instantiation tier), and the query logic is `QF_ABV` when nothing needs more (z3's `ALL` took 16 s on the same quantifier-free query, `QF_ABV` 0.09 s); `copy_int` now takes 0.2 s. Each query starts from `(reset)` (incremental mode after a push answered `unknown`); `RLIMIT` (`src/c/prove_int.h`, 20 M since t3 2026-12-06, was 100 M) is the fallback's budget for the full quantified query. Built 2026-11-22 (`docs/NARROW_INT_PLAN.md`): the Int tier reads narrow values in a signed or unsigned view, owes a range obligation per add, subtract and multiply, and `ps_prove` tries it first over a non-constant multiply; `tests/prove/fill2.c` is the check.

## 4. Lowering of `return`, `$len` and slices (tast; first slice)

Decision d: three new tast operations, `TO_RESULT` (typed as `El.ret`), `TO_LEN` (one pointer kid, typed as the checker typed `$len`) and `TO_SLICEEQ` (six kids `p lo hi q lo2 hi2`, Bool-typed; `!=` becomes `!` of it), each with verifier and dump cases. They appear only under a `TO_SPEC`; `tcfg` carries them verbatim, `eval` and `cgx86` never read a spec's kid (they skip `TO_SPEC` by case), and the verifier checks they occur nowhere else. A slice whose other operand is not a slice is `tunsup` ("a slice is compared with a slice"). `PARKED.md`'s row is deleted when this lands.

## 5. Report

`cereal check --prove f.c` prints, per function, to stdout:

```
copy: assuming pointer parameters are distinct allocations; proved provided no signed arithmetic overflows
  f.c:5:5   proved        bounds read src[i]
  f.c:5:5   proved        bounds write dst[i]
  f.c:4:5   proved        invariant holds on entry
  f.c:4:5   proved        invariant preserved
  f.c:8:1   proved        ensures dst[0:n] == src[0:n]
copy: 5 proved, 0 not proved, 0 unsupported
```

Status: `proved`; `not proved (sat)` (a counterexample exists in the abstraction: a missing invariant or a real bug, not told apart until stage 5's replay); `not proved (unknown)` (z3 answered `unknown`: the rlimit ran out, or its tactic gave up); `not proved (timeout)` (no reply within the hang guard, `SX_WAIT_MS` in `symx.h`, 600 s since 2026-12-06: z3 is killed and restarted, and the function's later goals go on); `unsupported: why` (function level). Exit status 1 if any obligation is not proved or any function is unsupported, 0 otherwise, so the mutation tests can be goldens. A `not proved (sat)` goal is followed by a line `      with n = 0, $len(a) = 4` (g2, 2026-11-23): z3's values for the parameters (at their own width and sign) and the pointer parameters' allocation lengths, from the bit-vector query that answered `sat`; locals and registers are not shown, and the values are the abstraction's, not a replay.

**The memo** (s1, 2026-12-06; `src/c/prove_memo.h`). Its disk tier, the failure memo: a query z3 answered `unknown`, or `sat` (w1, 2026-12-06: with the model fetched after it; a `sat` whose model fetch failed is not kept), is kept on disk, keyed on the whole query text (it holds the rlimit) plus the solver command and its program's device, inode, size and modification time. An entry's file holds the key, a NUL byte, then `unknown` or `sat`, a newline and the model. The same query is then answered the same way without the solver. Only failures are kept on disk, so a stale or wrong entry can only turn a proof into `not proved` (or show a wrong counterexample): it can never claim a proof. A hit is checked byte for byte against the stored text. Why: a header function's goals are re-proved by every file that includes the header. m61_mul's failing `ensures` (`hash.h:122`) spent the whole 100 M rlimit in each of 17 corpus files, about 90 s each: 97% of all the rlimit the corpus spent (runs `2026-12-06-r2-rlimit2` and `2026-12-06-t2-unknown-det`). The memo is ruled safe because z3's rlimit `unknown` repeats exactly: 3 of 3 fresh runs gave identical answers and rlimit counts. Sat answers were added because repeats are mostly sat: of r2's 14318 queries, 5133 of 6499 sat answers were byte-equal repeats; a kept model is the one z3 gave for that exact text, and only feeds the counterexample line. The directory is `$CEREAL_PROVE_MEMO`, else `$XDG_CACHE_HOME/cereal/prove-memo`, else `~/.cache/cereal/prove-memo`; an empty `CEREAL_PROVE_MEMO` (or no directory at all) turns the memo off, both tiers. `tests/run.sh` turns it off (but for the run-tier test, which gives it a directory of its own), and so must every timing run of `--prove` that measures the solver rather than the memo. Entries are never evicted (PARKED.md). **The run tier** (a1, 2026-12-07). The memo also keeps every answer, `unsat` included, in memory for the life of one process, shared by the threads of a multi-file `check -jN`: a header's goals are then proved once per run, not once per file. Probe `2026-12-07-z4-query-repeats` (40 files, one process, memo off): 3146 queries, 910 distinct; 1046 of the 1643 `unsat` answers were repeats. A proof in memory is one this process's own solver gave for exactly that text (same solver, whole query compared byte for byte), so it claims nothing the solver did not; an `unsat` read from the directory is a miss whoever wrote it. Rejected: caching proofs on disk (a cached `unsat` claims a proof, so soundness would rest on the key catching every input and on nothing else writing the directory; the z4 design pass also ruled out sealed entries, an alpha-canonical key and a hypothesis-slice key); proving header functions only in a home file (headers have no home file, so their contracts would be trusted but never proved); caching function verdicts (stale labels, and the key misses inputs).

## 6. Checks

New tests in `tests/prove/` (need z3, like `selftest prove`: `tests/run.sh` finds it on `PATH` or in `~/tools/z3` and fails without it unless `CEREAL_NO_Z3=1`). Goldens:

(Built 2026-11-15 as slice 4a, see section 7; items 5 to 7 are built as `mixed_sign`, `loop_while`, `loop_do`, `loop_continue`, `loop_badentry`, `div_idx`, `div_zero`, `div_signed` (each with a `_bad`, replacing `unsup_div`, 2026-11-23), `unsup_call`, `unsup_addr` and `ternary_max` (`unsup_ternary` until v1, 2026-11-23); a `signed char` index and a negative slice bound are built as `schar_index`, `schar_index_ok`, `slice_negbound` and `slice_negbound_ok`.)

All of 1 to 4 use `size_t i, n` (unsigned: a signed `i` admits negatives under a bare `i <= n`; item 5 covers signed).
1. `copy_ok`: `char *copy(char *dst, const char *src, size_t n)` with `requires n <= $len(dst) && n <= $len(src)`, `invariant i <= n && dst[0:i] == src[0:i]`, `ensures dst[0:n] == src[0:n]`, `return dst`: all proved. Also a variant over `int *` (4-byte elements), where the risk in section 3 shows if it is real.
2. `copy_nodstlen`: `requires` without `n <= $len(dst)`: the write bound is `not proved (sat)`; because a checked access is assumed afterwards, "invariant preserved" and `ensures` stay `proved` only if they do not need the missing fact: the golden records what the engine says, and the expected set (write bound not proved; invariant-preserved and ensures not proved too, since `dst[0:i+1]` needs `i + 1 <= len_dst`) is checked by hand first.
3. `copy_noinv`: no invariant: the bounds goals and the `ensures` are not proved.
4. `copy_weak`: `invariant i <= n` only: the `ensures` is not proved, the bounds `proved`.
5. `mixed_sign`: an `int i` against `unsigned long n` loop with `invariant 0 <= i && i <= n` (a sign extension decides a bound), a `signed char` index (negative means out of bounds), and a slice with an `int` bound that can be negative.
6. `loops`: `while`, `do`, `for(;;)` and a `continue` (two back edges) each with an invariant: heads found, goals present.
7. `unsup_*`: one function per excluded construct (`/` in a spec, a call, `&x`, `p - q`, a pointer local, an assigned parameter, a load in a spec, 64-bit spec arithmetic) with its reason line, and exit status 1.
8. `tests/cfg/spec_result`: golden for section 4 (the old "unsupported" golden is regenerated), and a `--verify-cfg` plus x86 run on a function with all three new ops (no consumer walks a spec's kids).
9. `prove_selftest` cases for each new term op (section 7).

## 7. Slices (each ends in a check that can fail)

1. **Lowering** (section 4): `tast.c`, `tast_int.h` (three ops), verifier and dump cases, `tcfg.c` unchanged beyond carrying them. Check: item 8 above; `--verify-cfg` passes on all of `tests/cfg`.
2. **Consumer table** (decision y1, its own commit, before slice 4): `tast_cfg` builds the `Cfg`, then runs each enabled consumer from a static list. Check: the full suite and the gate, unchanged.
3. **Solver ops** (built 2026-11-15; `PS_SIGNED` flag in `k`, array element width in the sort's `w`) (`prove_smt`): `PS_BVSUB`, `PS_BVSLT`, `PS_BVSLE`, one `PS_RESIZE` (k: target width, a sign flag), widths 8, 16, 32 and 64, and arrays whose element width is a parameter of the sort. `ps_to_int` returns 0 for them. Check: `selftest prove` cases, including a sign-extension mutant and a 32-bit wrap.
4. **Generator and `--prove`** (`prove_vc.c`, `main.c`, `check.h`, the `tast_cfg` call per decision y): sections 3 and 5. Check: the `tests/prove` goldens.
   **4a built 2026-11-15** (`prove_vc.c`, `--prove`, `CHK_PROVE_ONLY` in `check.h` hides the lowering banner and unit headers for a prove-only run). Deviations from sections 3 and 5, decided while building: goals are reported per spec (one `invariant`/`ensures` pragma is one goal, not one conjunction); loops are natural loops of retreating edges (an irreducible graph is unsupported); `?:` and comparisons used as values are unsupported (a `?:` lowers to a store to a reg: parked); (two earlier deviations, a cut point havocking every local and stored array and path facts not reaching a loop's region, were removed 2026-12-17: section 3 "Loops"). Goldens: `tests/prove/*.expected` (stdout, stderr and `exit N`), run by `tests/run.sh` when z3 is on `PATH`.

## 8. End-state fit

| Change | Target | Replaces | Deletes |
|---|---|---|---|
| spec ops lowered | `tast.c`, `tast_int.h` | the "unsupported: expression SPEC_RESULT" path | the `PARKED.md` "Spec directives" row; the golden's unsupported text |
| cut points and loop bodies (e3) | `prove_vc.c`, from layout order and strongly connected components | the "loop heads and back edges" part of `PROVER_DESIGN.md`'s tcfg-gaps row (amended) | nothing |
| consumer table (y1) | `tcfg.c` (`tast_cfg`) | the four inline consumer branches (`mark` stays inline: it always runs) | those branches |
| obligation generator | new `src/c/prove_vc.c`, `Cfg` in, `Ps` goals and a report out | `docs/spikes/prover/s6.py`'s generator (kept as the spike record, with a pointer) | nothing |
| solver ops | `prove_smt.[ch]` | nothing | nothing |
| `--prove` flag | `main.c`, `check.h` (`opt.prove`), one consumer in `tast_cfg` | nothing | nothing |
| tests | `tests/prove/`, `tests/run.sh` | nothing | nothing |

Tripwire: `tast_cfg` already has four optional consumers hung off it as inline branches (`eval_keep`, `x86_func`, dump, `check`), plus `mark`; `--prove` would be a fifth (built as table `cons[]` in `tcfg.c`, 2026-11-15). Decision y.

## 9. Decisions

**Decide d (spec ops), decided 2026-11-15: d1 (three dedicated ops).** Searched: tried reading the three nodes as `TO_INTRIN` rows (no new ops) and as a prover-side side table keyed by the checker's nodes; the first fails the verifier, the second loses the tast/checker separation the prover already relies on.
- d1 **Three dedicated ops** (recommended): `TO_RESULT`, `TO_LEN`, `TO_SLICEEQ`, never past `tcfg`.
    - Pro: nothing for the back end to learn; the verifier can say they occur only under a spec; Con: three tags and verifier/dump cases.
- d2 **Rows in `cintrin.h`**: `$result`, `$len`, `$slice`.
    - Pro: no new tags; Con: back-end rows that no back end handles, and the verifier's "intrinsic row" logic must learn exceptions.

**Decide e (loop heads), decided 2026-11-15: e3.** Survey: What `tcfg.c:438-489` builds: `while`: head h (test), body x, back edges from the body end and every `continue` to h; spec leads x, not h. `do`: body x is the head (and holds the spec), test block h branches back to x, `continue` goes to h. `for`: h (test) or x (no test), a step block y that `continue` targets, one back edge y (or the body end) to h; `for(;;)` has h = x. So the head is not always the spec's block, and a loop has several back edges. Every placed block has a unique `pos` (layout order, `tcfg_int.h`), and a `goto` can add back edges the constructs do not know.
Searched: tried deleting the records (dominators, as S7), deleting the prover's body computation (tcfg records the body), and deleting the notion of "loop" down to the cycle structure of the graph (e3).
- e3 **Cut points from layout order, bodies from strongly connected components** (new, recommended): a retreating edge is an edge from a block to one with `pos` at most its own; every cycle contains one (positions are linear), so their targets are a sound cut set. Edges into a cut point c from inside c's strongly connected component (blocks reachable from c that reach c) are back edges (preserved), the others entry edges (established); c's component is exactly what its loop assigns, so it is also the havoc set, and a spec's owner is the cut point with the smallest component containing the spec's block. No change to `tcfg`, no dominators, no records; one SCC routine (about 40 lines, `src/mgraph.c` has a Tarjan but over a different graph, so not reused).
    - Pro: nothing added to `tcfg` or its dump; handles `goto`-made loops soundly (their cut points just have no spec, so the invariant is `true`); the nested-loop mis-cut S7 hit cannot arise (an edge into an inner head from the outer body is outside the inner component, so an entry edge); Con: the prover owns graph analysis beside `tcfg`'s structured knowledge, and a reader must see that "retreating in layout" is a proof device, not a source construct; an irreducible graph gets an over-large havoc set (sound, weak).
- e1 **`tcfg` records head and back-edge sources**: the constructs already know them.
    - Pro: the prover reads declared loops; `PROVER_DESIGN.md` section 4 lists it as a tcfg gap; Con: a record per construct (head, spec block, step, continue sources: four fields to keep in step with `lower`), a dump format and goldens, the body set still has to be computed by the prover, and `goto` loops are unsupported.
- e2 **The prover computes dominators** (as `s6.py`).
    - Pro: textbook natural loops; Con: a second notion of loop to keep consistent with the layout, and loops without a dominating head are not found.

Chosen e3: the loop-records slice and row are gone, and `PROVER_DESIGN.md`'s tcfg-gaps row says "loop heads: derived by the prover from layout order".

**Decide y (`tast_cfg` consumers), decided 2026-11-15: y1 (consumer table first, its own commit).** Searched: tried leaving the four inline `if`s and adding a fifth, and a consumer table.
- y1 **Consumer table first, as its own commit** (recommended): `tast_cfg` builds the `Cfg`, then calls each enabled consumer from a small static list; `--prove` is one entry.
    - Pro: the tripwire's rule (split before the third of a shape); Con: touches `eval_keep` and `x86_func`'s call sites, which are verified by the full suite and the gate.
- y2 **One more `if`.**
    - Pro: smallest diff; Con: a sixth special case in a dispatcher, against the tripwire.

My calls (change on a word): distinctness of pointer parameters is an assumption printed on the report's first line, not a goal and not new syntax (a `$disjoint` spec waits for stage 6's object table); signed overflow is assumed absent (printed likewise; a no-overflow goal class is parked with the integer rules); arrays are element-typed (no byte view, no `sizeof` factor); values keep their C width.

## 10. Parked by this design

(Added to `PARKED.md` in the commit that lands each slice.)

- Pointer parameters that alias: trigger stage 6 (the object table) or a function whose proof depends on distinctness.
- a conversion of a spec value beyond signed 64 bits (such arithmetic is exact Int, `PS_B2I`, proved by the Int tier alone; `PARKED.md`, `docs/NARROW_INT_PLAN.md` "As built").
- Signed-overflow and one-past-pointer goals: trigger the integer and pointer rules (`SPECS.md` UB list). A signed `<<` of a negative or unrepresentable value is in the same class: UB in C17, wrapped here, under the banner; so is `INT_MIN / -1` and `INT_MIN % -1` (the solver's signed division wraps them). A constant expression gcc folds with signed overflow (`-INT_MIN`, `INT_MIN / -1`, `__builtin_abs(INT_MIN)`) is in the class too: it folds with no `EF_KEEP` and owes nothing (f7, 2026-12-05; `tests/prove/fold_ub.c` `abs_min`), unlike a shift count or a zero divisor (c1/b1).
- Walks (`pcopy`; pointer locals are built for the P1 shapes only, `docs/PROVE_POINTER_LOCALS_PLAN.md`) and loads in specs: each waits for its own rule (`PARKED.md`). Calls are built as contracts at call sites (`docs/PROVE_CALLS_FIELDS_PLAN.md`); inlining a callee is decided against for now (`PARKED.md`).
- Counterexample replay (running the model): stage 5; printing the model is built (g2). Inference (Houdini T1-T5): stage 4.

## 11. Review log

- Round 1 (2026-11-15, two Sonnet reviewers: soundness against the code, and a shape search for fewer concepts). Caught and fixed: `TO_INTRIN` is not free-form (verifier and dump index `cintrin.h` rows); the claim that `TO_SPEC` is dropped before eval and cgx86 was stale (they skip it by case); a comparison's `ty` is its result type, so signedness comes from the kids; "exact 64-bit spec arithmetic" was false for unsigned narrow types; slice bounds had no polarity rule and spec loads no uniform meaning (bounds are now conjuncts, loads are out of scope); the scope rules contradicted each other (`p - q`, pointer locals, assigned parameters); report gaps (unsupported function exit status, per-position goal dedup, the path cap counted per `br`); `ps_to_int`'s 64-bit-only reading makes the Int tier unreachable for narrower types (stated as a limit, parked); the solver ladder risk (stated, with the check that decides it). Adopted from the shape search: element-typed arrays (deletes byte extract, multi-byte loads, `sizeof` factor and the `2^40` fact), static allocation on pointer values (no tag), native widths (no normalisation rule), one `TO_SLICEEQ` instead of a `$slice` type, loop records in `tcfg` (as decision e), one "not proved" status with a reason. Not adopted: backward weakest-precondition (needs a spike on `copy` and `fillnz` first; recorded here, not parked), folding the lowering slice into the generator slice (a different file and golden that `--verify-cfg` can fail alone).
- Round 2 (one Sonnet reviewer). Caught and fixed: a checked access is now assumed in bounds afterwards (without it `copy_nodstlen`'s expected set was wrong); spec arithmetic exactness (`*` and chains out; `+ -` on at most 32 bits, three deep); slice bound widths (extended from their own signedness) and a mutant test; slices over different element types unsupported; `!=` as `B && !E` (was vacuously true out of range); the tests now state their types (`size_t i, n` where bounds must prove); pointer-valued `return p` accepted; head hypotheses keep path facts the loop does not assign; uninitialised locals are fresh variables; the invariant is read from a head-start snapshot; the report wording for signed overflow. Nothing material found on `&&`/`||` guards, `ensures` at several `ret`s, or the eval/cgx86 skip of `TO_SPEC`.
- Round 3: not run. The round 2 fixes are local edits; a third review is the user's call, or happens after their answers to section 9 change the shape.

## 12. Windows: the address of an inline member (built 2026-12-12, `docs/PROVE_WINDOW_PLAN.md`)

- **W1 A window owns no integer array and no pointer cell.** A window is an `Alloc` with `win` set (member or array), `parent`
  (an allocation or another window), `poff` (bytes from the parent's element) and `mty` (the member's canonical type).
  `home(al, off)` walks to the allocation that holds the arrays, summing offsets. Every lookup keyed (allocation, offset) goes
  through it (`farr_of`, `fa_find`, `cell_find`, `path_key`, `ptr_elems`, and `path_at` = `home` then `path_find`, for
  `fresh_store` and `path_load`), and so do the two creators: `fa_ensure(al, off, w, sgn)`, the only place an array is made
  (`make_alloc` calls it too), and `scan_cells`. `path_find` itself ignores windows (a window and the path allocation of a
  pointer field at its first byte share a key) and does not home (W3, an array of
  pointers). `win_find` keys on the window's own parent. A missed `home` in a lookup finds nothing, which refuses, except in
  `cell_find`: there "no cell" reads a re-pointed field as unchanged (a false proof, T1 case c).
- **W2 One constructor.** `make_addr` (in the scan) makes the window for an address-of node whose operand is a field chain, once
  per (parent, offset, type, array or not), and runs again after `resolve_ptrs` until nothing new appears (an address through a
  pointer entry, `&n->m` with `n = &p[i].n`, names its base only then: `index_token`, `pop_context`).
- **W3 What a window allows follows from its type.**
    - *member*, of a record the model holds or an integer: read and written through.
    - *member*, of anything else (a union, a packed, volatile, atomic or incomplete record, a float, a flexible array member,
      an array whose chain is not `at_zero`): value-only. It is passed and compared (and bound, unless it is an array); any
      access refuses, at `farr_of`, because the home may hold a leaf at that offset (`*q = *s` on a packed member, probe
      `F_k01`, `planrev1/sound/q8.c`). Derived from `rec` and `mty` (`win_opq`), not stored.
    - *array* (an array the model holds, chain `at_zero`): N elements indexed by the array index; integer leaves are the home's
      arrays at its offset. An array of pointers keeps what it has at HEAD: its elements' path allocations, one per load site,
      have the array window as parent.
- **W4 The index is the parent's.** A member window pointer is (window, t), t the parent's element index; `bnd(al)` names the
  allocation whose length bounds t (an array window bounds its own index). The element is owed where the address is evaluated
  ("valid pointer for <parent>") and at each access, unless known: a constant index inside a local object, or element 0 of a
  struct-pointer parameter (`known_elem`).
- **W5 A member is one object.** `$len` of a member window pointer is 1; pointer arithmetic on it refuses unless the step is the
  constant 0; a slice of it refuses.
- **W6 `at_zero`**: a field chain rooted at element 0 by construction. A scan predicate: `fresh_store`'s rule (c), the choice
  of array window or value-only in `make_addr`, and one more condition for `bind_local` to bind a member address as an alias
  (else it is an entry).
- **W7 Calls.** A member address is an ordinary pointer argument. A member window and a record pointee owe the pointer's index
  against `bnd` (`g(p->recs + j)` with `struct S recs[4]` is not proved for an unbounded `j`, as at HEAD); an
  integer array window owes nothing. A value-only window matches a parameter of its member type (`ptr_compatible`).
- **W8 Overlap.** For a callee with a contract, two arguments refuse when they are the same allocation (as now) or when one
  lies under the other's bytes: `path_under` gains a window clause over the home's byte range, tested both ways as now, which
  covers a window beside its home, two windows that meet, and a window beside a pointer field under it.

## 13. A record stored by value, and nodes that never run (built 2026-12-14, `docs/PROVE_STRUCT_COPY_PLAN.md`)

The prover has no rule for a record store: the prove consumer first rewrites each record store statement into one store per
leaf (`src/c/prove_split.c`, called first in `run_prove`). Tests: `tests/prove/struct_copy.c`, `struct_call.c`,
`dead_window.c`, the flag-independence row of `tests/run.sh`, and the generator `tests/fuzz_alias.py` (run at close and on a
change to `prove_split.c`, about 3 minutes for seeds 1 to 32, not in the suite). Measured effect: `docs/PROVE_CORPUS.md`, "After a record stored by value is split".

- **N1 Unplaced nodes are no-ops.** At the end of lowering (`tast_cfg`, after the mark, before every consumer)
  each node no placed block reaches is overwritten: `TO_NOP`, no kids; ids stay. The split, which adds nodes
  after lowering, is followed by the same overwrite. Every scan and walk over `e->nodes` is then over nodes
  that run, and the prover keeps no live set. No placed node has a no-node (`TN`) kid either: an operator over a void `?:` (a cast to
  void) lowers to no node itself (`rebuild`), and `--verify-cfg` reports a node that still has one, so no consumer tests for it. (`run_check` runs before `run_dump`, and on this finding it flushes the line and skips `check_regs`: `put_tree` and `reg_walk` still dereference a TN kid, so the dump after it crashes. With `rebuild`'s rule removed, `call_void_cond.c` under `--verify-cfg` prints the finding and exits 139 (checked 2026-12-14); the `tests/run.sh` rows test for both.) Operands of an asm statement (`TO_ASM`, `TO_DATA`) are pushed verbatim and may still hold `?:`, `&&`, `||` (the existing `hid` finding; `--prove` refuses the statement).
- **N2 A refusal waits for the fixpoint.** "a pointer register with no single allocation" is decided once,
  after the `make_addr`/`resolve_ptrs` loop in `scan_nodes`, never inside `resolve_ptrs`.
- **N3 Mid-body entry is read from the graph.** `nobind` is "the function has a label" (`labs.len > 0`); the
  pre-pass over label, case and default nodes goes. Those nodes are never placed, so N1 blanks them, and with
  the pre-pass kept `nobind_skip` is proved falsely. A switch needs no clause: the prover refuses every one.
- **S1 What is split.** A block statement that is a store of record type whose right side is a load of an
  lvalue, or a record local whose one initialiser is such a load. A copy that is an operand (cast to void,
  `?:`, a chained assignment, an initialiser list element) is not a statement and is left alone, as is one
  with an lvalue rooted in a register. The record is complete, not a union, packed or variably modified, and
  every member at any depth is an integer, a pointer, or such a record; no bit-field, named or not (test
  `FF_BITFIELD`, not `width`: `int :0` has width 0); no member, and neither lvalue's type, is `volatile` or
  `_Atomic` (tested before recursing). Anything else is left as it is and refused as today.
- **S2 One store per leaf.** `dst.leaf = src.leaf` in member order, pointers included, no temporaries and no
  cap: each leaf is its own array, read once and written once, and C allows only exact overlap or none
  (6.5.16.1p3; a cast view that overlaps partly is refused as today), so `a[i] = a[j]` and `*p = *p` need no
  ordering rule. A pointer leaf is the pointer-field store: the cell goes stale and a later load through it
  is refused. An empty record is left alone and refused: zero stores would carry none of its addresses' goals (bounds, divisor,
  unsequenced access) or their reads (the review of 2026-12-14 found `d[0] = s[1 / z]` proved; test `empty_div_refused`).
- **S3 Addresses are evaluated once.** In either address, a subtree with a side effect (a `va_arg` is one),
  and an integer-typed read of memory (a load of anything but a register or a plain symbol), is hoisted to a
  fresh register before the first store: the destination's first, then the source's, each in operand order;
  only that subtree, since a register holding a whole address is a pointer register, which the prover refuses
  after a call. The rest is cloned per leaf (the prover refuses a node with two evaluated parents), with any
  number of operands (a vector, no `alloca`); a pointer-typed read stays in the clone, because only a
  pointer-leaf store changes a pointer cell and a read through that cell is then refused. The statement is
  left alone if either address holds a comma outside a subtree hoisted whole: a hoist would move an effect
  before the comma's left operand.
- **S4 Bookkeeping.** The pass appends nodes and replaces statements in the block vectors; it edits no
  existing node. Each statement it pushes takes the replaced statement's position, root register and sequence
  flag; a hoist is tagged with its own register, unsequenced. A local initialiser becomes the declaration
  without its initialiser, then the stores. `check` runs before the prove consumer, so nothing verifies the
  graph's statement count (`adj`) after the split, and the pass does not maintain it.
- **C1 A call result as the source.** `dst = f(args)` and `struct T t = f(args)`, the call being the
  whole source: the call stays as an expression statement, its result is a fresh record local the call leaves
  free, and S2 copies it into the destination; a declaration becomes the declaration without its initialiser,
  the call, the stores. An assignment is left alone when the destination holds a memory read other than a
  symbol load (a register load too: lowering makes `?:`, `&&`, `||` and a statement expression a register, whose filling
  statements are roots the call shares nothing with; the tests are for the register load alone, since no such operator is left in
  a placed tree, except in an asm statement's operands, which the split never walks; `check` flags one), an effect, a comma or `va_arg` (the callee may run before or after
  it), or an argument holds a store, an increment, an intrinsic, asm, a comma or `va_arg` (HEAD owes an
  unsequenced goal there); both forms for the records S1 leaves alone. A register load in an argument is not refused: when the
  arguments hold one, `rebuild` (tcfg.c) has spilled every read of the destination into a register too, which the destination test
  refuses, so the split meets it only with a destination that reads nothing (`t = mk(c ? 1 : 0)`, tests `reg_arg_local` to
  `reg_arg_store_false`; 49 shapes, 507 functions against gcc, no false proof, 2026-12-14). This leans on lowering's spill rule: a
  change there shows as a verdict in the `*_refused` cases. (Before 2026-12-14 a register load passed the destination test too:
  `d[c ? e->i : 1] = cH(e, d)` and `d[i] = mk(c ? i++ : 0)` were proved; tests `cond_dst_mem_refused` to `cond_dst_post_refused`.) A call that
  is indirect is refused by the call rule as today (an unprototyped or variadic call is an ordinary call since d1, 2026-12-18; `tests/prove/variadic.c`). A record call as a statement
  (`mk(x);`) is accepted as a discarded result; the same change (prove_call.c treats a record result as void) makes
  `return mk(0);` translate in a record-returning function (nothing unsound found; `return t;` stays refused), and a
  record call refused elsewhere reads "the value of a void or record-typed call" (one text for both: the value is the same `V_VOID`).

## 14. Objects that may alias share one memory (built 2026-12-15, `docs/PROVE_ALIAS_CLASSES_PLAN.md`)

Nothing is assumed about where a free object lies: an object a call returns, or one a pointer field or element holds, may
be any other object or a part of one. Parameters, local objects and string literals are fixed roots, distinct from each
other (banner entry [0]). Tests: `tests/prove/slot_*.c`, `call_held_args.c`, the `paddr_*` functions of `struct_copy.c`;
the generator `tests/fuzz_alias.py`. What the model still assumes is banner entry [6]; what it leaves is in `PARKED.md`.

- **A1 A class is an integer width.** Once a free allocation has an integer of a width (8, 16, 32 or 64 bits), every integer
  leaf array of that width, whatever its record, field, sign or window, is one SMT array (`Ctx.cmask`, `class_build`,
  `farr_rep`). A function with no free allocation has no class and translates as before.
- **A2 An address is a slot and a unit offset.** A class array has sort `(Array slot32 (Array idx64 bv_w))` (`PS_ARR2`).
  `aaddr` gives an access its `Addr {slot, idx}`: `idx = base + leaf_offset/w + element * (stride/w)` mod 2^64. `mem_sel` and
  `mem_put` are the only readers and writers of a field array (lint `j_arrayterms` in `tests/run.sh`). A window is its
  home's address plus an offset, so the two agree by construction. The slot and base of an object a fresh store re-makes
  are state, beside its length (`obj_slot`, `obj_remake`): the new object lies anywhere, whatever the path learned of the
  old one (`tests/prove/slot_fresh.c`).
- **A3 Fixed roots have constant slots; free roots choose.** A fixed root's slot is its allocation number and it has no
  base. A free root gets, on first use, a free slot `as<alloc>_<w>` and a free base `ab<alloc>_<w>`: which object it is, or
  overlaps, is the solver's choice, and no disjointness is stated. Argued, not mechanised: given entry [0] and aligned
  accesses, every real execution in which no free object spans two fixed ones is a model, whatever the lengths.
- **A4 One fact, `class_fit`:** `len0 <= (2^64 - 1) / K` for a variable-length allocation whose element holds `K > 1`
  units, so two elements of one object cannot share an index by wrap (`slot_stride_wrap.c`). C bounds an object by
  `SIZE_MAX`, so the banner gains no sentence.
- **A5 One alignment check.** `aaddr` refuses "an integer not aligned to its width" when the leaf offset, the stride or the
  pointee type's alignment (`Alloc.align`) is not a multiple of the width (`slot_align.c`).
- **A6 Pointer cells are keyed by record and offset** (`cell_key`, 2026-12-15). A cell is a flag, so it cannot take a
  symbolic base: objects that may be one share it. Typed objects overlap only when one is the other or its inline member, so
  the key is the innermost record on the access's way down to the member that is some object's own record, and the offset
  there, whenever a free object holds that record (a free `struct R` may be the member `r` of a parameter's `struct Q`, and
  the reverse); otherwise the home allocation and its offset. A read of a cell a store may have re-pointed gives each of
  its path objects a new object, or refuses the function when something else names one (`cell_read`, `path_named`, 2026-12-17;
  `tests/prove/cell_member.c`, `pp_store.c`). The last level is the pointer itself: an object of pointer elements (a `T **`'s
  pointee, an array of pointers) is an object of type `T *`, so when one exists a `T *` member's cell is keyed by that
  pointer type (qualifiers aside at every depth) at offset 0, and shared when a free object holds a `T *` (the functions
  `pp*` of the test). `void *` is a type like any other here (`PARKED.md`). Cost on the corpus: 4 functions that store
  through a call's result array of `T *` (`body_array`, `index_visible`) or a `T **` out-parameter (`include_name`,
  `plan_workers`) and read a `T *` member or element of a free object after (run `2026-12-15-leafcell-spike2`).
- **A7 A call discharges the callee's entry [0].** A call is refused ("aliased pointer arguments") when two of its pointer
  arguments include a free root, whatever their widths (`prove_call.c`). Two fixed roots pass under the caller's own
  entry [0].
- **A8 Sequencing compares addresses.** An access is logged with its `Addr`; two accesses meet when slot and index are
  equal (`prove_seq.c`).

Cost: the two-level array keeps every quantified-loop proof the per-allocation arrays had (a flat 128-bit or 64-bit index
loses two); a counterexample search through many free-root stores is slower (16 fixed and 16 free roots: 31 to 43 s ending
"unknown", against 1.1 s flat). No corpus verdict differs between the encodings. Measured effect: the plan's Evidence.
