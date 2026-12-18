<!-- agent report, wf_f4b1dd22-0ff attack, 2026-12-17; verbatim, paths are WSL ~/g2r4/x/w1 at the time -->

VERDICT: sound as far as tested. I found no false proof and no hole in the w1 frame, and no new refusal on a true program.

Scope: I made one new WSL dir, ~/g2r4/x/w1/atk (a copy of ~/cereal-s1, rebuilt, sources identical to the checkout). I ran no git, committed nothing, and left no processes of mine running. The only process left is root's unattended-upgrades daemon.

PROBES (~190 new functions)
- Files are in ~/g2r4/x/w1/atk/p/: ak1.c, ak2.c, ak3.c, ak4.c, ak5.c, ak7.c, plus ak6.c (a one-function check, below). All are new; none are copied from U/p or atk_u2/p.
- I ran each file through base (~/g2r4/x/w1/cereal_base) and through w1 with ./cmpw.sh. Outputs are out_ak*_{base,new}.txt.
- Result: no _bad function is fully proved by w1. A fully proved _bad is a "N proved, 0 not proved" line.
- "a loop changes a cell the loop scan missed" appears 0 times in w1 on any probe.
- Families covered:
  - Store position: in the increment, in a do-while condition, after continue, after break, in a switch case, behind &&, goto loops, compound assignment, -- and ++.
  - Nested loops: the inner loop re-stores the outer frame cell, a varying inner index, a reset after the inner loop.
  - Index sources: a loaded cell the loop stores, a scalar stored in the loop (including a store through &local, which the prover refuses as unsupported), pointer locals moved by q--, q=w and p++, and a local array used as an index table.
  - Aliasing: q=a+k, a[1] versus 1[a], a[(a+2)[-1]], a[i-i+1], struct copies p[1]=p[2], struct fields reached through pointer fields, and the stored pointer re-pointed (s->p=b).
  - Free objects from mk(), class memory (struct T arrays with a varying or invariant element index), and unsequenced stores such as a[0]=a[1]=0.
  - Calls with ext and builtin memset or memcpy, globals and statics (refused as unsupported before any loop), and sizeof-style int/char index forms.
- Many probes reach no loop and are refused as unsupported identically on base and w1: ternary-selected pointers ("a pointer that is assigned two allocations"), G/GA globals, address-taken scalars, char/short views, and `$len` of a pointer-field array.
- Probes where w1 gains over base (each remaining not proved is a genuine goal, each new proof is true):
  - ak2: y14-y18 and y22, where the proved a[4] is never written.
  - ak5: z02, z07, z08, z15, z17, z18.
  - ak7: o01-o07, o09-o11, o13-o15.
  - z15 relies on two mk() results being distinct allocations. That is the documented assumption and is the same without the loop (ak6).
- gcc check: I compiled and ran every harness-able (int *a, long n) function; the other signatures (struct, extra-parameter and long-index probes) I did not run, and k01/k04/k05 call a stub ext that zeroes q[0..3]. 36 of the 37 _bad ones crash with SIGFPE; the 37th, h13_bad, is genuinely true (my error: a[a[a[0]-2]&7] hits a[2] only). The 5 _ok ones run clean.

MUTANTS (do my probes discriminate?)
Each mutant is a rebuilt copy of the tree (~/g2r4/x/w1/atk_m1 and atk_m2).
- m1 (watermark check disabled, inv_tree kept): no change. inv_tree alone is enough for everything I wrote.
- m2 (inv_tree disabled, watermark kept): the guard turns 21 probes into refusals, and none become a false proof. Probes: i01-04, h05-h13, d04-d06, d08, z11-z14. So the back-edge guard does catch varying addresses on its own.
- The implementer's own mutant (both layers off) false-proved only mc_bad and s2_bad, because the address held the loop's own head variable. I found no further shape that defeats either layer.

SOURCE REVIEW (no flaw found)
- inv_tree and the scalar/pointer slot indices agree with st.
- Every writer of a field-array cell goes through store_cell or the evaluated cell; calls and unknown targets set LS_HARD.
- same_term covers every field of PsNode.
- mem_unput cannot mistake a whole-slot class store for a frame store.
- The ite arms in frame_held are sound.
- Nested loops: the inner frame address is checked against the outer frame by structural equality, and the outer inv_tree rejects any inner-stored scalar.
- Residual risk (inference): soundness still rests on the syntactic whitelist plus the watermark; a new writer of field-array cells that bypasses TO_STORE would defeat both. I found none (grep of mem_put/ps_store writers: only the store path in prove_vc.c).

FUZZ (all done, all exit 0)
- fuzz_loop seeds 21-40, 150 funcs each, BASE=cereal_base: FALSE PROOFS: [] on all 20; total gained = 27.
- fuzz_alias seeds 9-16 (40 bodies): no false proof on any; each seed reports proved = true.
- atk_u2/gen.py seeds 41-60 (60 funcs each, gcc oracle): FALSE PROOFS: [] on all 20; total gained-vs-base = 209.
- "scan missed" appears 0 times in the fuzz log.

PRECISION COST OF THE GUARD
- No new refusals anywhere in the probes, fuzz or gen runs.
- I wrote ~14 true programs (ak7) stressing ite-merged arrival indices, continue, break, goto, nested loops, kept pointer offsets, a struct-array index and a pointer-field array. None is refused, and none loses a proof against base. One is not proved, o08, which is genuinely bad for k=2 (my labelling mistake).
- This includes the gain on shapes with multiple stores at k and k+1.
- The only precision limit is the one the implementer already reported (cut c4 and inv_tree falling back to whole-cell fresh).

Probe-writing notes: the harness is ~/g2r4/x/w1/atk/cmpw.sh (per-function base vs w1 verdicts), the gcc runner is mkrun.py in the same dir, and the fuzz log is fz_log.txt in the same dir.
