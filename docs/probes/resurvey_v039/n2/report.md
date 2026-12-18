<!-- agent report, survey:n2-cursor, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/sv_z at the time -->

RESULT (v0.39.0, HEAD dde5028, corpus 204 files, baseline ~/g2r4/out/le_t1)

Recommendation: do not build option C (the cursor offset cell) as its own item. Keep the PARKED row, split it, and update the trigger. A sound cell-offset design gains about nothing in this corpus (measured upper bound below). The value is in two neighbours instead: assigned pointer parameters (volume, inferred ~25 functions) and the named-allocation stale read (measured upper bound +7 translated).

HEADLINES
- Cursor shape (a pointer cell advanced, then read through): 19 functions found by source scan plus a trace. 5 translate and all 5 have not-proved goals. 14 refuse, and only 1 of those (px_primary) lists the stale-read reason, among 3 reasons. Only 1 not-proved goal anywhere is attributable to the advance itself (px_cond 210:26).
- Stale read of a named path allocation: 46 functions refused "a pointer read after the function may have re-pointed it". 35 are cause "named" (33 named only, 2 named plus no-slot) and 13 are "no length slot" (11 plus the 2 shared). 15 refuse for that reason alone (10 named only, 2 named plus no-slot, 3 no-slot only).
- Prototype A (unsound, cursor store keeps the cell present, offset forgotten): tuple (3777, 1372, 1164, 377, 4319, 6217) against baseline (3777, 1372, 1164, 377, 4318, 6217). That is +0 translated, +0 reaching, +0 fully proved, +1 proved goal. The one goal is px_cond `valid pointer for tok_is_punct` after `p->t = p->t + 1`. A sound offset would not prove it, because it needs the token-stream invariant. No function was lost.
- Prototype B (unsound, ignore path_named in cell_remakable, i.e. the stale read of a named allocation no longer refuses): tuple (3777, 1379, 1171, 377, 4370, 6310). That is +7 translated, +7 reaching, +0 fully proved, +52 proved goals, +93 goals. A and B together: 4371 proved goals, otherwise the same as B. This is an upper bound only. B is unsound in general, though the grow-and-rehash cases happen to model correctly.

EVIDENCE AND COMMANDS (all in WSL, work dir ~/g2r4/x/sv_z/n2)
- Build: `cd ~/g2r4/x/sv_z/n2/t && taskset -c 0-5 nice -n 10 make -j6 cereal`. t is the clean copy of ~/cereal-s1.
- Corpus runs: `export BIN=... OUT=... PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=; flock ~/g2r4/r1/corpus.lock bash ~/g2r4/r6/s/corprun.sh`. Comparison: `python3 -P ~/g2r4/scripts/g4an.py ~/g2r4/out/le_t1 <dir> </dev/null`.
- Q1 instrumentation (t2, patch in diff/trace.patch plus instr.py): a global function name and a stderr line `TRACE <fn> <kind>` at the following points in prove_vc.c.
    - At the cell store: CSTORE_SELF_ADV is a pointer store whose value is the cell's own path allocation at a non-zero offset. CSTORE_SELF0 is a store of the cell's own path allocation at offset 0. CSTORE_OTHER and CSTORE_NONPTR are the other stores.
    - In cell_read: RD_REMAKE for a stale read that was remade, RD_REFUSE_stale_named, RD_REFUSE_stale_noslot.
  - Verdicts from the instrumented binary are identical to le_t1 (delta 0 on all six columns). Per-function stderr is in o_t2/*.err and the sorted unique lines are in trace.txt.
  - cls.py joins the trace to the verdicts, hist.py gives the reason histogram, st.py prints per-function status.
- Q1 source scan: scan.py (regex for `field++`, `++field`, `field += k`, `field = field + k`, with field types by name), output in scan.out. I classified the hits by hand. scanp.py finds assigned pointer parameters, output in scanp.out.

Q1 FUNCTION NAMES
- Cursor, translated, with not-proved goals (5):
    - pcexpr.c: key_ws, key_close, px_cond, px_unary.
    - ppexpr.c: advance.
  - Four of the five fail at a first read of an unconstrained pointer field: `*k->s` or `p->t->kind` on a field whose length is unknown. No offset tracking changes that, since there is no requires in the corpus.
  - The tok_is_punct goals in px_cond and px_unary fail the same way, and are not attributable to the advance.
  - key_close's goal 1256:9 is a read after the key_ws call, also not the advance.
- Cursor, refused for another reason (14):
    - pcexpr.c: px_primary (stale_named, two allocations, ptrdiff), px_binary (two allocations), key_val (pointer to non-integer).
    - json.c: ws (pointer comparison), parse_members (pointer comparison), parse_string (switch), parse_value (pointer local endp), word (ptrdiff).
    - parse.c: unroll_ws (pointer comparison), unroll_primary, unroll_term and unroll_expr (object outside the subset).
    - lex.c: s_take (addr), skip_blank (pointer comparison).
  - ws, unroll_ws and parse_members reach RD_REMAKE and then refuse on the pointer comparison. A cursor loop that tests against an end pointer needs pointer comparison first; that blocks more than the missing offset.
- Stale read refused, named (35): mk, once_of, htab_insert, map_put, tast_psym, fixset_file, phase_a_finish_dir, new_expansion, exp_of, options_snapshot, ev_binary, ev_unary, px_primary, fidx_put, cparm_dim_text, tail_dims, pragma_pack, inactive_use, sq_add, ev_function_obj, static_obj, snap_take, find_loops, st_init, split_args, diag_header_note, add_ref, index_check_graph, keys_del, tu_dirs, msg_add, diag_copy, printer_token, path_get, resolve_inactive. The last two also have a no-slot reason.
- Stale read refused, no length slot only (11): crec_stat_files, tir_drop, argv_expand, diag_merge_from, pass_free, index_visible, own_entry, tu_release, chunk_free, chain_dfs, path_normalize.
- Sole-reason refusals (15): mk, once_of, htab_insert, map_put, tast_psym, fixset_file, exp_of, options_snapshot, new_expansion, phase_a_finish_dir (named); path_get, resolve_inactive (named plus no-slot); index_visible, own_entry, chunk_free (no-slot). The full lists are in ~/g2r4/x/sv_z/n2/cls.py output.
- Prototype B newly translates 8 (file, function) rows, 7 distinct names: mk, once_of, htab_insert, map_put, tast_psym, fixset_file, phase_a_finish_dir, new_expansion. Full list: `python3 -P newt.py ~/g2r4/out/le_t1 o_pb </dev/null`.
- Typical named shape: grow-and-rehash (`ok = cs->mkey; cs->mkey = xcalloc(..); ... ok[k]`). A local alias names the old object across a store to the cell.

Q2 PROTOTYPES (all throwaway, in separate trees)
- A: t3, diff/pa.patch. The new `self_adv()` in prove_scan.c matches the structure `f = ptradd(load(f), k)`. ev_store returns without staling the cell, and loop_stores skips LS_STALE for it. The offset is not tracked, so it is unsound. It is an upper bound for any design that keeps the cell present.
- B: t4, diff/pb.patch (drops the path_named test in cell_remakable).
- A and B together: t5.
- Outputs: o_pa, o_pb, o_pab.
- A fully sound offset (a Slot per cell, path_load returning the offset term) was not built. A can only do at least as well as it, and A gained no functions.

Q3 DESIGNS
- D1, cell offset companion (option C narrowed).
    - What: a self-advance cell store writes an offset Slot of the G1a kind, keyed to the cell. The cell stays present. path_load returns V_PTR{path allocation, offset slot value} instead of zero64. Any other store stales the cell as today, and the offset resets at remake. The loop-head offset slot is LS_FRESH.
    - Cost: about 60-100 lines (inference).
    - Gain: measured at most +1 goal, which is unsound. This is the decide-against outcome.
- D2, pointer entry unification (my recommended direction). It is a derivation from cell_key, cell_read and the G1a offset slot, not measured.
    - What: one table of entries (holder kind: local, register, parameter or cell; static allocation; offset slot; present flag). An assigned parameter `s++` is an entry with its own allocation at offset 0. A path-initialised local `p = s->buf` binds to the cell's path allocation. A cursor store is an offset-slot write.
    - Subsumes: the "assigned pointer parameter" row (T8c), the "path-initialised pointer local" and "pointer cell" leftovers of the G1a row (Pointer locals beyond P1), and the cell cursor leftover of this row.
    - Enables but does not by itself deliver: same-allocation pointer comparison as an offset compare, which would address the "a pointer comparison" refusals (30 functions, 232 sole "comparison or pointer used as a value", all corpus-wide, not cursor-specific).
    - Does not subsume: the stale-named leftover, phi-merged pointers, NULL (G1b).
    - Measured volume (inferred that the increment is the cause, per function not verified): scanp.py found 65 functions that assign a pointer parameter. About 27 rows (about 25 functions) refuse with only "a comparison or pointer used as a value" or "a pointer comparison" (fnv1a64, name_hash, path_hash, puts_, only_parens, quote_string, eq_nocase, ws_ieq and similar). The T8c trigger (20 or more) therefore looks met; verify before acting. They are mostly NUL-terminated string loops, so they would translate but mostly not prove.
- D3, allocation versioning (stale-named). A remade cell gets a new static allocation per store site or epoch, and aliases keep the old one. This is the G2 tag-cell plan in docs/PROVE_POINTEE_PLAN.md plus an offset. It is the only design that addresses stale-named soundly. The measured ceiling is +7 translated and +52 goals (prototype B).

PARKED.md UPDATES I SUGGEST (not made; the Windows checkout was not touched)
- Cursor part: decided against as its own item, since the measured ceiling is +0 functions. Fold it into the "assigned pointer parameter" row as one corollary of D2.
- Stale-named part: new trigger "10 or more corpus functions refused only for this", and note the measured bound (7-8 functions, 15 sole-reason refusals).
- The assigned-parameter row's trigger looks met (inferred about 25 functions; recheck by prototype first).

NOT CHECKED
- The fuzzers (tests/fuzz_loop.py, tests/fuzz_alias.py) were not run, because the prototypes are throwaway and unsound.
- A sound D1 or D2 was not built.
- The assigned-parameter volume rests on a regex scan and the sole-refusal strings. I did not verify per function that the increment causes the refusal.
- The cursor source scan is regex-based: field types by name, hand classification, so it is not exhaustive. A cursor spelled another way, or in a function the trace never reached because the scan refused earlier, would be missed.
- Whether the +52 proved goals in prototype B are true was not checked. The prototype is unsound.
- Timing: not measured.
- The witness "with" lines differ between runs; I compared verdicts only (g4an tuple, and the stripped diff for A).

FILES THAT MATTER (all in ~/g2r4/x/sv_z/n2)
- Trees: t (clean build), t2 (instrumented), t3 (A), t4 (B), t5 (A plus B).
- Outputs: o_t2 (with .err), o_t2v, o_pa, o_pb, o_pab, trace.txt.
- Scripts: instr.py, cls.py, hist.py, scan.py, scanp.py, st.py, newt.py, corp_err.sh.
- Scan results: scan.out, scanp.out.
- Patches: diff/trace.patch, diff/pa.patch, diff/pb.patch.
- No processes are left running.
