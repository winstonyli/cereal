<!-- agent report, e3 chk, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/e at the time -->

HEADLINE: e3's report largely holds. Every load-bearing number I re-derived matched or was within 1-2, and I found no wrong claim or silently dropped option. Gaps are small (below). All counts are measured on ~/g2r4/x/d1/out_c and e3's out_u / out_u2 in ~/g2r4/x/e/e3, unless marked inferred. Scripts are in ~/g2r4/x/e/chk_e3 (c.py, v.py, q.c); I edited no trees.

CONFIRMED (measured)
- Only-reason "the addr operation" is about 146 functions, not 113. By (function, file) key my own script finds 148. By name, first occurrence, it finds 147. e3's 146 comes from excluding same-name collisions. State it as "146-148 depending on dedupe". The old baseline le_t1 gives 113 by (function, file) key. e3 re-counted it as 112 by name, so the survey's 113 holds.
- None of the old only-reason functions went away: the old set minus the new set is 0 names. 34 are new, not 33 or 35.
- U1 tuple delta (0, +120, +116, +26, +1304, +1699) and U2 delta (0, +101, +97, +26, +769, +1012) are confirmed with g4an.py against d1/out_c. Neither run lost translated, reaching or proved-goal status.
- The `init_elems` "lost fully proved" is a name collision. Baseline has two functions of that name. One is "1 proved" and the other is "unsupported: the addr operation". The unsupported one becomes "46 proved, 8 not proved" in out_u. I did not check which file each is in.
- Remaining refusals in the 146 only-reason functions match. U1 has 12 plain "a loop changes a cell the loop scan missed" plus 2 combined with another reason, which is the 14. U2 has 30 plus 2 combined, which is the 32. I confirm 3 "a call with a pointer result" (h_strcpy, h_strncpy, h_strcat), and 1 residual "the addr operation".
- I read the U1 diff. It adds a dummy one-cell `PAR_OBJ` allocation per `&n` occurrence (`node_alloc`/`make_alloc`, keyed by node, not symbol). The slot is made fresh only at calls that receive it. So the "f(&n,&n) bypasses aliased-argument check" caveat is real, and so is "unsound: stores through &n are not tied to the slot".
- False proof: on tree_u, `p/b.c` (`*p=100; return a[n];` with `p=&n`) prints "0 proved, 0 not proved", so no failing goal is reported. The correct answer for that read is not proved. The baseline refuses it with "pointer local p", not "addr operation". e3 said only "baseline refuses", which is right.
- Contrast, with `set` an undefined callee: `f(int*a){int n=0; set(&n); return a[n];}` gives "not proved (sat)" on tree_u. That is the correct, sound answer.
- Models: baseline refuses `&n` (f and h in q.c) with "the addr operation".

SMALL CORRECTIONS
- The variadic share of the 34 new functions is 32 (19 reason "variadic call" alone, 13 "variadic call; the addr operation"), not 33. The other 2 were "the pointer local d" in le_t1.
- The literal refusal string is "the addr operation", not "address of an integer local". That phrase is only the task's label, so the survey's grep and wording should say so.
- Inferred, not measured: the U1/U2 "loop changes a cell" refusals being an artifact of storing the cell as a slot. Reasonable, but only a real D1 build settles it, and D1 might not hit them.

WHAT THE REPORT UNDERSTATES OR MISSES
1. Contracts. In D3 (opaque out-parameter) and in U1/U2 the callee's `requires` and `ensures` cannot mention `*o`, because the cell has no contents. Only D1 (a real cell) lets a contract such as `ensures *ok == 1` constrain `n`. I think this is the main reason to prefer D1 over D3, and e3 did not say it. It is an inference. I did not test whether the contract language can name `*p` for an out-parameter.
2. Soundness gap D1 does not close, though e3's text half-implies it does. "Every call forgets every cell" is sound only because pointer parameters are assumed distinct from locals and locals never alias each other. `p = &n` with `p` then passed to a callee is covered. `&n` stored into a struct field or a global, then written through by a later call, is also covered, because every call freshens every field array. A write through the pointer outside a call (`*q = ...` where `q` holds `&n`) is only sound if the deref path updates the cell exactly. That is the "ev_store routes through deref" step, and the one that U1 skips. The proof obligation is a test of exactly that, so the D1 probe set should include `p/b.c` and q.c-style probes.
3. The 40 overflow-intrinsic functions and the 8 alias-store functions are not in the only-reason set. D1 alone does not unblock them. e3 notes this for the intrinsics but gives no upper bound for the two groups combined. "Subsumes" is therefore not a corpus-gain claim.
4. Nobody measured D1's real precision. U2 is a slot hack, not D1. A real D1 keeps the cell in a field array, which every call already freshens. For functions with calls inside loops, the loop scan already treats field arrays specially, so I would expect D1 to beat U2 on the "loop changes a cell" refusals. That is an inference with no measurement. A recommended first step is a real D1 on locals only, compared with U2.
5. e3 did not list a cheaper variant that I think is worth recording as an option: D3 restricted to callees defined in the same file whose body never reads the pointed-to value. It would need no banner assumption. It is narrower than D3 and is not additive to D1, so it ranks below D1 and D3.

RANKING
I agree with e3's order. D1 first, keyed by symbol, as a Decide group before building. D3 is the cheap throwaway and is not a stepping stone. D2 and "do nothing" rank below. Nothing was silently dropped.

DEVIATIONS: I ran the corpus-derived counts only (no corpus runs, no builds). Single-file probes ran outside the corpus lock against ~/cereal-s1/cereal and ~/g2r4/x/e/e3/tree_u/cereal; they are seconds long. No processes left running.