# Roadmap: toolchain parity

Written 2026-10-08 after surveys of the LSP, the driver and C11 coverage.
Goal: macro tooling stays the unique selling point, and cereal reaches rough
parity with other C toolchains where it counts (editor, build integration,
compile commands). Numbers marked "est." are survey estimates, not
measurements. The gcc-13 parity work is at a plateau (STATUS.md).

## Where it stands
- Refreshed 2026-10-17; the numbers and the gate are in [STATUS.md](STATUS.md). The tracks below keep
  their original text as history; DONE marks what has landed.
- Language coverage (C89 to C23, GNU C, the preprocessor extras): [C_STANDARD.md](C_STANDARD.md), a
  probe-by-probe matrix from `tools/c_survey.py`; its gaps are rows of PARKED.md.
- Driver: `-E`, `-fsyntax-only`/`check`, `parse`, `lint`, `index`, `query`, `fix`, `lsp`, `index-summary`.
  `check --compile-commands`, `@file`, the `-M` family and `-imacros` work (A4). No `-c`/`-S`; `run`,
  `--dump-asm` and `--emit-obj` are the experimental evaluator and back end (Track D).
- `-std=` accepts c99, c11, c17, c23 and the gnu forms (A3, C23_PLAN.md). Unknown options are an
  allowlist (A2), not a wildcard.
- LSP: macros and C names, with a project index over compile_commands (B1 to B5), code actions (C4) and
  the configuration design S1 to S4 (presence conditions, precondition lists, config-header edits;
  CONFIG_DESIGN.md).
- Open from the tracks (PARKED.md): A5 (SARIF output), C5 (baseline file for CI), C6 (macro to inline/enum/const
  suggestions) and the gcc-style "in definition of macro" notes (C_DESIGN section 10), and Track D.

## Track A: command line usable on real build lines
Scope, stated precisely: cereal as a **checker driven by compile_commands or
a build line**, not a compiler replacement. It produces no objects for a build (`--emit-obj` is the experimental Track D back end), so a
build that needs `.o` files still needs gcc. `-c`/`-S` mean "check only".

A1. `__VA_OPT__` (DONE, Round 176; was est. half a day). gcc-13: available in gnu modes, a
    pedwarn "not available until C2X" under `-pedantic` in strict ISO modes
    (probed with `-std=c99` and `-std=c11`). Do first: it breaks `-E` output
    today, independent of `-std`. Check `#__VA_OPT__` against gcc-13 before
    implementing it.
A2. Shared flag handling (DONE, Round 177; was est. 2 days). Hoist the LSP `takes_value`/skip
    logic into driver.c as one function used by the CLI and `config.c`.
    Policy, from the review below:
    - An explicit **allowlist** of ignored flags, not a wildcard. Benign:
      `-c -S -pipe -g* -fPIC -fPIE -ffunction-sections -fdata-sections
      -fno-omit-frame-pointer -fstack-protector* -fvisibility=* -pthread
      -shared -static -rdynamic -pie -no-pie -Wl,* -Wa,* -l* -L*
      -march=* -mtune=*`. Value-taking: `-MF -MT -MQ -Xclang
      -Xpreprocessor -Xlinker -Xassembler -arch -target -idirafter -imacros
      -iprefix -iwithprefix -T -u -z -aux-info -dumpdir -dumpbase`.
    - Flags that **change front-end meaning** are never silently ignored:
      `-ffreestanding -fno-builtin -fsigned-char -funsigned-char -fwrapv
      -fno-common -fpack-struct -fms-extensions -fshort-wchar -m32/-m64`.
      Each is either implemented (`-m32`/`-m64` pick the target preset;
      `-fsigned-char` etc. change `char`) or reported once as "ignored: may
      change diagnostics" on stderr, with a count in the exit summary. Which
      are implemented is decided per flag by probing gcc-13.
    - `-x c` accepted, `-x c-header` and `-x c++` rejected with a clear
      message. `-isysroot`/`--sysroot` change include search. Unknown flags
      that are not on any list stay "unknown option".
    - `-MD -MMD -MP -MF -MT -MQ` consume their arguments. Writing the
      dependency file is track A4 (DONE, Round 208: they now write it).
A3. (DONE, Round 178; was est. 1 to 2 days) `-std=c11 c1x gnu11 gnu1x c17 c18 gnu17 gnu18 iso9899:2011 iso9899:2017
    iso9899:2018` (est. 1 to 2 days).
    - New `Options.std_year` (99, 11, 17) beside the existing gnu flag.
    - `__STDC_VERSION__` 201112L or 201710L. Diff `gcc-13 -dM -E` across all
      std values to find every predefined macro that differs, not only this
      one (`__STRICT_ANSI__`, `linux`/`unix`, others).
    - Strict modes (`c11`, `c17`) mirror what `c99` does today: no GNU
      extensions, trigraphs on, `u8`/`u`/`U` on (C11 has them), `::` not a
      token.
    - Pedantic text: `cped11` (check.c) currently warns "ISO C99 does not
      support X" for C11 features. Under C11 it must stay silent, and the
      remaining pedwarns need the right edition in their text. Probe every
      message against gcc-13 per std; do not assume.
    - `c2x`/`gnu2x`/`c23` were fatal until the C23 slices (C23_PLAN.md);
      they are accepted now. The LSP's `-std` hack (map unknown to gnu99)
      is deleted once A3 lands.
    - Effect on the parity gate: many gcc.dg tests use `-std=c11`/`gnu11`
      and are skipped today. Supporting them adds files to the "run" count,
      so parity will drop at first. That is test-suite growth, to be read as
      new work, not a regression. Report the old and new counts together.
A4. (Design: A4_DESIGN.md.) Response files `@file`, `-M*` output (`query
    deps` is the macro dependency closure, not file dependencies; est. 1
    week for the full -M family) and
    `cereal check --compile-commands DB [FILES]` that replays entries, with
    a non-zero exit when any file has errors (est. 3 days).
    Slice 1, the replay (with per-TU working directory, option errors as
    counted messages, default `-std=gnu17`), is DONE, Round 204. Slice 2
    (`@file` response files, on the command line and in entries) is DONE,
    Round 206. Slice 3 (`-M` family) is DONE, Round 208; Round 209 added `-imacros` and the `missing-*` verify tests; Round 210 made `-include`/`-imacros` files ordinary (their warnings show, `<command-line>` positions as gcc) and let par.py run `-imacros ${srcdir}/...` tests (A4 is complete except the gaps listed in A4_DESIGN.md slice 3).
A5. SARIF output (`--format=sarif`) next to the existing JSON. OPEN (no code; only mentioned in A4_DESIGN and C_DESIGN). Parked: PARKED.md.

Verification for A: goldens for each std and each flag class; a harness
that runs the flag allowlist through gcc-13 `-fsyntax-only` and cereal and
compares exit code and diagnostics; the five-header `-E` probe against
`gcc -E -std=gnu11`; replay of libuv and zstd compile commands; `verify.sh`
extended with c11/gnu11/c17 runs.

## Track B: language server for ordinary C
Survey result: feasible, the planned P6 milestone in PARSER.md. The server
does not parse or check today. The checker resolves every identifier and
type but discards the result at the end of each unit.

B1. (DONE, Round 186; was est. 150 to 250 lines.) Parse and check run in the
    builder as a second phase after the macro snapshot publishes, with the
    unit's cancel flag, and publish compiler diagnostics merged with the
    macro phase's (same range and message shown once). `parse_one` is now
    `frontend_run` in `src/c/frontend.c`, shared with `cereal check`. The
    phase is a fresh sequential TU (a second preprocessor pass, 30 to 45%
    of the phase), dropped at the end; units whose sources total over 4 MiB
    are skipped. Details and numbers: LSP.md, "Compiler diagnostics".
    Parked (PARKED.md): reusing the cell build's tokens (`--cells` path) for large
    files to skip the second pass (saves under half of a phase that is
    cancelled by the next edit anyway); B2 will need to keep the TU alive
    for its index, which changes the memory bound; the check phase delays
    other units' builds (one builder thread).
B2. (Phase 1 DONE, Round 187: the index, `--dump-symbols`,
    `--verify-symbols`, definition and declaration for C names; about
    1,320 lines with ~20 hook points, against the ~500 estimated. Phase 2
    DONE, Round 190: references and documentHighlight for C names, and
    `cereal query` C support; about 290 lines against ~250 re-estimated.
    Phase 3 DONE, Round 192: hover for C names (the `--dump-types` line,
    record and enum members, field offsets, labels) and `cereal query
    hover`; about 350 lines added, 66 removed, against ~300. Phase 4
    DONE, Round 194: rename for C names (prepareRename, rename, `cereal
    query rename=`), conflicts found by checking the unit again with the
    edits applied; edits only in the unit's main file until B5; about
    774 lines added, 40 removed, against ~350. B2 is complete. See
    B2_DESIGN.md, "Phase 1/2/3/4 results and corrections".)
    A C symbol index recorded in the checker: uses and declarations with
    location, kind, a stable declaration id, hover text copied out as a
    string before the checker is freed (est. about 900 lines in four phases, see B2_DESIGN.md; 6 to 8 hook
    sites in cexpr.c, cspec.c, cstmt.c, cdecl.c, crecord.c, check.c).
    Gives definition, declaration, references, hover with types,
    documentHighlight and rename for functions, variables, parameters,
    typedefs, enumerators, fields, labels and tags. Macro lookup stays
    first. Rename refuses uses inside macro expansions and inactive `#if`
    branches.
B3. (DONE, Round 197: typeDefinition, document symbols, signature help
    for C functions and function pointers, semantic tokens for C names,
    in-scope completion, and `cereal query type`/`visible` with C names;
    the index gained types, parents, a scope tree and eager system
    declarations. 1,056 lines added and 161 removed, against ~550
    re-estimated in B3_DESIGN.md. Parked there (section 9): member, tag,
    label and keyword completion, signature help through an expression
    callee, blocks written inside a macro argument; the semantic-token
    refresh and carrying the previous index across edits were done in
    Rounds 198 to 200, B3_DESIGN.md section 12, including step 4 (the
    compiler diagnostics carried through the same edit). Parked (PARKED.md) memory
    work (HISTORY Rounds 201 to 203): trimming freed memory after 300 ms
    of quiet (RSS -39 to -75% but the first check after a pause 5 to 15%
    slower) and slimming the carried index (3 to 8% of the peak); both
    are choices for huge generated files only.
    See B3_DESIGN.md, section 11.)
    Document symbols, in-scope completion, signature help for C functions,
    typeDefinition, richer semantic tokens (est. 350 lines).
B4. Function call hierarchy, inlay hints, workspace/symbol (est. 400 lines). DONE.
    Designed in B4_DESIGN.md (2026-10-10; re-estimated 1,620 to 3,110 lines).
    B4a (C call hierarchy) Round 218. B4b (parameter-name inlay hints,
    with bench/tools/clangd_diff.sh) Round 219. B4c (workspace/symbol
    over open units) Round 220. G1 closed and the workspace/symbol matcher
    aligned with clangd in Round 221.
B5. Workspace-wide index over compile_commands, workspace/symbol,
    cross-file references, on-disk cache. Large; needs its own design.
    Designed in B5_DESIGN.md (2026-10-12; est. 5,500-12,500 lines in four
    slices B5a-B5d, D5 first). B5a (record format, `index-summary`,
    globals gate) done in Round 222; B5b-1 (store, invalidation) and B5b-2
    (scheduler, subprocess, settings, progress) in Round 225; B5b-3 (name list,
    project-wide workspace/symbol) in Round 226; review fixes in Round 228; B5c
    (cross-file references, call hierarchy, definition and declaration; clangd
    project differential) in Round 229; B5d (rename across TUs) in Round 230; review fixes in Round 232.
    B5 is complete; parked: listing macro invocation sites (B5_DESIGN Q7, 18).

Risks: partial or erroneous code still yields partial symbol data; the
snapshot sees one `#if` branch; the checker's tables are private (index code
lives in `src/c/`); the 830 MB LSP peak noted in PARSER.md grows with a
retained index on huge files, so B1/B2 skip units above a size threshold.

## Track C: macro tooling (the selling point)
- `cereal fix` applying the diagnostics' fix-its, macro-to-inline/enum/const
  suggestions, a baseline file for CI (est. 3 to 5 weeks).
  Status: C1 done (Round 212: fix-its in the diagnostic engine, `-fdiagnostics-parseable-fixits`,
  `-fdiagnostics-generate-patch`, JSON `fixits`, the edit builder and `fix --edits --diff`); C2 done in Round 213 (checker fix-its, gcc-covered C2b rows, hygiene body, assignment and prototype parens); header-guard and cond-typo fix-its and C3 (`cereal fix`: multi-TU merge, semantic gate with bisection, atomic writes, `--diff`/`--dry-run`/`--unsafe`/`--only`/`--root`, compile databases) done in Round 214; C4 (LSP code actions: `quickfix` per diagnostic fix group, `source.fixAll.cereal` through the same gate as `cereal fix`) done in Round 215.
  Design for fix-its, `cereal fix` and LSP quick fixes (slices C1 to C4; 6 to 10 weeks realistic): [C_DESIGN.md](C_DESIGN.md).
- Macro notes that match gcc ("in definition of macro" for tokens a
  parameter substituted): needs per-token provenance; design in HISTORY
  (after Round 175).

## Track D: later, larger
- Control-flow graph and dataflow for `-Wuninitialized`,
  `-Wmaybe-uninitialized`, `-Wimplicit-fallthrough`, `-Wnull-dereference`
  (est. 4 to 8 weeks). Under `-fsyntax-only` gcc-13 does not report the
  uninitialized-variable warnings either (they come from the optimizer), so
  this is parity with a compile, not with the current oracle.
- Back end: typed-AST export, x86-64 SysV classification, then an emitter.
  Decided 2026-10-18: the emitter stays pluggable (several back ends can
  consume the same lowered graph: QBE text, assembly, LLVM IR, C), leaning
  toward direct object/machine code with no external assembler step; QBE is
  one candidate, not the commitment (est. 8 to 12+ weeks, high risk; started: TAST_DESIGN.md (`status: active`) T1 to T9 are built (TAST_T9_PLAN.md is done) and an x86-64 emitter for an integer, pointer, aggregate and
  vector subset links Lua, libuv and zstd (`cgx86.c`, `mir_elf.c`; STATUS.md); open items are the "x86-64 back end leftovers" rows of PARKED.md).
- Macro-aware project index and refactoring (wanted; collects what B5 parked;
  no estimate yet). Today the project index and rename deal with macros by
  refusing, never by guessing:
  - listing the invocation sites of macros whose body uses a function
    (B5_DESIGN Q7, P2 in clangd_diff; clangd lists 13% more results);
  - the uninvoked-macro gap: a macro that names a function but is never
    invoked leaves no record event, so rename cannot see it (needs the
    macro-body identifier spellings recorded);
  - editing and renaming through inactive `#if` groups (rename refuses a use
    there, A3.9; needs per-branch preprocessing, or a textual mode that is
    verified by checking the unit under the other branches);
  - a macro-aware rename policy (what to do at a macro site: edit the
    argument, the body, or refuse).
  Status (2026-10-17): the configuration design S1 to S4 is closed (CONFIG_DESIGN.md; S3 decided against,
  PARKED.md "S3-records"). Of the items above, the macro-aware rename policy is parked with a draft plan
  (MACRO_RENAME_PLAN.md; it would close the uninvoked-macro gap for rename, nothing built); rename through
  inactive groups remain open; Q7 was built (design B, 2026-10-17, MACRO_SITES_PLAN.md).
  Direction (user, Round 238): one mechanism, the *configuration* (a virtual
  compile entry: the real flags plus an overlay of standard, extensions,
  predefined macros and target), derived from the guards of each `#if` group,
  so that every group is indexed and checked under a configuration that
  activates it; it must also carry compilation (a target); proving no longer needs an annotation view (PROVER_DESIGN.md decide E).
  Survey numbers: HISTORY Round 238.  Design: `docs/CONFIG_DESIGN.md`
  (Round 239); first step is its S0 spikes, before any code.
  Shared prerequisite: a record format bump (each event gains the macro
  invocation's spelling and its body-token provenance). Design first, with
  the stop rule of B5d's `rename_libuv.py` as the measure (12.2% of libuv's
  external functions are refused today for inactive groups, 1.1% for macro
  bodies).
- Proving: built as `cereal check --prove` (v0.32.0; pointers, locals, literals, call results and nullness in v0.33.0; array members and pointer equality in v0.34.0; `T **` loads and write-only pointer stores in v0.36.0; a returned pointer's length in a contract, carried into a field, in v0.37.0; a postfix increment of a field or element in v0.38.0; since then, untagged: the address of an inline member as a pointer value, `docs/PROVE_WINDOW_PLAN.md`); design `docs/PROVER_DESIGN.md` (decided 2026-11-13: command line first, specs are `SPECS.md` directives, so no `//@` lexer channel). Open work is the `--prove` rows of `PARKED.md`. Independent of TAST_DESIGN.md, which keeps source spans and field paths available (its section 8).
- Not planned: formatter, sanitizer instrumentation, `-fanalyzer`.

## Order
1. A1, A2, A3 (about a week). They make cereal usable from compile_commands
   and unlock C11 code.
2. B1, B2 (about two weeks). Real C navigation and editor diagnostics.
3. A4, then C and B3.
4. D when there is appetite.
Each step gets a HISTORY entry and goldens as usual.

## Review log
Round 1 (self, against the surveys) found and fixed: the plan claimed a
"drop-in build wrapper" although no objects are produced (scope now stated);
a wildcard ignore for `-f*`/`-m*` would hide flags that change diagnostics
(`-ffreestanding`, `-fsigned-char`, `-m32`; allowlist and "ignored" note);
ignoring `-MD` silently breaks dependency tracking (A2 note, A4); supporting
c11 changes the parity gate's denominator (A3 note); the survey's
"`__VA_OPT__` in all modes" was imprecise (pedwarn in ISO modes, probed);
`__STDC_VERSION__` is not the only std-dependent predefine (A3 diff of
`-dM -E`); `-m32` needs i386 host headers that are not installed here, so it
selects the target but cannot be run end to end.
Round 2 (re-read for contradictions and gaps) found: `-x` handling had no
rule for `c-header`; the LSP `-std` hack removal was not tied to A3; both
fixed above. Nothing else material.
