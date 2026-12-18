<!-- agent report, wf_f4b1dd22-0ff review, 2026-12-17; verbatim, paths are WSL ~/g2r4/x/w1 at the time -->

REVIEW of uncommitted w1 (N1 frame + back-edge guard), cereal checkout. Verdict: no false proof found, no critical finding. 4 important or minor findings, none demonstrated as a wrong result.

Probes: my own build in WSL ~/g2r4/x/w1/rev (rsync of the checkout; binary ~/g2r4/x/w1/rev/cereal; probes p/p1.c..p4.c). Compared against cereal_base.
- 39 hand probes agree with base, or gain only sound proofs:
  - memcpy/memset builtins, libc memset, struct copy, compound assign, post-decrement
  - nested loops with the inner loop storing the same element, break/continue/do-while
  - local arrays, aliases through ?: and conditional pointer moves, a store index that changes
  - unsequenced sibling stores
- Gains were n1, n3, n4 and n6, each checked by hand and sound.
- Goldens loop_frame, loop_entry_adv and loop_carry reproduce byte-for-byte.
- fuzz_loop seeds 21-23: FALSE PROOFS empty, gained 0. I stopped the run there (about 1.3 min per seed under load). No processes of mine remain.
- I never saw a demonstrated wrong refusal or false proof, so every finding below is by reading.

CHECK (1) the guard cannot be skipped. Sound by reading.
- arrive() (prove_run.c:586-595) checks every cell on every back edge: `back = from != TN && body[t][from]`, and h->v NULL refuses.
- keep==2 iff h->fr[i] is set, which is exactly the cells that got frame_mem(h). head_save runs right after region_start for r>0.
- Cell loc 0 for a keep==2 cell is refused (`!s->loc[i]`). Cells with loc 0 and keep 1 behave as before.
- Terms are never simplified (mk() only pushes), so the shapes are exact. Verified against the builders:
  - ps_store(arr,idx,val) has a=arr, b=idx, c=val.
  - ps_ite(c,a,b) has a=cond, b=then, c=else, so held() reads n.b and n.c correctly.
  - mem_put for a class is store(m, slot, store(sel(m,slot), idx, v)), and sel is op2(PS_SEL, m, slot), so mem_unput's test `v.a` is a PS_SEL whose a and b equal n.a and n.b matches.
  - merge builds only ite chains over the cells.
  - Plain memory has no row stores, so the plain-shape fallback in mem_unput cannot misread a class store.
- A frame address with a PS_VAR >= wm (which includes head-fresh variables) can never match: frame addresses contain only old variables, and the real address is compared structurally.
- Soundness therefore reduces to two things: frame addresses are old-only (wm), and the guard compares real stores structurally. So the reviewers' "no run-time check" worry is partly wrong: the guard is a run-time check of the real store terms against the frame. inv_tree is only what turns the guard's refusal into a graceful whole-cell fallback.
- This matches the author's c4 result.

CHECK (2) inv_addr rollback (src/c/prove_frame.c:70-97). No state leak found.
- ev's persistent mutations in Ctx: goals, acc, kills, gnode, jb, L, pool, args, atens, inspec (all restored), why, x->abase (aroot, global by design), and ps variables and nodes.
- inv_tree excludes TO_CALL, so x->ret, call-time state and racc/rwalked are untouched.
- vec_push(&x->al) occurs only in prove_scan.c. The seq_replay and logacc entries are cut by acc.len.
- The stale x->why after a refusal is harmless: it is rewritten before use.
- Each of the following is rolled back to a constant or left alone, so it is fragile but not wrong:
  - Minor, prove_frame.c:90-93. pool, args, atens and inspec are reset to NULL/false instead of restored to their saved values. This is safe only because region_start is called at top level. Save them, as the code already does for gnode and L.
  - Minor, prove_frame.c:84. `d` and `off` are modified after setjmp. They are not read after a longjmp, so this is fine.
  - Minor. The scratch state sc is shared across the stores of one frame_mem call. A successful earlier evaluation can remake a stale cell in sc, so a later store reads a >=wm variable. That is conservative (fallback, or the guard refuses), never unsound.

CHECK (3) warm-up. Sound by reading.
- Named (memoized) variables created lazily during ev are only aroot's `as%d_%u`/`ab%d_%u` (one per allocation and width, function-global, constant across iterations) and `nul%d`, which is not in an address.
- cell_fresh's names (`M%zu_r%u`, `v..._r%u`, `t%zu_r%u`) are made only in region_start, after wm, and are unique per region. Warm-up cannot create them, so it cannot make a head variable look old.
- Other warm-up variables come from ps_fresh in obj_remake on the scratch copy. They are < wm but never reach a real term, because each real evaluation remakes its own variable, which is >= wm and so is rejected.
- Important (design), region_start prove_run.c:517 plus frame_mem's `h == NULL` mode. The warm-up exists only to force aroot variables below wm. It runs ev twice per eligible cell, and frame_mem has two behaviours selected by a NULL pointer plus a magic `(size_t)1 << 30` watermark. A single mechanism would delete this: create aroot eagerly for every allocation and width in st_entries, or exempt aroot variables from new_var. That removes the warm-up, the magic number and the NULL mode, and it fits the Tripwire rule. Confirm first that it does not move goldens.

CHECK (4) LS_HARD (prove_run.c:466-500). Covered.
- A call marks every field-array cell HARD. An unknown-target store marks all cells HARD.
- A fresh store always contains a TO_CALL child inside `in`, so the call marks the cells HARD.
- Struct copy, intrin/builtin memcpy/memset and libc calls all refuse or are HARD. Probes p1.c show unsupported or no change.
- TO_POST wraps a TO_STORE, which is visited.
- Residual (pre-existing, not new): a call does not mark pointer cells. This rests on the banner's "a call does not re-point a pointer field".
- The `|=` flags mean `st[i] == LS_FRESH` is exact, but the comment "the largest of the levels wins" above the enum is stale (pre-existing).

CHECK (5) quality and Tripwire findings.
- F1 important (duplication that can drift), prove_frame.c:83-93. inv_addr re-implements ev_store's target evaluation: the deref-vs-field_base split, the `!rec` condition, and `farr_of == c`. Any future change to ev_store (a new refusal or width rule) is not mirrored. Extract one shared `store_target(x, s, lv, &p, &off, &k)` used by both ev_store and inv_addr. This is also why field_base had to be exported.
- F2 important (wrong refusal path by reading, not demonstrated), prove_run.c:589-592 with seq_pois (prove_pois.c:350). A body store under an unsequenced sibling write gives the cell a fresh memory variable. That variable is >=wm, so frame_held refuses with "a loop changes a cell the loop scan missed". Before this change the cell was whole-fresh and had no check, so such a function stayed supported. I could not trigger it with five sibling-store probes: p2.c sp1..sp5 match base. The cost is per function (whole function unsupported), not per goal. A cheap fix is to fall back at region start when any in-loop store is sibling-poisoned, or to treat a fresh-variable back edge as whole-cell fresh.
- F3 minor, prove_run.c:593 and prove_int.h HeadRef. `keep` is now a magic 0/1/2, and the guard is a nested ternary with a brace-wrapped single `if`. fr, nfr and keep==2 are three parallel arrays that encode one fact (keep==2 iff fr[i] != NULL). In head_save, `h->fr &&` is dead, because region_start always sets fr before head_save. Use named enum values (as LS_ does) or a single `Frame {Addr *a; size_t n}` per cell. The doc comments on head_save (E5) and on loop_stores do not mention frames.
- F4 minor, prove_run.c:10. `#include "c/prove_walk.h"` is unused there. grep finds no PsSet or ps_* in prove_run.c.
- F5 minor, prove_run.c:504 vs loop_stores. loop_nodes(x,t) is computed twice per region (prove_func's loop_stores and region_start). The `st[i] == LS_FRESH` predicate appears three times (the warm-up and both freshening loops). Pass `in` through, and add a one-line helper for the predicate.
- F6 minor, prove_frame.c:41 same_term. It is a memo-less structural recursion. prove_walk.h's own header says shared DAGs make unmemoized walks exponential. It is applied only to addresses, which are a few nodes, and shared leaves short-circuit on `a==b`, so it is fine today. Add a one-line comment, or memoize if addresses ever carry ite chains.
- F7 minor, docs. The PARKED row cites `docs/PROVE_LOOP_ENTRY_PLAN.md E7`, but the plan contains no E7 text. The only plan diff is another session's E6. The work needs an E7 paragraph, a Searched line, and the c4 negative result (the checklist's docs item).
- F8 minor, report accuracy. The witness-only `with` line that changed is in al2_bad (loop_entry_adv.c:670, `$len(u)` 1 -> 2), not al1_ok.
- D3, the run.sh array-term allowlist, is fine. mem_unput is in the same file as mem_put and is the only added PS_SEL user.
- D4 (loop_carry.c) is fine. The q10_bad change preserves its intent.

Files reviewed in the checkout:
- C:\Users\Winston Li\Documents\GitHub\cereal\src\c\prove_frame.c
- C:\Users\Winston Li\Documents\GitHub\cereal\src\c\prove_run.c
- C:\Users\Winston Li\Documents\GitHub\cereal\src\c\prove_state.c
- C:\Users\Winston Li\Documents\GitHub\cereal\src\c\prove_int.h
- C:\Users\Winston Li\Documents\GitHub\cereal\src\c\prove_vc.c
- C:\Users\Winston Li\Documents\GitHub\cereal\tests\run.sh
- C:\Users\Winston Li\Documents\GitHub\cereal\tests\prove\loop_*
