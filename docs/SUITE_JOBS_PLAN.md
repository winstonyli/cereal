---
status: active
---
# The suite as jobs: plan (l1)

Spec: `docs/SUITE_JOBS_DESIGN.md` (decisions 4 and 5, 2026-12-08). Executed inline; one review of the branch at the end.

## Global constraints

- `tests/run.sh` stays POSIX sh: `dash -n` passes (the suite checks it), no `local`, no arrays.
- Every check keeps its message and its count; only eval_lazy changes count (one check becomes 17 rows, +16).
- Heredoc bodies and their terminators stay at column 0, so job bodies are not re-indented (z3 wrappers, the
  compile database, the self-prove table). A job is `j_<name>() {` above an unchanged section and `}` below it.
- Runs over a minute go through `run.ps1` (`-Detach`, a watcher); the suite runs in WSL.

## Tasks

### T1 `eval_lazy.sh --groups`

- `GROUPS_ALL=...` moves above `C=${1:?cereal binary}`; then `if [ "${1:-}" = --groups ]; then echo $GROUPS_ALL; exit 0; fi`.
- Check: `sh tests/eval_lazy.sh --groups` prints the 17 groups; `sh tests/eval_lazy.sh ./cereal downcast` still runs one group.

### T2 jobs, table, pool, guards (`tests/run.sh`)

- Delete `bg`, `join_bg`, `bg_dir`, `bg_n`, `bg_t0`, `par_goldens`, `pg_shard`, the `CEREAL_BG_TIMES` block, 22c's
  `xargs -P`, and the top-level `trap`.
- Add `goldens FUNC` (serial: `FUNC NAME` and `FUNC NAME --cells -fparallel-chunk=1 -fparallel-threads=2` over `*.c`
  in the current directory) beside `run_check`; parse and check goldens call it.
- Wrap each section as `j_<name>`: diff (1-2), errcases, lint, query, par (5), jobs (-j), graph, graph_fuzz, halt, lsp,
  parse_goldens, parse_self, check_goldens, layout, summary (12), options (13), rsp (13b), tast (13c), cfg (13d),
  symidx (14), sv (`sv_all`), ccdb, deps (17), builtin (15, 15b), bom (18), fix_edits (19), fixit_cols (20),
  fix_cases (21), index (22), stale (22b), selftest (23 with chains and the z3 block; `rep` inside), posix (`dash -n`),
  size (prove size guard), pc (24).
- One-command rows (each keeps its own `command -v` test inside a small `j_`): fuzz_gcc, fuzz_par, fuzz_cells,
  eval_sweep, eval_link, eval_state, eval_lazy GROUP, lib_oracle, solve (the `EVAL_SWEEP_SOLVE` block), asm_exec,
  eval, proj SCENARIO (`run_check "proj_test $sc" python3 -P "$ROOT/tests/proj_test.py" "$CEREAL" "$sc"`: the exit
  status, not a substring).
- Pool (spec 3 "Pool"): `SUITE_JOBS` tokens (default 4 until T4) in a FIFO on fd 3; `row NAME CMD...` reads a token
  and starts a wrapper; the inner subshell `cd`s to `$ROOT`, closes fd 3, sets `TMP=$JD/j<k>`, `pass=0 fail=0`, runs
  `CMD` with output to `$JD/o<k>`, writes `$JD/r<k>`; the wrapper prints the job line and writes the token back.
- The table is the `row` calls in order, longest first by the j1/g2 times; loops add the scenario and group rows.
- After `wait`: every `o<k>` in table order, then the guards (main-shell counts 0; every `j_*` defined in the file
  appears as a `row`), then the sum and `N passed, M failed`.
- Signals: `trap 'rm -rf "$JD"' EXIT`; `trap 'trap "" INT TERM; kill 0; exit 130' INT TERM`.
- Checks: `dash -n tests/run.sh`; in WSL, the plain suite at `SUITE_JOBS=4` passes with the expected count (g2's 2703
  + 16 = 2719, less any checks a missing tool skips); a deliberately failing row (a `bad` injected by env in a scratch
  copy) shows as `1 failed` with its FAIL line; a row killed mid-run gives `did not finish` and one failure; Ctrl-C
  (SIGINT to the script) leaves no `cereal`/`python3` children and no `$TMP` dir.

### T3 callers

- `bench/tools/gate.sh`: lines 2-3 and 9 (budget and the inner-loop comment) and 16/18 pass `SUITE_JOBS` (value from
  T4) instead of `GOLDEN_JOBS`; `bench/tools/san.sh`: `^bg ` becomes `^job `.

### T4 measure and set the default

- Three runs through `run.ps1` (spec 4): ASan and plain at `SUITE_JOBS=4`, ASan at 8; wall, pass count, peak memory
  from `/proc/meminfo` every 5 s. Rows in `docs/runs.md`; the table order is re-sorted from the first run's job lines.
- `SUITE_JOBS` default and gate.sh's values from the result; gate.sh's thread budget line rewritten from the peak.

### T5 docs

- Spec and plan `status: done`; LSP/HISTORY untouched (dated); `docs/runs.md` rows written by the wrapper plus the
  finding as prose in the spec's section 4.

## End-state fit

| Change | Location | Replaces | Deletes |
|---|---|---|---|
| jobs, table, pool, guards | `tests/run.sh` | top-level sections, `bg`/`join_bg`, `par_goldens`, 22c's `xargs -P` | `bg`, `join_bg`, `bg_dir`, `par_goldens`, `pg_shard`, `GOLDEN_JOBS`, `PROJ_JOBS`, `CEREAL_BG_TIMES` |
| group list | `tests/eval_lazy.sh --groups` | the copy that would be in run.sh | none |
| callers | `bench/tools/gate.sh`, `bench/tools/san.sh` | `GOLDEN_JOBS`, `^bg ` | none |

## Review focus

1. A row that `cd`s and never returns, or that relies on a global another section set (`IP`, `RSPCC`, `DEPSCC`,
   `FIXITCC`, `PATH` from the z3 block): each must be set inside its own job.
2. Two rows writing the same path: `tests/lsp/<dir>/` (lsp only), `tests/ccdb/src/ok.d` (ccdb only), `CCDB_UPDATE` /
   `DEPS_UPDATE` golden writes (one job each).
3. A token that never returns: a wrapper whose inner subshell is killed must still write it.
4. Output: a hung row has no job line; a row with no `r<k>` counts one failure.
5. Ctrl-C: no orphans, no leftover `$TMP`.
