<!-- agent report, d1 review, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/d1 at the time -->

REVIEW of d1 (variadic and unprototyped calls under --prove). No soundness bug found. One important finding: a factual claim that the new comments, PARKED row and tests rest on is false. Two minor findings follow. I changed nothing in the checkout and ran no git. My probes are in ~/g2r4/x/d1/rev (e1.c to e4.c, plus four .out files). No processes of mine are left.

IMPORTANT

1. "No unprototyped callee has a usable contract" is false, and it appears in four places.
   - Where it appears:
     - src/c/prove_call.c:127, the new comment on `if (usable)`.
     - PARKED.md:317, in "No unprototyped callee has a usable contract (a contract sits on a prototype...), so no default-promotion check exists".
     - tests/prove/variadic.c, the comment before h3 ("no unprototyped callee has a contract") and the header line about "an unprototyped callee's contract with an argument the default promotions can change".
     - the implementer's report, step 3, which says "a K&R definition cannot carry specs".
   - Counterexample (measured, cereal_b, e1.c and e3.c): `int f() { #pragma cereal ensures return == 3  return 3; }` is a definition with empty parentheses. It is unprototyped but not a K&R list, so it accepts a contract (K&R lists such as `int k(a) int a;` are refused with "K&R definition").
     - A later call `f()` has t->width set. Before d1 it was refused. Now it uses the contract: g1 `10 / (f() - 3 + 1)` is proved, and g2 `10 / (f() - 3)` is "not proved (sat)", both correct.
     - The call `f(5)` is refused with "a call whose arguments do not match the contract's parameters" (the `k->psym.len != na` check).
   - So the code is sound. An unprototyped callee with a contract has zero declared parameters, and the count check admits only the zero-argument call. That means step 3's default-promotion issue is truly moot, and the implementer's decision to add no promotion check is right. Only the stated reason is wrong.
   - Why it matters: the comment tells a future reader that the `na` check is irrelevant to unprototyped callees. It is in fact the only thing keeping `f(5)` and `f(1.5)` from being checked against a contract that has no parameters. Removing or relaxing that check later would be unsound, because no promotion handling exists. No golden covers this path.
   - Fix:
     - Reword the comment in prove_call.c:127 and the PARKED row. For example: "an unprototyped callee with a contract is an `int f()` definition with no parameters, and the count check below leaves only the call with no arguments".
     - Add two goldens to variadic.c: an `int f()` definition with an ensures, one `_ok` caller `f()` and one `_refused` caller `f(1)`.
     - Fix the two variadic.c comments.

MINOR

2. The variadic.c header says `_ok: every goal is proved`. `ptr_result_ok` has 0 goals ("0 proved, 0 not proved"). It only checks that the call and its pointer result are not refused, and its own comment says so. `int_arg_ok` has a goal that does not depend on the call (`d` is a register local). The golden is sound. These two just prove less than the header suggests. `unseq_bad` is genuinely undefined behaviour (an unsequenced-access goal), so "violable" holds only in that sense. The implementer's report already notes it was not run in the oracle.

3. The fuzzers do not generate variadic calls (implementer's own note, which I accepted without re-checking). Soundness evidence therefore rests on the gcc oracle (19 `_bad` functions) plus my probes. Extending the fuzz_alias or fuzz_loop generators with a `...` extern would cover steps 1 and 2 in later releases. This is not a blocker.

CHECKED, NO ISSUE

- (1) What the deletion lets through.
  - I grepped every `width` and variadic use in src/c/prove_*.c. The only readers are TO_FIELD and bit-field code (prove_scan.c:65, prove_state.c:479) and a clear in prove_split.c:177. No other prover code reads a TO_CALL node's width.
  - tast.c:918 is the only place that sets it, to 1 for TF_NOPROTO or TF_VARIADIC.
  - Extra arguments get default promotions in call_args (tast.c:740), so the prover sees promoted ints and doubles. Floating and record arguments still refuse through other rules (golden-confirmed).
  - The "may return twice" check, noreturn, sequencing, and field-array forgetting all run the same for a variadic call as for a prototyped one.
- (2) Contract path for variadic callees.
  - `k->psym.len != na` refuses extra arguments (cv_extra_refused). Fixed parameters are converted to their declared types, and the `x->args` binding matches the prototyped case.
  - Redeclaring after a prototype (`int h3(int); int h3();`) keeps the call prototyped. An `int h2();` call before the prototype does not see the contract (h2_unseen_bad).
- (3) Pointer-result allocation (step 2).
  - Measured in e4.c: a variadic `fmt` and a non-variadic `nv` give identical verdicts.
    - v1 and v2 are the same, including the counterexample shape: the result can alias a parameter, so nothing is wrongly proved.
    - v3 has two calls that get distinct allocations of unknown length (the existing "callee says new object" design).
  - Taking the address of a scalar local (`&n` into sscanf or printf) is refused as "the addr operation" (e2.c a1). A global is refused as "the global" (a3, a4). So no escape path opened for variadic calls.
- (4) Goldens.
  - I ran variadic, call_refuse, lit_refuse and struct_call on the ~/cereal-s1 binary. Output matches the .expected files exactly (lit_refuse) or after path and line:col normalization (the other three).
  - Reading variadic.expected: the 14 `_ok` functions have 0 not proved. Every `_bad` has at least 1 not proved. Names match the verdicts. The renamed tests (`no_proto_call`, `variadic_call`, `variadic_record_result`, `unprototyped_record_result`) match their bodies: a call to an extern with no contract and no access gives no goal, and the stored-record tautology gives 1 proved.
- (5) Repo rules.
  - File size guard: the largest prove_*.c is prove_state.c at 894 lines, and prove_call.c is 212. All are under 1000.
  - The full suite passed per the implementer; I did not rerun it.
  - Stale text: the only code comment that mentioned the old refusal was the deleted check. PROVE_OBLIGATIONS_DESIGN.md:248 is fixed. The dated plan and corpus docs (PROVE_CALLRES_PLAN.md:21, PROVE_CALLS_FIELDS_PLAN.md:55, PROVE_CORPUS.md, PROVE_LITERAL_PLAN.md) still describe the old refusal, as the implementer said. I accept those as historical records.
- Mirror check: ~/cereal-s1 matches the checkout in src/c and tests/prove, apart from src/c/cbuiltin_pure.h (only in the checkout) and a stray tests/prove/.expected (which `diff -rq` showed only in the checkout), neither related to d1. So the binary I probed is the reviewed code.

Everything above is measured (probes and golden runs) except the full-suite and oracle results, which I took from the implementer's report.