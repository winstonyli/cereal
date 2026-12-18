<!-- agent report, survey:a1-varying-index, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/sv_z at the time -->

ITEM a1 SURVEY REPORT (v0.39.0, HEAD dde5028). Nothing in the Windows checkout or ~/cereal-s1 was touched; no git run; no processes left (pgrep on my dir is empty). Everything is in WSL A=~/g2r4/x/sv_z/a1.

HEADLINE
- Upper bound on the corpus is 0 goals and 0 functions. I built two unsound probes that go past what any sound frame could keep. Both left the tuple (3777,1372,1164,377,4318,6217) unchanged, with 0 verdict lines changed once :line:col is stripped and witness 'with' lines are ignored (measured).
- The varying-index frame is declined at 63 (loop head, field-array cell) sites in 40 functions (measured, `A/zlog_m4.txt`). 20 of those 40 functions have not-proved goals in le_t1. None of those goals depend on the unwritten elements.
- Trigger half 2 ("a corpus function that loses a goal only to such a store") is not met. Half 1 ("array-reading invariants") is partly met already, because specs can state slice equality (below).
- Recommendation: keep parked, reword the trigger. Do not build.

1. UPPER BOUND (Q1, all measured)
Probe tree: A/t, a copy of ~/cereal-s1 with an env-switched probe in src/c/prove_frame.c and prove_run.c (diffs in A/probe_frame.diff and A/probe_run.diff, 107 lines; throwaway, never to be copied into the checkout). The built probe binary is A/cereal_zp; the unpatched HEAD build is A/cereal_base.

Mode 0 (ZPROBE unset) is the sanity run. Tuple delta (0,0,0,0,0,0), and 0 non-witness diff lines against le_t1 (48 witness-only lines differ).

Mode 3 (ZPROBE=3) keeps the arrival memory at exactly the sites where `frame_mem` returns 0 (E7 gave up), with the E7 guard left on elsewhere.
- Tuple (3777,1372,1164,377,4318,6217), delta 0; 0 goals gained, 0 functions newly fully proved, 0 lost.
- Witnesses changed in 3 files (check.c, prove_smt.c, par.c), so the probe was active.
- Upper-bound argument (inference): every state of the probe is also a state of any sound frame, so no sound frame proves more.

Mode 2 (ZPROBE=2) is the "varying address treated as invariant" variant. `inv_tree` and the watermark are skipped, the head index is frame-fresh, and the guard is off.
- Tuple delta 0; 0 verdict lines changed.
- The frame was built at 59 of the 63 sites. The other 4, all in resolve_local_calls, hit a refusal while the address was evaluated.

Mode 1 (ZPROBE=1) drops every frame, including the invariant-address ones E7 already handles. It gains exactly 1 goal: cindex_at "bounds read ix->ev" (csymidx.c). That is an artifact. It comes from forgetting `(*first)--` (a constant address, which E7 already frames), not from a varying index. cindex_at stays 13 proved, 3 not proved. This is not evidence for item a1.

Why the sites are declined (measured, `why=` from the instrumented rerun `zlog_m4.txt`). All 63 fail `inv_tree`:

| Reason | Sites |
|---|---|
| address reads a cell the loop stores (a[i], the index scalar changes) | 29 |
| post-increment inside the address (a[n++], p++) | 13 |
| address loads a stored field array or pointer cell (a[a[k]] shape) | 10 |
| address loads an lvalue that is neither deref nor field | 10 |
| store used as an expression | 1 |

So 42 of 63 (sym-stored plus post-increment) are monotone-index shapes a range frame could target. The other 21 are data-dependent and no range frame covers them.

Classification sample. There are no gained goals to sample, so I looked at loop shapes instead; the goals that stay unproved there are bounds on parameter lengths, not facts about unwritten elements.
- edit_distance (common.c:269): `row[j]=v` with reads of `row[j]`, `row[j-1]` and `row[0]`.
- partition (par.c:352): `starts[n++]=i`, then `starts[n-1]` read.
- node_children (ast.c:14): `out[pos]=j` with `pos--`.
- prime (pcq.c:234): `t.var[t.n++]=...`.
- The other sampled functions I did not read; they are pq_pop, build_csr, compute_parents and aset_drop.

For these, a range frame would keep `row[0]` or the unwritten tail. Reading `starts[n-1]` needs the stored element itself, and a range frame alone cannot supply it. The 0-gain result says no corpus goal needs either.

Commands. Run by `A/runall.sh` and `A/zp3.sh`..`zp9.sh`. Each follows this pattern:
`export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO= BIN=A/cereal_zp OUT=A/out_mN ZLOG=A/zlog_mN.txt ZPROBE=N; flock ~/g2r4/r1/corpus.lock bash ~/g2r4/r6/s/corprun.sh; python3 -P ~/g2r4/scripts/g4an.py ~/g2r4/out/le_t1 A/out_mN </dev/null`
The tuples are in `A/tuples.txt` (modes 0, 1-old, 2) and `A/tuple_m3.txt`. `A/tuple_m1_dropall.txt` is mode 1.

2. TRIGGER (Q2)
- A scalar element read in a spec is still refused. Probe `A/p/q2.c`, function `sc_inv` (invariant `a[0] == 5`): "unsupported: a load through a pointer in a spec" (`src/c/prove_vc.c:416`; also `:342` for pointer fields). Output is in `A/p/q2_base.txt` (HEAD binary).
- Slice equality does speak of elements. `sl_inv` (invariant `a[0:1] == b[0:1]`, with a[0]=b[0] before the loop and `a[i]=0` for i>=1) is 6 proved, 0 not proved. `sl_none` (same, without that invariant) leaves "ensures" not proved. So a user can state a constant-range frame by hand today (golden `tests/prove/copy_int.c` uses `dst[0:i] == src[0:i]`).
- The tail form fails. `tail_inv` (invariant `a[i:n] == b[i:n]`) gives "invariant preserved: not proved (unknown)". That is z3 on the quantified, variable-lower-bound slice. A hand-written range frame in the spec language does not prove today.
- `sc_none` (a[0]=5; `for i=1..n a[i]=0`; return 10/a[0]) is not proved at the divisor (`q2.c:24:15`). A range frame [1,i) would prove it. This is a constructed example, not a corpus goal.
- The parked row's wording "invariants cannot speak of the elements" is too strong. Slice equality does, and scalar `a[k]` does not. The corpus files carry no pragmas, so no corpus loop has an invariant.

3. DESIGNS (Q3). Estimates and claims about unbuilt code are inference.
Searched: deleted the per-read hypothesis, the quantifier and the back-edge solver goal as separate concepts. Their jobs are folded into one term constructor plus the existing structural guard. Nothing else removed.

- D1, the parked design A (read-frame hypotheses plus a back-edge goal). It needs the reads known before the run (a two-pass or a lazy hypothesis list) and a goal that can fail on functions proved today. Its hypotheses do not travel into inner regions (u2 report, the `ne5_ok` gap). It has no data on this corpus: with no invariants there is nothing for it to use. Its one advantage is that a user invariant such as `i>=1` supplies the bound.
- D2, novel (not used by the surveyed tools as far as I know; unverified): a range-overlay memory term OVL(M, G, lo, hi), the arrival memory M with a fresh array G on [lo,hi).
    - Reads: `mem_sel` or the term constructor expands `sel(OVL,k)` to `ite(lo<=k<hi, sel(G,k), sel(M,k))`. There is no quantifier and no hypothesis, and it travels in the term like N1's store chain.
    - Bounds come from the loop itself. For a store whose address is affine in one monotone induction cell i (cell stored only as `i=i+d`; `a[i]`, `a[n++]`, `p++`), evaluate the address twice: on the arrival state, giving lo, and on the head start state, giving hi, as `inv_addr` already does on a scratch copy.
    - Needs a monotone fact i_head >= i_arrival at the head, plus a no-wrap fact. For signed i the standing "no signed overflow" banner covers it. For unsigned or narrow i it needs a back-edge entailment `i_head <u i'`, and a failure there would refuse; I have not measured how many of the 42 monotone sites are unsigned.
    - Guard: extend `frame_held` to stores whose addresses lie in [lo, A(i')). That check is on terms only (bit-vectors, no arrays).
    - Estimate about 200-260 lines: prove_frame.c +110 (induction check, the two evaluations, range guard), prove_smt.c +40 (OVL node and select expansion), prove_state.c +20 (the two-level PS_ARR2 class array), prove_run.c +15, plus about 15 probes in `tests/prove/loop_frame.c` and a varying-index shape in `fuzz_loop.py`.
    - It subsumes N1's single-address frame as the one-element range and the `a[n++]` and decreasing-index shapes. It does not cover data-dependent addresses (21 of 63 sites), calls or unknown targets, or 2D `a[i*m+j]` nests (an outer back edge sees the inner head's OVL, which the guard would not recognise).
    - Risk: the emitter must never see an OVL under an array-valued `ite`, so `sel` would need to push through `ite`; I did not check this.
- D3, whole-fresh fallback (today). Decide-by-data: D1 and D2 both gain 0 on 6217 corpus goals.

4. RECOMMENDATION
- Keep parked. Do not build D2 or D1 for the corpus.
- Reword the PARKED trigger to: "(a) a scalar element read `a[k]` in a spec (`prove_vc.c:416` refuses it today), or (b) a goal in the corpus or a real program that depends on an element an `a[i]=` loop did not write. Measured at v0.39.0 on 204 files: 0 of 6217 goals, 63 sites in 40 functions (A/zlog_m4.txt)." Also note that slice equality `a[0:k]==b[0:k]` already speaks of elements, and that `a[i:n]==b[i:n]` returns unknown.
- If it is ever built, D2 first.
- The trigger-text and "slice equality exists" claims may be copied into PARKED.md.

NOT CHECKED
- Other corpora (zstd, Lua, other repos) and any spec-annotated code. The 204 files carry no pragmas.
- The unsigned-versus-signed split of the 42 monotone sites.
- The z3 cost of any frame (nothing sound was built).
- fuzz_loop and fuzz_alias (no sound design built). tests/run.sh not run.
- Whether inline-spec loops would gain.
- The upper-bound argument is inference; the probe runs are measured.

FILES THAT MATTER (A = ~/g2r4/x/sv_z/a1)
- A/cereal_base (HEAD build) and A/cereal_zp (probe build).
- A/probe_frame.diff and A/probe_run.diff.
- A/out_m0 (control), A/out_m1_dropall, A/out_m2 (mode 2), A/out_m3 (mode 3), A/out_m4 (why-instrumented control).
- A/zlog_m0.txt through A/zlog_m4.txt (zlog_m4 has the `why=` column), A/fns.txt and A/fn_status.txt (the 40 functions and their le_t1 status).
- A/tuples.txt, A/tuple_m3.txt, A/tuple_m1_dropall.txt.
- A/p/q2.c and A/p/q2_base.txt (spec probes).
- A/t (probe source tree), A/runall.sh and A/zp*.sh (launchers).
