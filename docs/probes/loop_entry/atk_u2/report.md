<!-- agent report, wf_ec1af746-1b9 attack:u2, 2026-12-17; verbatim, paths are WSL ~/g2r4/x/sv_u at the time -->

u2 ADVERSARIAL REVIEW. Verdict: SOUND AS FAR AS TESTED. I found no false proof, and every number I rechecked reproduces. Nothing in the checkout or ~/cereal-s1 was touched. All work is in WSL ~/g2r4/x/sv_u/atk_u2 (A). No processes of mine are left running.

BUILD
- I copied ~/cereal-s1 to A/t and built HEAD as A/cereal_base.
- I applied ~/g2r4/x/sv_u/u2/u2_frame.diff cleanly and built A/cereal_n2. It has the same size as theirs; the bytes differ only through build paths.

1. PROBES
I wrote about 150 new probe functions, none copied from theirs. Many were refused as "unsupported" by the front end or the model, so those test nothing about the frame. About 110 were supported and exercised the frame.
- Files: A/p/atk.c, atk2.c, atk3.c, atk4.c, atk5.c, inv.c.
- Check: for each _bad probe I confirmed the "divisor" goal stays "not proved", not just the summary line. Script: A/dv.awk.
- Result: no _bad probe is fully proved or has its divisor proved. Two apparent exceptions are mislabels, true statements that base also proves: ut3 (guarded read) and nest3 (a[1]=5 set in the same iteration). uv2_bad is proved on both base and prototype; it rests on the "distinct parameter allocations" banner.
- Refused identically on base and prototype, so the frame never sees them: address-taken locals (`&k`, `**pp`), globals, memset/memcpy, atomics, asm, irreducible loops (g1), bitfields, 2-D arrays, pointer arrays, casted struct views (o1), pointer-parameter `a++`, and array reads in specs (so invariants cannot read arrays).

Supported attack families, all stay not proved:
- Index changed in the loop through: a stored scalar, a struct field via an alias (`t->k`), an array cell (`b[0]` via a derived pointer, `*pk`, `a[a[2]]`), a pointee of a pointer parameter, a local array element, a local struct field, an inner-loop store, a sibling loop, a swap, or `k--` / `k = k-1`.
- Body-local index declared inside the loop (`long k=i`, `k=(i==0)?2:1`) and body-local pointer `q=a+i`.
- A pointer local or a struct field pointer advanced in the loop (`q=q+1`, `s->p=s->p+1`).
- Stores in the do-while condition, the for increment, and the for condition.
- Conditional lvalues `*(c?&a[2]:&a[1])`.
- Two arrivals with different index values.
- Nesting up to depth 3, with the index changed by an outer loop or between inner entries.
- Index unrelated to the read, or overflowing to it (`a[k+1u]`, `a+2` with `q[k]`).
- Untouched arrays, struct-array elements `p[k].x`, and `$len`-sized reads.
- Free-object classes (struct pointer fields p/q, `u->a->x`, `u->b->y`, shifted overlap `p[0]` vs `q[1]`, `u->a[0].x` vs `u->b[1].x`).
- Two probes where u/uv differ by the unsigned view; one distinct-parameter case.

Gains on true (_ok) probes, as expected: w1_ok, w2_ok, la3_ok, ls2_ok, sib3_ok, fo4_ok, fo12_ok, ok1_ok.

2. DIFFERENTIAL FUZZER OF MY OWN
- A/gen.py generates random array-index loop programs. They use invariant and varying store indices and indices read from the array, up to depth-3 nesting, and break/continue.
- The oracle compiles the same code with gcc and runs it over inputs. It aborts at the first zero divisor via longjmp, so only first-violation sites count.
- Any proved site not violated in 40000 random inputs is rechecked over the full 4M-input grid.
- First version was wrong: it counted violations after an earlier one. The three "false proofs" it showed also appear in the base binary and were oracle bugs, which I fixed.
- Final run: seeds 1-4 with 60 functions each, then seeds 5-40 with 80 functions each (2880 functions, 36 seeds). Result: 0 false proofs.
- It is not vacuous: 2109 sites proved, 4737 violated, and 609 sites proved by the prototype but not by base. One run showed 89 proved sites and 30 gained.

3. REQUESTED FUZZERS
- fuzz_loop.py seeds 21-40, N=150, BASE=cereal_base: all 20 seeds exit 0 and FALSE PROOFS [] on every seed. Sites gained over base totalled 29 across seeds 21-40, so it is non-vacuous. Base false proofs 0.
- fuzz_alias.py seeds 9-16, NBODIES 40: all 8 seeds exit 0 and FALSE PROOFS [].
- Logs: A/fz_log.txt, A/gl.txt, A/gw/.

4. DO THEIR NUMBERS REPRODUCE?
- Goldens: yes. 206 files; only loop_entry_adv differs from .expected. pe4_ok, st15_ok and w4_ok go from 3 proved / 1 not proved to 4 / 0, and no _bad changes verdict.
- Corpus: yes. The tuple is (3777,1372,1164,377,4318,6217). cmpf gives regressions 0 and gains 0. gdiff gives 0 changed verdict lines. Run time was 84 s wall.

5. OBSERVATIONS (not holes)
- Soundness rests on two things. One is the inv_tree whitelist, which rejects any load of a cell the loop stores (`st[c]`), plus the `ps_any` watermark on the evaluated address term. The other is the loop_stores marking. There is no back-edge check for stored FArr cells: E5's `keep` is `!st[i] && loc[i]`, so a mismatch between inv_addr and the real store would go undetected. I could not construct one, but their proposed structural back-edge guard would turn any such mismatch into a refusal. I recommend building it before adopting N1.
- The tests could not exercise element reads in invariants (refused: "a load through a pointer in a spec"), so frame-vs-invariant interaction is covered only by fuzz_loop shape 3, which uses scalar invariants.
- The unsupported constructs listed under "Probes" never reach the frame, so the frame code is untested for them.
- Another session writes to the shared scratchpad, so use unique file names there.
