<!-- agent report, e7 chk, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/e at the time -->

HEADLINE: The e7 report mostly holds. Every load-bearing number I re-derived matched, with two errors and a misleading timing framing. The recommendation (e1) is sound, but it misses a safety hazard and a simpler variant. Scratch: ~/g2r4/x/e/chk_e7/st.txt (stat listing; no other work files). I changed nothing in the memo dir, ran no corpus, and left no processes.

CONFIRMED (measured by me against the live dir and the teammate's outputs)
- Code claims (read prove_memo.c/.h in the Windows checkout):
  - Key is solver id plus the whole query; the file is `hash64` as 16 hex.
  - `unsat` is never written to disk, and an `unsat` read back is a miss.
  - `pm_get` compares the key byte for byte, so a collision costs a miss, never a wrong answer.
  - The mem tier is a mutex-guarded table that is never freed.
  - `pm_put` runs `mkdirs`, then `mkstemp`, then `rename`. The path /home/winstonyli/.cache/cereal/prove-memo gives 6 `mkdir` calls per put.
  - z3 is not named in the key. The solver id carries only its dev, inode, size and mtime.
  - z3 is 4.13.3, with the binary dated Oct 22.
- Dir stats:
  - 34291 entries; all names are 16 hex, no temp files, only `.` and `..` as dot entries.
  - du 159M; apparent size 58M (60,634,413 B).
  - Size p50 833, p90 2218, p99 20295, max 433057.
  - Mtime age in days: min 4.26, p10 6.57, p50 7.57, p90 7.67, max 11.94.
  - Cohorts by whole day: day 6 has 15202 entries, day 7 has 16977, day 8 has 1459, day 11 has 270. Days 4, 5 and 9 hold 152, 204 and 27.
  - `/` is mounted `relatime`.
- Hit rate: 2614 entries in `memo_cold`. The intersection of its names with the default dir is 227 (0.66% of 34291). By cohort that is 35 in day 6, 9 in day 7, 174 in day 8 and 9 in day 11. This matches the teammate's split exactly.
- `memo_cold`: 4.0M apparent, 11M du, 1 `unknown` entry.
- Tuples: `g4an` of outA, outB and outC against the baseline `out_c` shows no lost fully proved, no missing and no newly translated.
- Wall times in the teammate's files: timeC 84, timeB 38, timeA 38, timeA2 18.
- Cost per scan, `mkstemp` and miss: not rerun (inferred plausible).

WRONG OR OVERSTATED
1. "183 of the cold run's entries exist in the default dir": the intersection is 227 now. That agrees with the 227 hits, so 183 is a stale or miscounted figure. Both runs ask the same queries, so the two numbers should be equal.
2. "11516 entries have atime later than mtime": this cannot be reproduced.
   - Now all 34291 atimes sit in one 11 s window (1797636202 to 1797636213, about 7 minutes before my check).
   - Something read the whole dir recently. It may be the teammate's copy or another session; I did not do it.
   - This shows two things. Any full-dir read, such as a copy or backup, resets relatime atimes, so atime is useless for LRU. An explicit mtime touch is the right mechanism, which supports e1.
   - It also means "nothing run on the live dir" is not strictly true if the teammate's copy read it. A read only moves atime, so it is harmless.
3. Timing framing:
   - Per the run scripts, A (the warm copy of the real dir, 227 hits) took 38 s, the same as B (cold, 38 s).
   - The 18 s run, A2, was a second pass over `memo_copy` after A had already written all 2614 entries into it.
   - So the existing 159 MB dir buys about 0 s today. The 18 s is a ceiling reached only when the entries match exactly.
   - The report's "38 s versus 18 s" rejection of dropping the disk tier is valid for the matching case. But the 99.3% of dead entries contributes nothing, which strengthens the case for eviction.
   - A2 also ran after C, so there is a load confound; nothing was repeated (inferred).
4. "99.3% dead because of prover edits" is inferred, not measured. The dir is shared by many sessions and branches (the x/e*, d1 and r* trees), so "dead for HEAD" is not "dead for everyone". The cap must therefore be justified by size and not by deadness.

MISSING
- Safety hazard, not mentioned: `CEREAL_PROVE_MEMO` can point at any user-chosen directory, and `tests/run.sh` does this for its own dir. A sweep that unlinks the oldest files in it must delete only names matching `^[0-9a-f]{16}$` or `^[0-9a-f]{16}\.[A-Za-z0-9]{6}$`, and must skip `.sweep`. Otherwise `CEREAL_PROVE_MEMO=$HOME` could eat the user's files. The test should include a foreign file.
- A simpler variant than e1: a pure age sweep, which is the report's e4 plus touch-on-hit.
  - Under the daily stamp, unlink entries whose mtime is older than N days, and keep the touch.
  - It needs no sort, no `st_blocks` accounting and no cap or 75% constants. Roughly 15 lines against 50.
  - Size is bounded by rate times TTL: the measured ~23 MB/day (159 MB over ~7 days) gives about 70 MB at 3 days. The teammate rejected it because "the trigger is size", but a TTL bounds size indirectly. A cap overshoots by up to a day of puts (about 23 MB) anyway.
  - Worth offering as a Decide option next to e1.
- Touch is only on a disk hit. Entries served from the in-process mem tier are not touched again, which is fine, but it means a long-lived process's use is invisible.
- Soundness: eviction cannot change answers, since the key is verified byte for byte and a miss only costs time. Concurrent unlink during a read is safe because rename is atomic and an open fd survives. The report states this partly, and I confirm it. The new `utimensat` must be applied only after the key check passes, not on a collision or an `unsat` read.
- A kill between `mkstemp` and `rename` leaves `<hash>.XXXXXX`. None exist now, but the sweep's temp cleanup (older than 1 h) must handle them. The report does include this.
- The windows `PM_POSIX` off path has no disk tier at all, so the sweep must be inside `#ifdef PM_POSIX`.

Deviations: none. I ran no git and no make, and I did not run the corpus.