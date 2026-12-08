---
status: done
---
# The suite as jobs (l1)

## 1. Problem

`tests/run.sh` runs most checks in the main shell, section after section; 13 `bg` call sites plus the golden shards
(`par_goldens`, `GOLDEN_JOBS` per call) run in the background, placed by hand. Under ASan (run
`2026-12-08-j1-serial-sections`, `GOLDEN_JOBS=2`, 652 s, load 60%) everything before section 13e is serial, and the main
shell (+651 s) ties with the longest job, eval_lazy (318 s, started +331 s). Serial sections over 30 s: 22c 152.5 s, 23
86.4, par_same 76.4, own-source parse 66.7, 17 -M 57.8, check goldens 54.1, lsp 47.8, differential 33.5.

A `bg` inside a `bg` job collides (shared `bg_dir`, a copied `bg_n`); and three pools stack with no common cap: the
suite's jobs, 22c's `xargs -P ${PROJ_JOBS:-4}` and eval_lazy's `xargs -P ${EVAL_LAZY_JOBS:-4}`.

## 2. Idea

Every check belongs to exactly one *job*, a shell function; the suite is an ordered table of jobs and one token pool that
runs them `SUITE_JOBS` at a time, in table order (decision 4). Inner lists that run their own pool today (22c's
scenarios, eval_lazy's groups) become rows, so one pool caps the suite's processes (decision 5).

## 3. Shape

- **Jobs.** Each numbered section, and each unnumbered block (error cases, the halt check, graph fuzz, layout, builtin
  table 15/15b, the `dash -n` and size guards), becomes `j_<name>`. Section 23 stays one job (86 s, under the longest
  row); `rep`, which its z3 block shares with its chains, stays inside it. Parse and check goldens become one serial job
  each. 13e's eval scripts stay one row each; lib_oracle and the `EVAL_SWEEP_SOLVE` block become one row each; each
  keeps its `command -v` test. Globals a section sets (`IP`, `RSPCC`, `DEPSCC`, `FIXITCC`) stay in its job; helpers
  used by more than one job are defined above the runner.
- **Table.** One line per row: name and command, longest first by hand. No per-row times exist yet (j1 and g2 even
  disagree on sv_all against asm_exec), so the first run is in table order as written and its job lines set the order.
  A loop adds one row per 22c scenario (`proj_test.py CEREAL <scenario>`, list in run.sh as today) and per eval_lazy
  group (`sh tests/eval_lazy.sh CEREAL <group>`, list from a new `eval_lazy.sh --groups` that prints `GROUPS_ALL`, so the
  two cannot drift; `GROUPS_ALL` moves above `C=${1:?...}` and `--groups` is tested as `$1` there). Per-scenario rows also end 22c's substring match (`*"ok $sc"*`: `ok renamecfg` passes a failing
  `rename`, `ok configs` a failing `config`).
- **Pool.** A FIFO with `SUITE_JOBS` tokens, one line each (`mkfifo`, `exec 3<>`). The runner sets `JD=$TMP`, `cd`s to
  `$ROOT`, and for each row reads a token and starts a background wrapper subshell. The wrapper runs the row in an inner
  subshell with its own `TMP` (`$JD/j<k>`), `pass`/`fail` (written to `$JD/r<k>` when the row ends) and output
  (`$JD/o<k>`); then, however the inner one ended (a killed row cannot leak the token), it prints the row's job line and
  writes the token back. `TMPDIR` is left alone: the fuzzers' kept cases and the
  layout check's kept file live there. A spike in WSL's dash ran 6 one-second rows on 3 tokens in 2 s, never more than 3
  at once (2026-12-08).
- **Output.** The job line, `job <name>: start <s> s, <s> s, <pass> passed, <fail> failed` (`0 passed, 1 failed, did
  not finish` with no `r<k>`), goes to stdout as each row ends, so a hung row is the one with no line; a row that failed
  prints its `o<k>` with it, so a killed run still names its failures. After the last row the runner waits, prints the
  other `o<k>` in table order, then sums the rows into the total; a row with no `r<k>`
  counts as one failure. `CEREAL_BG_TIMES` goes; `san.sh` filters
  `^job ` instead of `^bg `.
- **Signals.** The INT/TERM trap ignores further INT/TERM (`trap '' INT TERM`; without it `kill 0` re-enters the
  handler, checked in dash), kills the process group and exits 130; `$TMP` is removed on EXIT. The group includes a
  caller started in it (`san.sh`, gate.sh's stages). A run started with `&` by a non-interactive shell (gate.sh) has
SIGINT ignored from the start, which dash cannot trap and its rows inherit: there Ctrl-C does not stop the run (as
before l1); a TERM to run.sh takes the trap.
- **Guards.** After the last row, before summing the rows, the runner fails the run if any check ran in the main shell
  (its own `pass`/`fail` are not 0) or if a `j_*` function in the script is in no row (`sed` over `$ROOT/tests/run.sh`).

## 4. Expected

22c's 152.5 s and eval_lazy's 318 s are walls of 4-way pools, so total work is not yet known; eval_lazy alone took 202 s
serially under ASan (`eval_lazy.sh` header). The longest row then is likely sv_all or asm_exec (206 s and 190 s in j1's
`out.log`, 367 s and 399 s in g2); expect
300-400 s at 4 slots under ASan (inference). The pass count rises by 16 (17 eval_lazy rows for one check), to about
2716 ASan. Confirm with three runs through `run.ps1`: ASan and plain at `SUITE_JOBS` 4, ASan at 8, compared by wall,
pass count and peak memory sampled from `/proc/meminfo` every 5 s (`run.ps1`'s cap does not reach WSL processes:
`peak_commit_mb` 120 in j1). The same runs show whether the wall-clock checks (`timeout 5` and `timeout 60` in 23,
proj_test's 1.5 s deadline) hold under the load. `SUITE_JOBS` defaults to what they show; gate.sh sets it per stage and
its "12 busy threads" line is rewritten from the measured peak.

**Measured (2026-12-08, `e5cb8fe`, docs/runs.md `l1-plain-j4b`, `l1-san-j4`, `l1-san-j8`; Windows load 39-62% from
other sessions at the starts):**

| run | wall | passed, failed | peak memory over idle | WSL busy |
|---|---|---|---|---|
| plain, 4 | 125 s | 2718, 1 | 263 MB | 25% |
| ASan, 4 | 446 s (652 s serial, j1) | 2715, 1 | 1753 MB | 29% |
| ASan, 8 | 377 s | 2715, 1 | 2035 MB | 49% |

The ASan rows sum to about 1740 s, so 4 slots (bound 435 s) are nearly full; at 8 the chain groups ran 1.5x slower
(contention), buying 15%. The longest rows are eval_lazy's chain groups (143-212 s), then sv, check goldens, asm_exec,
par, own-source parse and 23 (81-95 s); the table follows that order. `SUITE_JOBS` defaults to 4; the gate passes 3 to
run.sh and 4 to san.sh (12 threads with verify's 4 and callgrind's 1). The one failure, `proj_test rename`, predates
l1: 22c's substring match hid it (`ok renamecfg` contains `ok rename`); its test pinned which of two equal blockers is named, fixed in `a6b9aa8`. The wall-clock checks (23's
`timeout 5`, proj_test's deadlines) held in all three runs.

## 5. Hazards

`tests/lsp_session.py` writes `tests/lsp/<dir>/` and ccdb checks that `tests/ccdb/src/ok.d` is absent; each runs in one
job only. Every other writer uses `mktemp`, `mkdtemp` or `$$`.

## 6. End-state fit

| Change | Location | Replaces | Deletes |
|---|---|---|---|
| jobs, table, pool, guards | `tests/run.sh` | top-level sections, `bg`/`join_bg`, `par_goldens`, 22c's `xargs -P` | `bg`, `join_bg`, `bg_dir`, `par_goldens`, `pg_shard`, `GOLDEN_JOBS`, `PROJ_JOBS`, `CEREAL_BG_TIMES` |
| callers | `bench/tools/gate.sh` (lines 2, 3 and 9: budget and comments; 16 and 18: set `SUITE_JOBS` for run and san), `bench/tools/san.sh` (`^bg `) | `GOLDEN_JOBS` | none |
| group list | `tests/eval_lazy.sh --groups` | none | none |

`EVAL_LAZY_JOBS` stays for `eval_lazy.sh` run alone. Dated plans and HISTORY that pass `GOLDEN_JOBS` stay as history.

## 7. Decisions (2026-12-08)

4. Scheduling: a token pool in table order, longest row first by hand. Rejected: static lanes from per-row weights
   (weights go stale, a slow row stalls its lane); a table re-sorted from the last run's times (order follows machine
   state, the times file lives outside the repo).
5. Inner pools: their items become rows. Rejected: keeping their own `xargs -P` with knobs set from `SUITE_JOBS` (the
   pools still stack, so the cap is a product of knobs).
