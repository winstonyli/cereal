<!-- agent report, e6 chk, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/e at the time -->

CHECK of e6: the headline numbers hold. I found one wrong claim about the obligation B omits, one overstated coverage figure, and one unconsidered cheaper design.

CONFIRMED (re-run or re-read, measured)
- g4an.py on out_a gives delta (0,0,0,0,0,0) against out_c, so the tag changes no verdict. out_b gives (3777,1672,1440,448,6818,9534), delta (0,+95,+82,+22,+433,+673), nothing lost.
- an.py re-run: 171 functions have [mem] anywhere in their reason list, 99 have it as the only reason, 137 have it first, 176 have any pointer-result refusal. Of the 171, 94 translate in B and 77 still refuse. The still-refused first reasons match the report (16/13/12/12/...).
- The 95th newly translated function is `asm_operand`. It exists in casm.c (refused, mem in the baseline) and in cgx86.c (translates). The name dedup explains the 95 versus 94.
- Patch (patch.py, prove_call.c:102): it only touches the `!vd && is_ptr && ral<0` refusal, matched by callee name. With E6_DROP unset it only retags the text. Probe t1.c: the unset build refuses every memset/memcpy case with "[mem]".
- The corpus has 408 memset, 180+1 memcpy and 22 memmove call sites in total. Only 1 has its result used (eval_run.c:262, `return memcpy(xmalloc..)`). The other grep hits are inside string literals. The body-scan figures (395; 94 + 300 + 1) re-run identically.
- prove_split.c is 341 lines, and sp_stmt, sp_copy, sp_stores and sp_leaves exist as described. PARKED row at line 341 says 92 functions, 88 of them calling mem*, 71 with sizeof. The report's 99 and 94 are consistent after name collapse.
- No stray processes from my side.

WRONG OR OVERSTATED
1. "B omits the write-bounds obligation" is only true for non-record destinations.
   - The call path emits an element-validity goal for each struct-pointer argument (prove_call.c:166-173, "valid pointer for memset"). out_b contains 34 proved and 4 unproved such goals. For `memset(p,0,sizeof *p)` and `memcpy(p,q,sizeof *p)` (probe f1, f4) the dst and the memcpy src each already get a goal. For a one-element record that is the whole sizeof obligation.
   - For a buffer, B emits no goal at all. Probe f7 `memcpy(buf,"abcdef",100)` gives 0 goals; f6 `memset(buf,0,n)` gives none for the write; g3 `memset(z,0,8)` gives none.
   - So B is not merely "missing goals": a function with an out-of-bounds buffer fill can read as fully proved. That makes B's "+22 fully proved" unsound for the byte-count sites, not only imprecise. The report's "only adds goals, so can't remove translations" is true for translation counts. It understates the false-"proved" risk.
2. Coverage ceiling "about 70 of the 94 are sizeof-object" is not supported.
   - The regex lumps in array-field and scalar fills, and count*sizeof forms such as `memset(s->tag, 0, s->cap * sizeof *s->tag)` and `memset(&s->en,0,sizeof s->en)`.
   - I extracted the call sites from the 94 functions (110 sites, not 108). Whole-object forms `mem*(X, 0|src, sizeof X|*X)` number only 56, and 49 for memset-by-name. Which of these are records and which are scalar or array objects is unchecked (needs types).
   - A record-only rewrite plausibly covers about half the 94, not 70 (inferred). Re-count by TypeId in the front end before sizing the work.
3. Minor: the report says the havoc is "inferred, not tested". I tested it. In t2.c, g1 (a value read before the memset), g2 (`*r=3; memset(p..); return *r`) and g3 (`*r=3; memset(z,0,8)`) all report the post-call read as unproved (sat). So aliasing through the havoc is conservative on these (measured, small sample).

MISSING
- A cheaper, more unified design was not considered or rejected: keep B in prove_call.c, but make it sound in three ways.
  - Refuse a used result. The used-result site can be seen at the call node (`vd` is decided there).
  - Require each of the dst and src arguments to be either a record pointer (the existing validity goal already applies) or a plain object or array with an added size goal (`n <= $len*elem`).
  - Otherwise stay refused.
  This is roughly 15-30 lines, covers the byte-count forms (34 sites) that the rewrite leaves out, and needs no new split. Its cost is that facts are lost: a zero fill gives fresh values, not 0. The record rewrite recovers those facts (reads after `memset(&t,0,..)` equal 0).
  - The two designs are not exclusive. The unified one is the havoc plus size goal. The rewrite is a precision refinement for record shapes that would later delete the record case from the havoc path.
  - The report's rule "do not add a contract-free libc special case in prove_call.c" rests on the missing-bounds claim, which is only half true (item 1). The comparison should be restated. I did not measure how many of the 94 survive the "record pointer or sized object" requirement. This is a cheap follow-up: restrict E6_DROP to a record-pointer first argument and re-run the corpus (about 95 s).
- Unstated soundness risks of the rewrite sketch:
  - `memset(&s->en,0,sizeof s->en)` and `memcpy(to->mode_name, from->mode_name, sizeof to->mode_name)` target a sub-object or array field, so the rewrite must match on the cast-stripped pointee type, not the base object.
  - `memset(p,0,sizeof *q)` with a different `q` type must stay refused.
  - A union record, or a record with padding that is later read as bytes, makes the zero or copy only partial.
  - memcpy overlap UB for `d == s` or partial overlap. A memcpy of a record onto itself is harmless, but the struct-assignment model assumes exact overlap or none.
  - The sketch lists some of these (unions, padding, overlap) but not the sub-object and mismatched-sizeof cases.
- The size estimate (60-90 lines) is unverified. It is not read against sp_stmt's actual call-statement handling or the pointer-leaf NULL-store rule.

RECOMMENDATION DELTA
Unpark the row (the trigger of 20 or more is met: 99 functions with only this refusal, 94 translate). Prefer, or at least price against the rewrite, the sound havoc plus size goal in prove_call.c. The zero and copy facts can come later via the split rewrite.

Files: scratch in ~/g2r4/x/e/chk_e6 (t1.c, t2.c, s.py, sites.txt). The throwaway tree is ~/g2r4/x/e/e6/tree (unchanged).