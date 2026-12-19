<!-- agent report, e7 rep, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/e at the time -->

HEADLINE: Recommend e1 below: a size cap enforced by an oldest-first sweep, plus touch-on-hit. It is about 50 lines of C in `prove_memo.c`, runs once a day (stamp file), and keeps the dir under 64 MiB on disk. Subdirectory-by-z3-and-rlimit would not have helped: z3 has been 4.13.3 throughout, and 99.3% of the dir is dead anyway because of query-text churn from prover edits. Dropping the disk tier is also wrong: a fully warm disk tier took the corpus from 38 s to 18 s. No checkout edits, nothing run on or deleted from `~/.cache/cereal/prove-memo` (read-only stats only). Work dir is ~/g2r4/x/e7 (38 MB; scripts, `stat.txt`, `outA`/`outB`/`outC`); I deleted my 160 MB copy of the memo, and no processes are left.

## 1. The code (read in full; 186 + 30 lines, `src/c/prove_memo.[ch]`, used from `prove_smt.c:410,602-622` and `prove_run.c:705`)
- Key (measured by reading): `<solver id>\n<whole query text>`.
  - Solver id = `pm_solver_id`: the command string, the resolved path, and dev, inode, size and mtime of the z3 binary.
  - The query text starts with `(set-option :rlimit N)`, so the rlimit is inside the key. The z3 version is not named anywhere; an upgrade shows up only as a changed binary inode or mtime, which changes every key.
- File: `<dir>/<hash64(key) as 16 hex>`, holding key, NUL, then `unknown`, or `sat\n<model>`.
  - `unsat` is never written to disk, and an `unsat` read back is treated as a miss.
  - `pm_get` checks the stored key byte for byte, so a hash collision costs a miss, never a wrong answer.
- Run tier: an in-memory open-addressed table behind one mutex. It holds every answer, `unsat` included, and is never freed.
- Disk write: `pm_put` does `mkdirs(dir)` (about 6 `mkdir` calls every put), then `mkstemp` in the same dir, write, `rename`. It cleans up the temp file on failure, but a kill between `mkstemp` and `rename` leaves a `<hash>.XXXXXX` file. None exist now (0 of 34291).
- Disk read: `read_file` per miss of the run tier. There is no touch, no size accounting, and no eviction.
- Env: `CEREAL_PROVE_MEMO` (empty means memo off, both tiers), else `$XDG_CACHE_HOME/cereal/prove-memo`, else `~/.cache/cereal/prove-memo`. `tests/run.sh:41` turns it off; line ~1204 gives the run-tier test its own dir.

## 2. Measurements (all measured unless marked inferred)
- Default dir: 34291 entries, all 16-hex names, 159 MB per `du`, 60.6 MB apparent (58 MiB). ext4 rounds each ~1.77 KB file up to a 4 KB block, so disk is 2.7x apparent. Sizes: p50 833 B, p90 2218 B, p99 20295 B, max 433057 B.
- Age by mtime, in days: min 4.3, p10 6.6, p50 7.6, p90 7.7, max 11.9. The population is two cohorts of about 15-17k entries each at 6 and 7 days old, plus 1459 at 8 days and 270 at 11 days. At about 2.6k entries per prover version (see the next section), 34k entries is roughly 13 prover versions' worth in 7 days.
- atime: `/` in WSL is ext4 `relatime`, so atime is recorded but at most once a day per file. 11516 entries have atime later than mtime by more than 1 s. `/mnt/c` is `noatime`, so atime cannot be relied on in general (inferred: other platforms and mounts are likewise unreliable). An explicit `utimensat` on hit does not depend on mount options.
- Hit rate of HEAD's corpus run (`~/cereal-s1/cereal`, 204 files, on a copy of the dir with all atimes reset to epoch):
  - Warm copy: 227 of 34291 existing entries were read, 0.66%, so 99.3% of the dir was dead for HEAD. The run also wrote 2387 new entries.
  - Cold empty dir: 2614 entries written, 11 MB on disk. 2613 are `sat` and 1 is `unknown`.
  - 183 of the cold run's entries (names) exist in the default dir.
  - Corpus tuple identical to the baseline `out_c` in all three runs: (3777,1577,1358,426,6385,8861).
- Which entries get hit: of the 227 hits, 174 sit in the 8-day cohort (174 of 1459, 11.9%), 9 in the 11-day cohort (3.3%), 35 of 15202 in the 6-day cohort (0.2%), and 9 of 16977 in the 7-day cohort (0.05%). The entries that stay useful are the old ones that unchanged code keeps asking for. Eviction by write age alone would drop exactly those, so touch-on-hit matters.
- Wall time (corpus, 6 threads, one run each on a shared machine, so noise is unquantified):
  - Memo off (run tier off too): 84 s.
  - Cold disk tier (run tier on): 38 s.
  - Warm disk tier (2614 hits): 18 s.
  - So the run tier is worth about 2.2x and a fully matching disk tier another 2.1x, which rules out dropping the disk tier. Query churn means most of the dir never matches (inferred: the churn comes from prover or translation edits, since z3 never changed).
- Costs (measured, 36.7k-entry dir, warm cache): a full scan with a `stat` per entry takes 0.23-0.31 s (about 7 µs per entry). A `mkstemp` + write + `rename` takes about 100 µs. A miss is one failed `open`.

## 3. Options
Searched: tried removing the disk tier (rejected above), removing the key's solver-id part (it is what makes a z3 upgrade safe), removing the stamp (every process would scan at 0.3 s), and removing the hash-named file layout.

- e1 **Size cap, sweep once a day, touch on hit** (recommended):
  - In `pm_get`, on a valid hit, call `utimensat(path, NULL)`. This is one syscall, and a hit already costs an open and a read.
  - Add `pm_sweep(dir, cap)`, called from `pm_put` (or `ps_memo`) when `dir/.sweep` has an mtime older than 24 h. The sweep touches the stamp first, so concurrent processes skip it.
  - The sweep reads the dir, takes `st_blocks*512` and mtime per file, and deletes `<hash>.XXXXXX` temps older than 1 h. If the total is over the cap (64 MiB on disk), it sorts by mtime and unlinks oldest-first down to 75% of the cap.
  - Size: about 50 lines of C (`prove_memo.c` goes from 186 to about 236, the header gains one declaration), plus a test of about 30 lines that makes entries with set mtimes, sweeps with a small cap, and checks the oldest are gone and a touched one survives. `pm_sweep(dir, cap)` is exposed so the test can pass a tiny cap.
  - Cost: 0.3 s once a day for a 36k-entry dir. Per put, a stat of the stamp (inferred negligible). Per hit, one `utimensat`.
  - It deletes: the PARKED row, and "Entries are never evicted" in `PROVE_OBLIGATIONS_DESIGN.md` section 5 (line 67).
  - Failure modes: two sweepers both unlink the same file, and the second gets ENOENT, which is ignored. A reader that has the file open keeps reading it after the unlink. A put after the sweep just renames in. A crash mid-sweep leaves a partly pruned dir with every file still independent. Touching a file that was just deleted fails harmlessly. A sweeping process that is killed has already touched the stamp, so the next sweep waits a day; that is harmless because the cap overshoots by at most a day's puts.
  - Pro: one mechanism covers every cause of dead entries (z3 upgrade, prover edit, rlimit change). Con: two syscall additions to the hot path and a stamp file.
- e2 **Subdirectory per solver id and rlimit**:
  - A change drops the whole old dir.
  - Con: it fixes the case that did not happen. z3 is unchanged and the churn is query text. The rlimit is inside the query, so the subdirectory would have to parse it out of the text, or a constant would have to be hoisted.
  - Con: keying on the cereal binary instead would cold-start the memo on every rebuild, losing the 227 hits and the warm 18 s case.
  - Not recommended. It would still need a size cap for the churn.
- e3 **Cap by FIFO (e1 without touch)**: saves 3 lines. Con: evicts the 8-day-old cohort that holds the hits (see section 2), so it is rejected.
- e4 **Age-only TTL sweep (for example 14 days), no cap**: a trigger-by-age variant of e1. Con: growth is about 2.6k entries per prover version, so a busy week still passes 100 MB; the stated trigger is size. It can be added to e1 as a second deletion rule if wanted.
- e5 **Single append-only file with compaction**:
  - Pro: it would cut disk about 2.7x (no 4 KB rounding) and use one inode.
  - Con: every process would need an index (the file is 60 MB, so reading it all at start is heavy), tear detection by checksum, and concurrent append and compaction locking. About 150 or more lines, and a new failure surface.
  - Not recommended. If the rounding waste matters, count `st_blocks` in e1 and shrink the cap instead.
- e6 **Drop the disk tier**: rejected on the 38 s versus 18 s measurement. It would delete about 60 lines.
- Novel versus prior art: e1's stamp-gated sweep, rather than a counter updated on each put, uses this problem's one-writer-per-process, rare-hit structure. Prior art, for comparison:
  - ccache keeps 16 hex subdirs, a per-subdir cap, mtime-ordered cleanup when a subdir fills, and touches files on hit. e1 is the same idea without the shards, since 36k files in one ext4 dir scanned in 0.3 s.
  - sccache uses an in-memory LRU with a size total built by scanning at start. That needs a long-lived process, which this is not.

## 4. Caveats
- Single corpus runs, on a shared machine. I did not check CPU load or who else was running, and the 38/18/84 s numbers have no repeat to give a spread. The direction is large, but treat the ratios as indicative.
- The 64 MiB cap is a proposal (about 6 prover versions of 11 MB each). Whether that is the right size is a judgement, not a measurement.
- The 8-day-cohort hit concentration is one warm run against one dir state (inferred it generalises).
- Tuple unchanged in all runs, so the memo is not affecting results (measured).

Deviations: none from the brief. I did not run git or make, and I did not touch the checkout or the shared dir. My first launch attempts had shell-quoting errors; one stray `pkill` killed only my own shell, and no corpus run was affected.