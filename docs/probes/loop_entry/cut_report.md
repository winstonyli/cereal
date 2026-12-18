<!-- agent report, wf_ec1af746-1b9 cut, 2026-12-17; verbatim, paths are WSL ~/g2r4/x/sv_u at the time -->

**Result.** u1 and u2 cannot be one mechanism, and neither subsumes the other. u1's design A (push the head's invariants onto forward arrivals) and u2's N1 (write-set store chain) are already the smallest shapes. My only cuts are one field A doesn't need, N1's `LS_HARD` flag, and u1's other variants. This is mostly a paper review; my one command grepped the checkout's `src/c/prove_*` files.

**Why they don't merge**
- **u1 carries user facts.** A fact `inv_r(v_r)` is about a fresh head variable and only exists because the user wrote an invariant. It needs a channel because it isn't in the term, and `hy` is that channel.
- **u2 derives a frame.** The head memory is `store(..store(M,k1,v1)..,kn,vn)`, so the frame lives in the term and needs no hypothesis, goal or channel. pe4_ok, st15_ok and w4_ok have no invariant, so u1 cannot help them. nest_ok, ne5_ok, sb4_ok and sb5_ok are scalar cells with invariants and no array store, so N1 cannot help them.
- **Each fits the other's slot badly.** Putting N1 into candidate facts is u2's own design A. Its facts `X[k]==M[k]` would travel through u1's carry, which fixes the st15_ok nesting failure. But it then needs candidate generation, back-edge goals and a goal-or-refuse choice, which N1 avoids. Putting u1 into the term is impossible, because an invariant is a constraint rather than a store chain.
- **They are two axes of one description.** A region start is the arrival with the write set havocked, plus facts about the havocked values. N1 refines the first part from whole cells to addresses, so it is E4's `loop_stores` at finer granularity. A is the second part.
- **Neither is a new channel.** N1 deletes nothing and adds a flag. A adds a field. They touch different lines of `region_start` and `arrive`, so they can ship independently.

**Cuts to the designs**
- **c1, u1: drop `x->ninv`.** `Region.base` and `Region.nbase` are always NULL and 0 (prove_run.c:585 and 707, `typedef` at prove_int.h:73). Analyse could store the head's invariant terms in those fields instead of marking an offset in `x->base`. `arrive()` then pushes `region.base[0..nbase]` onto the kept arrivals, and `x->base` becomes the fixed prefix (b1, b2, requires; lines 715-733) plus the invariants as today.
    - This turns dead fields into the per-region channel and removes the new marker field, so A would no longer grow `Ctx`.
    - Inference from reading lines 585-737 only. I did not build it. It needs a check that the terms are built at region start (line 737) before `arrive` reads them.
- **c2, u1: don't ship variants B, C, D6, E or N6.** The reports show B, C, D6 and N6 regress goldens, and E equals A with more code. N7 is unbuilt and probably unsound, so leave it out too. Dead `Region.base/nbase` and `reqt` can go in the same commit, but `reqt` is "derivable" only per the report, so verify before deleting.
- **c3, u2: fold the back-edge guard into the design, not as an extra.** E5's `keep` is `!st[i] && loc[i]` and does not check stored FArr cells. Generalize E5 to "the back-edge memory is the head memory plus stores at frame addresses" and it covers both kept cells and N1's frame with one check. That is the only place the two reports share a concept, and it makes N1's `inv_tree` whitelist plus watermark a performance filter instead of a soundness assumption. The guard is unbuilt, so this is a proposal.
- **c4, u2: ship `LS_HARD` as a loop_stores level but delete the debug envs.** The "fallback to whole-cell fresh" path is the same code as today's E4. If the back-edge guard (c3) exists, the syntactic `inv_tree` check can be reduced to "address evaluates without region-fresh variables" (the `ps_any` watermark alone), which removes the whitelist. Unbuilt, and it depends on c3.

**What neither can delete.** `x->base` stays as a separate channel and E5's mask stays. u1 showed that moving invariants into `hy` regresses goldens through z3 and Int-tier query shape (B: copy_int and idx_stride_s0; D6: slot_loop). That is a solver-presentation issue, not a conceptual one. `loop_stores` levels stay, since N1 adds one. B' (same-record congruence for al1_ok) is a model assumption, not a mechanism, and should stay a separate decision.

**Gaps covered.** The three-part union (A + N1 + c3) covers nest_ok, ne5_ok, sb4_ok, sb5_ok (A) and pe4_ok, st15_ok, w4_ok (N1). It leaves al1_ok (B' only) and varying-index stores such as `a[i]` open.

**Against the reports.** The cuts beat u1's variants B to N6 and u2's design A (Houdini) and C (disjointness query). They lose nothing against A or N1 themselves, which remain the recommended designs.

**Next**
- **a1 Ship A.** It is 4 lines and zero corpus change.
- **a2 Ship N1 with c3.** The guard goes first, or in the same change.
- **a3 Decide B'.** It adds a banner assumption.
