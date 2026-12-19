<!-- agent report, e4 chk, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/e at the time -->

CHECK e4: the numbers hold, but the report overstates E4C's soundness and leaves out three unstated risks. I recounted the corpus and read the probe patches. I did not re-read every code claim.

CONFIRMED (re-derived, measured)
- Baseline tuple is (3777,1577,1358,426,6385,8861), as stated.
- `g4an` against each variant output (~/g2r4/x/e/e4/o_*) reproduces every tuple exactly:
  - C: (1599,1377,428,6578,9137), delta +22/+19/+2.
  - J: (1664,1441,435,7445,10246), delta +87/+83/+9, +1060 proved goals, +1385 goals.
  - N: (1605,1383,428,6452,8996), delta +28/+25/+2.
  - P: (1594,1375,426,6425,8942), delta +17/+17/+0.
  - P+C: (1621,1399,428,6621,9237), delta +44/+41/+2.
  - ALL: (1758,1529,439,8003,11120), delta +181/+171/+13, +1618 proved goals, +2259 goals.
- In every variant the LOST lists are empty (no function lost in translated, reaching, proved-goal count or fully proved).
- The ~/cereal-s1 tree is untouched. Only src/c/prove_{run,scan,state,vc}.c differ in the probe tree.
- The patch diff shows E4J, E4N and E4P are unsound, as the report says. For example, J leaves `s->loc[pi] = v.t` where `v` points into a different allocation than the entry's.
- Only-reason counts, recounted by me from d1/out_c (2221 unique names; I dedup by name across includers), against the report:

| Reason | My only | Report only | My first | Report first |
|---|---|---|---|---|
| two allocations | 85 | 84 | 115 | 111 |
| the pointer local | 33 | 33 | 47 | 47 |
| assigned a non-pointer | 25 | 25 | 39 | 39 |
| used as a value | 23 | 23 | 29 | 29 |
| pointer comparison | 23 | 23 | 24 | 24 |
| ptrdiff | 13 | 13 | 22 | 22 |
| initializer | 3 | 3 | 23 | 23 |
| register with no single | 2 | 2 | 5 | 5 |

- The two-allocations differences (85/115 against 84/111) are within dedup-choice noise: 45 names carry different reasons in different includer files, and my script takes the first match.
- "Two allocations" does fire for pointer registers. It is the `ev_store` message at prove_vc.c:500, reached for TO_REG as well as TO_SYM, so the `?:` register case from S2 is real.
- PROVE_POINTEE_PLAN.md says the full partition buys "+10 translated and 0 reaching" on a 699-translated base (lines 17, 32, 86, 106). Today's base is 1577, so that figure is stale.
- PARKED row 360 does contain "held for pointer comparison and the entry table". Row 349 does say "17 of them step a parameter cursor", and its trigger is "20 or more functions that otherwise translate".
- The 28 call-site count and the "about 70 `.al` uses" are unchecked, but grep shows `alloc_of_sym` in 4 files and `LBind` on 4 lines. That fits the deletion list.

WRONG OR OVERSTATED
1. E4C is called "sound" and "nearly the sound version". The patch (patch2.py) is looser than that.
   - Same-`al` compare and ptrdiff use only the static allocation index. A node-keyed or per-load-site allocation inside a loop can be two different runtime instances. `stale_carried` does not guard this.
   - A WIN_MEM window (member address) is not excluded for compare or ptrdiff. `TO_PTRADD` special-cases it.
   - ptrdiff does not check that the operands' element sizes match.
   - Offsets are in elements, so the subtraction scale is right only when sizes match.
   - Unsigned offset compare with no in-object check is acceptable only if UB is assumed.
   - So +22/+19 is a ceiling, not a sound figure. A sound version needs a single-instance check and a WIN_MEM refusal.
2. "The value dies within one full expression" for most of the 84 "two allocations" names is unverified. The `?:` regex counts of 39 and 74 are the report's own heuristics, and I did not rebuild them. I checked one: `json_bool(w, v ? "true" : "false")`-style code is the target shape. S2's yield on the current base is therefore unmeasured, as the report says.
3. "Row 349: 23 functions" is stale, which the report says. My row 349 text shows 17 steppers, and the report's 16 is a regex heuristic. Neither is measured.
4. The report says the PROVE_POINTEE_PLAN premise is stale. Line 27 of the same plan already re-measured G1b (NULL) on a 1070 base at +17/+15/+2. Today's NULL probe gives +28/+25/+2, so the plan's NULL figure is also out of date, not just the partition figure.

MISSING OR UNSTATED RISKS
- The proved-goal gains in J, N and ALL are meaningless, since the variants prove against a wrong allocation. The report says so for goals. It does not say the same applies to fully-proved (+9, +13). Treat those as unverified.
- The report marks C as the only non-unsound probe. P also has a semantic defect the report mentions only in passing: ensures at return reads the current offset. Its +17 is "does not refuse", not "proves correctly".
- S2 (tail-duplicating the rest of the full expression per `?:` arm) was not tested against side effects and sequencing. Duplicating a sequence of calls changes call-site identity (call-result allocations). The same call-result allocation could then exist twice, which is the multi-instance defect PROVE_POINTEE_PLAN rejected once. I did not check whether `add_goal` really ANDs same (loc, label) goals per path condition. The report cites it as basis without a read, and I did not read it either.
- No cheaper alternative was considered for the "two allocations" case. One option is allowing a join only between allocations with identical length, layout and constness. String-literal `?:` arms would need a per-length ite (lengths differ, e.g. "true"/"false"), so that shortcut does not cover the main shape. This is inference, unmeasured.
- The J ceiling counts only functions that stop refusing. It does not show how many of those 87 have a pointer-select that later reads would actually need to model. Reads through the joined pointer are unsound in J, and many of those 87 may be only passed to a call.

NOT RE-DONE
- No sound prototype, no fuzzers, no goldens, no timing.

Work dir: ~/g2r4/x/e/chk_e4 (I created nothing in it), plus scratch scripts in the Windows temp dir. No processes left running.