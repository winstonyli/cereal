<!-- agent report, verify:a1-varying-index, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/sv_z at the time -->

VERIFICATION of item a1-varying-index (v0.39.0). Verdict: the headline and the recommendation (keep parked, do not build) survive. I found 2 wording errors and 3 omissions. Nothing is wrong enough to change the recommendation. I did not rerun the 95 s corpus; I recounted from the kept output dirs. Everything below is measured unless marked inferred.

CLAIMS CHECKED
1. CONFIRMED. Tuples for m0, m2, m3 and m4 are all (3777,1372,1164,377,4318,6217), delta 0. The check was `g4an.py ~/g2r4/out/le_t1 A/out_mN`.
2. CONFIRMED. I diffed every one of the 204 files against le_t1 with `with` lines and :line:col stripped. m2 and m3 differ in 0 files. m1_dropall differs in exactly 1 file, src/c/csymidx.c, where `bounds read ix->ev` goes from not proved to proved.
3. WRONG, minor. The report says cindex_at "stays 13 proved, 3 not proved". The le_t1 baseline is 12 proved / 4 not proved, and mode 1 gives 13/3. It is a +1 gain, not "stays", which fits the report's own tuple and its "artifact" reading.
4. CONFIRMED. zlog_m4 has 63 lines in 40 distinct functions, all unique. The `why` reasons are sym-stored 29, post 13, load-stored-cell 10, load-lv 10, store 1. These match the report's table.
5. CONFIRMED. zlog_m3's site list (function, head, cell) is identical to zlog_m4's, so mode 3 acted at the same 63 sites. Mode 2 logged only 4 sites, which matches the "4 refusals" claim. The 4 are all in resolve_local_calls, per the report (the log was not re-read).
6. CONFIRMED. I read the probe diffs and the code. Mode 3 keeps the head-start `s->loc[i]` (arrival memory) wherever frame_mem returns 0. Stored cells have `keep=0`, so there is no back-edge check. `frame_cand` is `i >= sl.len && st[i] == LS_FRESH`, so only field-array cells are probed.
7. CONFIRMED, probe is active and over-permissive. I wrote /home/winstonyli/g2r4/x/sv_z/a1/v/fp.c: fp1 overwrites a[0] with `a[i]=0` from i=0, and fp3 does `a[i--]=0` down to a[0]. Both then compute `10/a[0]`.
   - HEAD (cereal_base) and cereal_zp mode 0 both leave the divisor not proved, which is correct.
   - ZPROBE=3 proves the divisor in fp1, fp2 and fp3, which are false proofs. So mode 3 is a real over-approximation: it is at least as permissive as any sound frame, and it does reach varying-index stores.
   - On q2.c under ZPROBE=3, sc_none, tail_inv and sl_none all become proved, so the probe does gain where a goal depends on unwritten elements. The corpus 0-gain is therefore informative, not an inert probe.
8. CONFIRMED. I reran q2.c on cereal_base. sc_inv gives "unsupported: a load through a pointer in a spec". sl_inv is 6/0 and sl_none leaves `ensures` not proved. tail_inv gives "invariant preserved: not proved (unknown)". sc_none leaves the divisor at q2.c:24:15 not proved. Output matches p/q2_base.txt except for the added header lines.
9. CONFIRMED with a caveat. 20 of the 40 functions have not-proved goals in le_t1.
10. WRONG, in a sample claim. The report says the goals left unproved in the sampled loops are "bounds on parameter lengths". For edit_distance (common.c:269) the 3 unproved goals are `bounds read a` at 285:37, `bounds read b` at 285:49 and `bounds read row` at 286:49.
    - The third is a read of the local array `row`, not a parameter length. The cause is that j >= 1 is lost at the inner head, so `row[j-1]` can wrap. That is a loop-counter fact, not an unwritten element, so the conclusion stands.
    - The sampled build_csr and prime are unsupported in le_t1 and carry no goals.

OMISSIONS
- 20 of the 40 functions with declined sites have no goals at all in le_t1. They are `unsupported` for other reasons (a call with a pointer result, the addr operation, and so on). Examples: build_csr, prime, lex, expr, agg_class, opq_label, resolve_local_calls, index_check_graph. For those the 0-gain upper bound is vacuous, because they cannot be proved regardless. The real denominator is 20 functions, not 40. The recommendation is unaffected, and arguably stronger.
- The probe covers field-array cells only (`fa`). That is where these stores live, but the report should say so.
- D2 (the unbuilt range-overlay design) is not shown sound, and the report does not claim it is. One concrete hole to record, which is inference: a "monotone" induction cell is not guaranteed by "stored only as i=i+d" when d is a signed variable.
  - Example: with i going 0, then 5, then 2, the stores at 0 and 5 are not covered by the head range [lo, 2).
  - The guard only checks the current iteration's stores against [lo, A(i')). It must also entail d >= 0 (or d <= 0) on the back edge, not just no-overflow.
  - Probe fp2 and fp3 in A/v/fp.c are shaped to catch this. A sound D2 must leave all three divisors not proved, as HEAD does.

RECOMMENDATION: survives. The corpus evidence says no goal depends on elements a varying-index store leaves unwritten, and the mode 3 and mode 2 probes would have shown it if one did. Reword the PARKED trigger as proposed, but add that half of the declined sites are in functions unsupported for other reasons.

NOT CHECKED: the 95 s corpus rerun; zlog_m1, m2 and m0 contents beyond line counts; the claims about D1/D2 line estimates and 42/21 site splits beyond the why-counts; unsigned versus signed splits; z3 cost.

FILES (all under /home/winstonyli/g2r4/x/sv_z/a1): v/fp.c (my false-proof probe, outputs shown above only), plus the report's own out_m*, zlog_m*.txt and tuples. No processes left running (pgrep clean); I touched nothing in the Windows checkout or ~/cereal-s1.
