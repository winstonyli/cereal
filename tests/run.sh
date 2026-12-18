#!/bin/sh
# tests/run.sh - cereal test suite.
#   1. differential: `cereal -E` vs `$REFCC -std=c99 -E`, token by token
#   2. dogfood: cereal's own sources through both preprocessors
#   3. lint: `// expect: <id>` annotations checked by tests/verify.py
#   4. query: LSP index queries against expected output
#   5. parallel: `-fparallel=on` byte-identical to sequential for -E, lint
#      and index (output, diagnostics, exit status) at adversarial chunk
#      sizes, plus a fuzzer; the cell cache: random edit sequences, each
#      build byte-identical to a full sequential one (tests/fuzz_cells.py)
#   6. gcc fuzz: random programs vs $REFCC (tests/fuzz_gcc.py, fixed seed)
#   7. -j: many translation units at once print exactly what -j1 prints
#   8. macro graph: every expansion lies in its invocation's static closure
#      (`cereal index --check-graph`), on all inputs and a fuzzer
#   9. lsp: scripted language-server sessions against golden transcripts
#  10. parser: syntax trees and diagnostics against goldens, directly and
#      from tokens regenerated from cells; cereal's own sources parse
#  11. checker: `cereal -fsyntax-only -std=c99 -pedantic` diagnostics (gcc's
#      text) against goldens, directly and from cells; a `// flags: ...`
#      line in a case adds flags (e.g. -Wall, --target=i386, --dump-types);
#      layout parity: random records with $REFCC's sizeof/_Alignof/offsetof
#      as _Static_asserts (tests/gen_layout.py) must check clean
#  12. summaries  13-13e. build options, response files, typed AST, control-flow
#      graph, evaluator sweep (see their sections)
#  14. C symbol index: `--dump-symbols` goldens, `--verify-symbols` over the
#      checker and parser cases and cereal's own sources
#  15. builtin table rows (the section sits after 17)
#  16. compile-commands replay: tests/ccdb cases against goldens, -j1 = -j12
#  17. -M family: tests/deps cases against gcc-13 goldens; the
#      .d files of -fparallel=on and off are byte-identical
#  18. a UTF-8 byte order mark is dropped for small and large inputs
#  19-21. cereal fix: the edit builder, fix-it columns, fix runs on files
#  22-22c. project index records: `index-summary` goldens, determinism,
#      corruption; invalidation; the scheduler
#  23. unit self-tests  24. presence conditions (the CEREAL_PCDUMP hook)
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
CEREAL=${CEREAL:-$ROOT/cereal}
REFCC=${REFCC:-gcc}
# no --prove failure memo (src/c/prove_memo.h): every goal is decided by the solver, so a golden shows today's prover
export CEREAL_PROVE_MEMO=
TMP=${TMPDIR:-/tmp}/cereal-test.$$
mkdir -p "$TMP"
JD=$TMP
trap 'rm -rf "$JD"' EXIT
# Ctrl-C or a kill stops every row: ignore further signals (else `kill 0` re-enters this handler), signal the group
trap 'trap "" INT TERM; kill 0; exit 130' INT TERM
pass=0
fail=0

ok() { pass=$((pass + 1)); }
bad() { fail=$((fail + 1)); echo "FAIL: $*"; }

# The suite is a table of rows (at the end of the file), each a job: a `j_<name>` function, or a command, run in a
# subshell with its own scratch dir ($TMP), its own pass/fail counts and its own output, starting in $ROOT.
# SUITE_JOBS rows run at once, in table order (docs/SUITE_JOBS_DESIGN.md).  A job sets every global it reads.
# run_check MSG CMD...: CMD is one check (a failure scores one `bad MSG` with the last 10 lines of its output)
run_check() {
    rc_msg=$1
    shift
    if "$@" >"$TMP/rc.out" 2>&1 </dev/null; then ok; else bad "$rc_msg"; sed 's/^/    /' "$TMP/rc.out" | tail -10; fi
}
# goldens FUNC: FUNC NAME, then FUNC NAME from cells, for each *.c in the current directory
goldens() {
    for f in *.c; do
        [ -f "$f" ] || continue
        "$1" "${f%.c}"
        "$1" "${f%.c}" --cells -fparallel-chunk=1 -fparallel-threads=2
    done
}

diff_pp() { # diff_pp NAME FILE FLAGS...  (ALLOW_ERRORS=1: erroneous input)
    name=$1 file=$2
    shift 2
    $REFCC -std=c99 "$@" -E "$file" >"$TMP/ref.i" 2>/dev/null
    if ! "$CEREAL" -E -std=c99 -fcheck-macro-versions "$@" "$file" >"$TMP/out.i" 2>"$TMP/err" &&
        [ "${ALLOW_ERRORS:-0}" = 0 ]; then
        bad "$name (cereal exited non-zero)"; sed 's/^/    /' "$TMP/err" | head -5; return
    fi
    if python3 "$ROOT/tests/tokdiff.py" "$TMP/ref.i" "$TMP/out.i" >"$TMP/diff"; then
        ok
    else
        bad "$name"
        sed 's/^/    /' "$TMP/diff"
    fi
}

j_diff() {
if command -v "$REFCC" >/dev/null 2>&1; then
    for f in "$ROOT"/tests/pp/*.c; do
        n=$(basename "$f")
        cd "$ROOT/tests/pp"
        case $n in
        err_*) ALLOW_ERRORS=1 diff_pp "pp/$n (recovery)" "$n" ;;
        *)
            diff_pp "pp/$n" "$n"
            diff_pp "pp/$n (gnu99)" "$n" -std=gnu99
            ;;
        esac
        cd "$ROOT"
    done
    cd "$ROOT/tests/ppstd"
    for std in c99 gnu99 c11 gnu11 c17 gnu17 c18 iso9899:2011 gnu1x; do
        diff_pp "pp/std_macros.c (-std=$std)" std_macros.c -std=$std
    done
    for std in gnu99 gnu11 gnu17; do
        diff_pp "pp/elifdef.c (-std=$std)" elifdef.c -std=$std
    done
    # -imacros: macros stay, tokens (and __COUNTER__) do not; processed
    # before -include whatever the order, -D/-U as written
    diff_pp "pp/imacros.c (-imacros)" imacros.c -imacros imacros.h
    diff_pp "pp/imacros.c (-imacros -DQ)" imacros.c -imacros imacros.h -DQ
    diff_pp "pp/imacros.c (-DQ -imacros)" imacros.c -DQ -imacros imacros.h
    diff_pp "pp/imacros.c (-include -imacros)" imacros.c -include imacros_inc.h -imacros imacros.h
    diff_pp "pp/imacros.c (-imacros -include -DQ)" imacros.c -imacros imacros.h -include imacros_inc.h -DQ
    diff_pp "pp/imacros.c (-include -DQ)" imacros.c -include imacros_inc.h -DQ -imacros imacros.h
    # gcc runs -imacros after every -D/-U, whatever the order written
    diff_pp "pp/imacros_conf.c (-imacros -D)" imacros_conf.c -imacros imacros_conf.h -DCONF=1
    diff_pp "pp/imacros_conf.c (-D -imacros)" imacros_conf.c -DCONF=1 -imacros imacros_conf.h
    cd "$ROOT"
    for h in assert.h ctype.h errno.h float.h inttypes.h limits.h locale.h \
        math.h setjmp.h signal.h stdarg.h stdbool.h stddef.h stdint.h \
        stdio.h stdlib.h string.h time.h wchar.h wctype.h complex.h fenv.h \
        iso646.h tgmath.h unistd.h pthread.h sys/socket.h sys/stat.h \
        fcntl.h netdb.h stdatomic.h; do
        echo "#include <$h>" >"$TMP/h.c"
        diff_pp "<$h>" "$TMP/h.c"
        diff_pp "<$h> -D_GNU_SOURCE -D_FORTIFY_SOURCE=2 -O2" "$TMP/h.c" \
            -D_GNU_SOURCE -D_FORTIFY_SOURCE=2 -O2
    done
    for f in "$ROOT"/src/*.c "$ROOT"/src/analysis/*.c "$ROOT"/src/lsp/*.c; do
        [ -f "$f" ] || continue
        diff_pp "dogfood ${f#$ROOT/}" "$f" -D_POSIX_C_SOURCE=200809L -I"$ROOT/src"
    done
else
    echo "note: $REFCC not found, skipping differential tests"
fi
}

# error cases must be diagnosed (not crash)
j_errcases() {
for f in "$ROOT"/tests/pp/err_*.c; do
    [ -f "$f" ] || continue
    PEDX=; case "${f##*/}" in err_recovery.c) PEDX=-pedantic;; esac
    if python3 "$ROOT/tests/verify.py" "$CEREAL" -E $PEDX "$f" >"$TMP/v" 2>&1; then
        ok
    else
        bad "pp/$(basename "$f")"
        sed 's/^/    /' "$TMP/v"
    fi
done
}

j_lint() {
for f in "$ROOT"/tests/lint/*.c; do
    [ -f "$f" ] || continue
    if (cd "$ROOT/tests/lint" && python3 "$ROOT/tests/verify.py" "$CEREAL" lint "$(basename "$f")") >"$TMP/v" 2>&1; then
        ok
    else
        bad "lint/$(basename "$f")"
        sed 's/^/    /' "$TMP/v"
    fi
done
}

j_query() {
for t in "$ROOT"/tests/query/*.cmd; do
    [ -f "$t" ] || continue
    exp=${t%.cmd}.expected
    (cd "$ROOT/tests/query" && sh "$t" "$CEREAL") >"$TMP/q" 2>&1
    if diff -u "$exp" "$TMP/q" >"$TMP/qd"; then
        ok
    else
        bad "query/$(basename "$t")"
        sed 's/^/    /' "$TMP/qd" | head -40
    fi
done
}

par_same() { # par_same NAME FILE FLAGS...  (MODE: -E, lint or index)
    name=$1 file=$2
    shift 2
    mode=${MODE:--E}
    "$CEREAL" $mode -fparallel=off "$@" "$file" >"$TMP/seq.i" 2>"$TMP/seq.e"
    rs=$?
    for cfg in 1:1:0 3:1:0 3:1:2 4:64:0; do # threads:chunk:window
        t=${cfg%%:*} c=${cfg#*:} w=${cfg##*:}
        "$CEREAL" $mode -fparallel=on -fparallel-threads=$t \
            -fparallel-chunk=${c%:*} -fparallel-window=$w "$@" "$file" \
            >"$TMP/par.i" 2>"$TMP/par.e"
        rp=$?
        if [ $rs != $rp ] || ! cmp -s "$TMP/seq.i" "$TMP/par.i" ||
            ! cmp -s "$TMP/seq.e" "$TMP/par.e"; then
            bad "parallel $mode $name (threads:chunk:window $cfg)"
            diff "$TMP/seq.i" "$TMP/par.i" | head -10 | sed 's/^/    /'
            diff "$TMP/seq.e" "$TMP/par.e" | head -10 | sed 's/^/    /'
            return
        fi
    done
    ok
}

j_par() {
for f in "$ROOT"/tests/pp/*.c "$ROOT"/tests/lint/*.c; do
    cd "$(dirname "$f")"
    par_same "${f#$ROOT/tests/}" "$(basename "$f")"
    MODE=lint par_same "${f#$ROOT/tests/}" "$(basename "$f")" -Weverything
    MODE=lint par_same "${f#$ROOT/tests/} fix-its" "$(basename "$f")" \
        -Weverything -fdiagnostics-parseable-fixits
    MODE=index par_same "${f#$ROOT/tests/}" "$(basename "$f")" --all
    MODE=-M par_same "${f#$ROOT/tests/}" "$(basename "$f")"
    cd "$ROOT"
done
for f in "$ROOT"/src/*.c; do
    par_same "dogfood ${f#$ROOT/}" "$f" -D_POSIX_C_SOURCE=200809L -I"$ROOT/src"
    MODE=-M par_same "dogfood ${f#$ROOT/}" "$f" -D_POSIX_C_SOURCE=200809L -I"$ROOT/src"
done
for h in stdio.h stdlib.h pthread.h; do
    echo "#include <$h>" >"$TMP/h.c"
    par_same "<$h>" "$TMP/h.c" -D_GNU_SOURCE -O2
done
}
j_fuzz_gcc() {
    command -v "$REFCC" >/dev/null 2>&1 || return 0
    run_check "gcc fuzz (reduced cases kept)" python3 "$ROOT/tests/fuzz_gcc.py" "$CEREAL" "${FUZZ_GCC_N:-40}" "${FUZZ_SEED:-1}"
}

jobs_same() { # jobs_same NAME DIR ARGS...
    name=$1 dir=$2
    shift 2
    (cd "$dir" && "$CEREAL" "$@" -j1 >"$TMP/j1.o" 2>"$TMP/j1.e"; echo $? >"$TMP/j1.r")
    (cd "$dir" && "$CEREAL" "$@" -j8 >"$TMP/j8.o" 2>"$TMP/j8.e"; echo $? >"$TMP/j8.r")
    if cmp -s "$TMP/j1.o" "$TMP/j8.o" && cmp -s "$TMP/j1.e" "$TMP/j8.e" &&
        cmp -s "$TMP/j1.r" "$TMP/j8.r"; then
        ok
    else
        bad "-j $name"
        diff "$TMP/j1.e" "$TMP/j8.e" | head -5 | sed 's/^/    /'
    fi
}
j_jobs() {
jobs_same "lint tests/lint" "$ROOT/tests/lint" lint ./*.c
jobs_same "lint fix-its tests/lint" "$ROOT/tests/lint" lint \
    -fdiagnostics-parseable-fixits ./*.c
jobs_same "check fix-its tests/check" "$ROOT/tests/check" -fsyntax-only \
    -std=c99 -pedantic -fdiagnostics-parseable-fixits -fdiagnostics-generate-patch \
    ./fixit-*.c
jobs_same "-E tests/pp" "$ROOT/tests/pp" -E -fparallel=on -fparallel-chunk=64 ./*.c
jobs_same "-E dogfood" "$ROOT" -E -Isrc -D_POSIX_C_SOURCE=200809L src/*.c src/analysis/*.c src/lsp/*.c
}

graph_ok() { # graph_ok NAME DIR ARGS...
    name=$1 dir=$2
    shift 2
    # erroneous inputs exit 1 but must still report a clean graph
    (cd "$dir" && "$CEREAL" index --check-graph "$@") >"$TMP/g" 2>/dev/null
    if grep -q ' 0 outside their closure$' "$TMP/g"; then
        ok
    else
        bad "graph $name"
        grep '^graph:' "$TMP/g" | head -5 | sed 's/^/    /'
    fi
}
j_graph() {
for f in "$ROOT"/tests/pp/*.c "$ROOT"/tests/lint/*.c; do
    graph_ok "${f#$ROOT/tests/}" "$(dirname "$f")" "$(basename "$f")"
done
for f in "$ROOT"/src/*.c "$ROOT"/src/analysis/*.c "$ROOT"/src/lsp/*.c; do
    graph_ok "dogfood ${f#$ROOT/}" "$ROOT" -Isrc -D_POSIX_C_SOURCE=200809L "$f"
done
}
j_graph_fuzz() {
if python3 "$ROOT/tests/fuzz_graph.py" "$CEREAL" "${FUZZ_N:-40}" "${FUZZ_SEED:-1}" >"$TMP/fz" 2>&1; then
    ok
else
    bad "graph fuzz (reduced cases kept)"
    sed 's/^/    /' "$TMP/fz" | tail -5
fi
}

# A halt (an LSP cancel) inside an #if expression's expansion ends at the
# expansion's barrier; it used to loop pushing EOFs until memory ran out
# (Round 189).  CEREAL_FAULT halts at the first #if; the VM cap bounds a
# regression (not under ASan, which reserves terabytes).
j_halt() {
printf '#define A 1\n#if A + 1\nx\n#endif\ny\n' >"$TMP/halt.c"
if (if [ -z "${ASAN_OPTIONS:-}" ]; then ulimit -v 6000000; fi
    CEREAL_FAULT=pp-halt-in-if timeout 60 "$CEREAL" -E "$TMP/halt.c") \
    >"$TMP/halt.out" 2>&1 || [ $? = 1 ]; then
    if grep -q "#if with no expression" "$TMP/halt.out"; then
        ok
    else
        bad "halt inside #if: unexpected output"
        head -5 "$TMP/halt.out" | sed 's/^/    /'
    fi
else
    bad "halt inside #if: did not end cleanly"
    head -5 "$TMP/halt.out" | sed 's/^/    /'
fi
}

j_lsp() {
for t in "$ROOT"/tests/lsp/*.json; do
    [ -f "$t" ] || continue
    # as is, then with the parallel path and cells forced: same transcript
    for flags in "" "-fparallel=on -fparallel-chunk=1 -fparallel-threads=3"; do
        if python3 "$ROOT/tests/lsp_session.py" "$CEREAL" "$t" \
            ${flags:+--flags "$flags"} >"$TMP/l" 2>&1; then
            ok
        else
            bad "lsp/$(basename "$t") ${flags:-(default)}"
            head -40 "$TMP/l" | sed 's/^/    /'
        fi
    done
done
}

parse_golden() { # parse_golden NAME FLAGS...  (in tests/parse)
    name=$1
    shift
    "$CEREAL" parse --dump "$@" "$name.c" >"$TMP/po" 2>"$TMP/pe"
    cat "$TMP/pe" "$TMP/po" >"$TMP/p"
    if cmp -s "$TMP/p" "$name.expected"; then
        ok
    else
        bad "parse/$name.c $*"
        diff "$name.expected" "$TMP/p" | head -20 | sed 's/^/    /'
    fi
}
j_parse_goldens() { cd "$ROOT/tests/parse" && goldens parse_golden; }
j_parse_self() {
for f in "$ROOT"/src/*.c "$ROOT"/src/analysis/*.c "$ROOT"/src/lsp/*.c \
    "$ROOT"/src/c/*.c; do
    if "$CEREAL" parse --dump -Isrc -D_POSIX_C_SOURCE=200809L "$f" \
        >"$TMP/d1" 2>"$TMP/e1" &&
        "$CEREAL" parse --dump --cells -fparallel-chunk=256 -Isrc \
            -D_POSIX_C_SOURCE=200809L "$f" >"$TMP/d2" 2>&1 &&
        cmp -s "$TMP/d1" "$TMP/d2"; then
        ok
    else
        bad "parse dogfood ${f#$ROOT/}"
        head -5 "$TMP/e1" | sed 's/^/    /'
    fi
done
}

check_golden() { # check_golden NAME FLAGS...  (in tests/check)
    name=$1
    shift
    extra=$(sed -n 's|^// flags: *||p' "$name.c" | head -1)
    # shellcheck disable=SC2086
    "$CEREAL" -fsyntax-only -std=c99 -pedantic $extra "$@" "$name.c" \
        >"$TMP/co" 2>"$TMP/ce"
    cat "$TMP/ce" "$TMP/co" >"$TMP/c"
    if cmp -s "$TMP/c" "$name.expected"; then
        ok
    else
        bad "check/$name.c $extra $*"
        diff "$name.expected" "$TMP/c" | head -20 | sed 's/^/    /'
    fi
}
j_check_goldens() { cd "$ROOT/tests/check" && goldens check_golden; }

layout_ok() { # layout_ok SEED TARGET CC
    if ! python3 "$ROOT/tests/gen_layout.py" --seed "$1" --count 40 \
        --target "$2" --cc "$3" --out "$TMP/lay.c" >"$TMP/le" 2>&1; then
        bad "layout generator seed $1 $2"
        tail -5 "$TMP/le" | sed 's/^/    /'
        return
    fi
    if "$CEREAL" -fsyntax-only -std=c99 --target="$2" "$TMP/lay.c" \
        >"$TMP/lo" 2>&1 && [ ! -s "$TMP/lo" ]; then
        ok
    else
        cp "$TMP/lay.c" "${TMPDIR:-/tmp}/cereal-layout-$2-$1.c"
        bad "layout parity seed $1 $2 (kept ${TMPDIR:-/tmp}/cereal-layout-$2-$1.c)"
        head -10 "$TMP/lo" | sed 's/^/    /'
    fi
}
j_layout() {
if command -v "$REFCC" >/dev/null 2>&1; then
    seed=1
    while [ $seed -le "${LAYOUT_N:-4}" ]; do
        layout_ok $seed x86_64 "$REFCC"
        seed=$((seed + 1))
    done
    if echo 'int x;' | $REFCC -m32 -S -o /dev/null -x c - 2>/dev/null; then
        layout_ok 1 i386 "$REFCC -m32"
        layout_ok 2 i386 "$REFCC -m32"
    fi
fi
}

# 12. summaries: golden dumps of per-unit summaries and read sets, and the
#     relational checks (context independence, body edits, validity)
j_summary() {
if [ -d "$ROOT/tests/summary" ]; then
    for f in "$ROOT"/tests/summary/*.c; do
        n=${f%.c}
        for extra in "" "--cells -fparallel-chunk=1 -fparallel-threads=2"; do
            # shellcheck disable=SC2086
            "$CEREAL" check --target=x86_64-linux-gnu --dump-summaries $extra \
                "$f" >"$TMP/sum.out" 2>/dev/null
            if cmp -s "$TMP/sum.out" "$n.expected"; then
                ok
            else
                bad "summary/$(basename "$n").c $extra"
                diff "$n.expected" "$TMP/sum.out" | head -10 | sed 's/^/    /'
            fi
        done
    done
    if python3 "$ROOT/tests/summary.py" "$CEREAL" "$TMP" >"$TMP/sum.rel" 2>&1; then
        ok
    else
        bad "summary relational checks"
        sed 's/^/    /' "$TMP/sum.rel" | head -20
    fi
fi
}

# 13. build options: the ones cereal skips (driver.c ignored_opts) leave the
#     diagnostics of an erroneous file and the exit status exactly as without
#     them, and so do they for $REFCC
j_options() {
printf 'int x = ;
int f(void) { return y; }
' >"$TMP/bo.c"
"$CEREAL" check -std=c99 "$TMP/bo.c" >"$TMP/bo.base" 2>&1
for f in -c -S -pipe -pthread -shared -static -pie -fPIC -fPIE -fno-plt -g -ggdb3     -fvisibility=hidden -fstack-protector-strong -march=native -mtune=generic     -Wl,-z,now -Wa,--noexecstack -lm "-l m" -L. "-L ." "-x c" -xc -Xlinker\ -v -m64 -fsigned-char; do
    # shellcheck disable=SC2086
    "$CEREAL" check -std=c99 $f "$TMP/bo.c" 2>&1 | grep -v '^cereal: note:' >"$TMP/bo.out"
    if cmp -s "$TMP/bo.base" "$TMP/bo.out"; then ok; else bad "option $f changes the output"; fi
done
for f in -ffreestanding -fwrapv -fno-common -m32; do
    "$CEREAL" check -std=c99 $f "$TMP/bo.c" 2>&1 | grep -q "note: '$f' is ignored" &&
        ok || bad "option $f is not reported"
done
for f in "-x c++" "-x c-header"; do
    # shellcheck disable=SC2086
    "$CEREAL" check -std=c99 $f "$TMP/bo.c" >/dev/null 2>&1 && bad "option $f accepted" || ok
done
# an input whose second character is 'O' is a file, not -O (driver.c once read a[1] == 'O' as an option)
printf 'int x;\n' >"$TMP/dOne.c"
"$CEREAL" check "$TMP/dOne.c" >/dev/null 2>&1 && ok || bad "an input file named dOne.c"
(cd "$TMP" && "$CEREAL" check dOne.c >/dev/null 2>&1) && ok || bad "a relative input named dOne.c"
}

# 13b. response files: every tests/rsp/*.rsp passed as `@file` (gcc's quoting,
#     nesting relative to the working directory, empty and blank files)
#     preprocesses q.c to what gcc-13 makes of it ($RSPCC: libiberty's
#     quoting changed since, gcc 15 keeps a backslash inside quotes); the
#     failures gcc papers over with a literal argument are errors here
#     (A4_DESIGN section 5)
j_rsp() {
RSPCC=${RSPCC:-gcc-13}
rsp_run() { # rsp_run PROG ARGS...: stdout without blank lines, exit class
    (
        cd "$ROOT/tests/rsp" || exit 9
        "$@" >"$TMP/rs.o" 2>/dev/null </dev/null
        rc=$?
        grep -v '^$' "$TMP/rs.o"
        if [ $rc -eq 0 ]; then echo "exit 0"; else echo "exit nonzero"; fi
    )
}
for f in "$ROOT"/tests/rsp/*.rsp; do
    n=$(basename "$f")
    rsp_run "$CEREAL" -E -P -undef -nostdinc "@$n" q.c >"$TMP/rs.c"
    rsp_run "$RSPCC" -E -P -undef -nostdinc "@$n" q.c >"$TMP/rs.g"
    if cmp -s "$TMP/rs.c" "$TMP/rs.g"; then
        ok
    else
        bad "response file $n differs from $RSPCC"
        diff "$TMP/rs.g" "$TMP/rs.c" | head -6 | sed 's/^/    /'
    fi
done
rsp_err() { # rsp_err WANT ARGS...: exit 1, WANT in the message
    want=$1
    shift
    (cd "$TMP" && "$CEREAL" "$@" >/dev/null 2>"$TMP/rs.e" </dev/null)
    rc=$?
    if [ $rc -eq 1 ] && grep -q "$want" "$TMP/rs.e"; then
        ok
    else
        bad "response file error: $* (exit $rc)"
        head -3 "$TMP/rs.e" | sed 's/^/    /'
    fi
}
mkdir -p "$TMP/rsd"
printf '@self.rsp\n' >"$TMP/self.rsp"
rsp_err "cannot read response file 'nope.rsp'" -E -P @nope.rsp
rsp_err "@-file refers to a directory" -E -P @rsd
rsp_err "too many @-files encountered" -E -P @self.rsp
rsp_err "cannot read response file ''" -E -P @
# the mode word may come from a response file
printf 'check -Wall\n' >"$TMP/mode.rsp"
printf 'int f(void) { int y; return 0; }\n' >"$TMP/m.c"
(cd "$TMP" && "$CEREAL" @mode.rsp m.c 2>&1 </dev/null) | grep -q "unused variable 'y'" &&
    ok || bad "mode word from a response file"
}

# 13c. typed AST (docs/TAST_T1_PLAN.md): golden `--verify-tast` dumps, plain
#      and from cells; a verifier finding shows up as a "verify:" line
j_tast() {
if [ -d "$ROOT/tests/tast" ]; then
    cd "$ROOT/tests/tast"
    for f in *.c; do
        n=${f%.c}
        for extra in "" "--cells -fparallel-chunk=1 -fparallel-threads=2"; do
            # shellcheck disable=SC2086
            "$CEREAL" check --target=x86_64-linux-gnu --verify-tast $extra \
                "$f" >"$TMP/tast.out" 2>/dev/null
            if cmp -s "$TMP/tast.out" "$n.expected"; then
                ok
            else
                bad "tast/$f $extra"
                diff "$n.expected" "$TMP/tast.out" | head -10 | sed 's/^/    /'
            fi
        done
    done
    cd "$ROOT"
    # no constant folds away an evaluated operand that varies without EF_KEEP (tast.c fold_hole)
    if "$CEREAL" check --target=x86_64-linux-gnu --verify-tast "$ROOT"/tests/prove/*.c "$ROOT"/tests/check/*.c \
        "$ROOT"/tests/tast/*.c 2>/dev/null </dev/null | grep "^verify: fold" | head -5 >"$TMP/fold.out"; [ -s "$TMP/fold.out" ]; then
        bad "tast fold guard"
        sed 's/^/    /' "$TMP/fold.out"
    else
        ok
    fi
    # with the symbol index on, every symbol of an elaborated unit has a declaration
    for f in ptr agg flow init data stmtexpr; do
        if "$CEREAL" check --target=x86_64-linux-gnu --dump-symbols --verify-tast \
            "$ROOT/tests/tast/$f.c" 2>/dev/null </dev/null | grep -q "^verify:"; then
            bad "tast/$f index declarations"
        else
            ok
        fi
    done
    # member offsets and bit-field positions against gcc (docs/TAST_T2_PLAN.md)
    if command -v gcc-13 >/dev/null 2>&1 && command -v python3 >/dev/null 2>&1; then
        if python3 -P "$ROOT/tests/tast_layout.py" "$CEREAL" \
            "$ROOT/tests/tast/layout.c" >"$TMP/layout.out" 2>&1 </dev/null; then
            ok
        else
            bad "tast/layout against gcc"
            head -10 "$TMP/layout.out" | sed 's/^/    /'
        fi
        # static data bytes and relocations against gcc (docs/TAST_T3_PLAN.md)
        if python3 -P "$ROOT/tests/tast_data.py" "$CEREAL" \
            "$ROOT/tests/tast/init.c" "$ROOT/tests/tast/data.c" "$ROOT/tests/tast/fdata.c" "$ROOT/tests/tast/cldata.c" >"$TMP/data.out" 2>&1 </dev/null; then
            ok
        else
            bad "tast/data against gcc"
            head -10 "$TMP/data.out" | sed 's/^/    /'
        fi
    fi
fi
}

# 13d. control-flow graph (docs/TAST_T8_PLAN.md): golden `--verify-cfg` dumps;
#      a verifier finding shows up as a "verify-cfg:" line
j_cfg() {
if [ -d "$ROOT/tests/cfg" ]; then
    cd "$ROOT/tests/cfg"
    for f in *.c; do
        "$CEREAL" check --target=x86_64-linux-gnu --verify-cfg "$f" \
            >"$TMP/cfg.out" 2>/dev/null
        if cmp -s "$TMP/cfg.out" "${f%.c}.expected"; then
            ok
        else
            bad "cfg/$f"
            diff "${f%.c}.expected" "$TMP/cfg.out" | head -10 | sed 's/^/    /'
        fi
    done
    cd "$ROOT"
fi
}

# 13e. evaluator sweep (tests/eval_sweep.sh): the scalar, pointer and record functions of
#      tests/cfg_exec/*.c run in the evaluator and compared with gcc, plus --verify-cfg.  Every 13e-13g job needs
#      gcc and python3 (evalenv) and skips without them.
evalenv() { command -v gcc >/dev/null 2>&1 && command -v python3 >/dev/null 2>&1; }
j_eval_sweep() {
    evalenv || return 0
    run_check "eval_sweep" sh -c 'cd "$1/tests/cfg_exec" && sh ../eval_sweep.sh "$2" *.c' _ "$ROOT" "$CEREAL"
}
# 13e1. the files of tests/cfg_link as one program (--eval-link, docs/MULTITU_DESIGN.md): calls
#       across files, a static of the same name in both, a function pointer, records by value;
#       compared with gcc's link of the same files, and the guarded branch in link_b.c must be
#       reached from link_a.c (12345 = 0x3039)
chk_link() {
    (cd "$ROOT/tests/cfg_link" && EVAL_SWEEP_LINK=1 sh ../eval_sweep.sh "$CEREAL" link_a.c link_b.c) &&
    (cd "$ROOT/tests/cfg_link" && "$CEREAL" check --target=x86_64-linux-gnu --eval-link --eval-sweep=24,1234 "$PWD/link_a.c" "$PWD/link_b.c" 2>&1 | grep -q '^call a_call_guard 0000000039300000')
}
j_eval_link() { evalenv || return 0; run_check "eval_sweep --eval-link" chk_link; }
# 13e1s. built state (--eval-state): tests/cfg_state/state.c's functions take the record its
#        constructor builds; compared with gcc, which runs the constructor afresh per call, and
#        the state functions must have been compared (ctx_check__st0, the first of the states of a type)
chk_state() {
    (cd "$ROOT/tests/cfg_state" && EVAL_SWEEP_STATE=1 sh ../eval_sweep.sh "$CEREAL" state.c) &&
    (cd "$ROOT/tests/cfg_state" && "$CEREAL" check --target=x86_64-linux-gnu --eval-state --eval-sweep=24,1234 "$PWD/state.c" 2>&1 | grep -q '^call ctx_check__st0 ')
}
j_eval_state() { evalenv || return 0; run_check "eval_sweep --eval-state" chk_state; }
# 13e1l. lazy blobs (docs/LAZY_BLOBS_DESIGN.md): the fixture shaped like Lua's luaV_execute must give its
#        results, with the solver where the environment has one (tests/eval_lazy.sh); one row per group
j_eval_lazy() { evalenv || return 0; run_check "eval_lazy $1" sh "$ROOT/tests/eval_lazy.sh" "$CEREAL" "$1"; }
j_lib_oracle() {
    evalenv || return 0
    # 13e1z. library oracle (bench/tools/lib_oracle.sh): zstd, with state, N=2, each gcc call in a forked child;
    #        only where the corpus is (~/corpus).  Passes when gcc never crashes and the only differing functions are
    #        the two that read the machine (cpuid, the alignment of a raw address).  Opt-in (LIB_ORACLE=1): it took
    #        171 s of a 460 s run (2026-11-18).  Run it when evaluator, lazy-memory or `--eval-state` code changes
    #        (the evaluator designs already name `lib_oracle.sh zstd 8` as their exit check) and before a tag.
    if [ -n "${LIB_ORACLE:-}" ] && [ -z "${ASAN_OPTIONS:-}" ] && [ -d "$HOME/corpus/zstd-1.5.7-dl/zstd-1.5.7/lib" ]; then   # not under ASan (the oracle sets ulimit -v)
        STATE=1 sh "$ROOT/bench/tools/lib_oracle.sh" "$CEREAL" zstd 2 >"$TMP/libz.out" 2>&1 </dev/null
        if grep -q ' 0 gcc crashed' "$TMP/libz.out" &&
           ! grep ' differs ' "$TMP/libz.out" | sed 's/.* differs [0-9]*://; s/ .*//' |
               grep -Ev '^(ZSTD_DCtx_get_bmi2(__st[0-9]+)?)$' | grep -q .; then
            ok
        else
            bad "lib_oracle zstd"
            tail -5 "$TMP/libz.out" | cut -c1-200 | sed 's/^/    /'
        fi
    fi
}
j_solve() {
    evalenv || return 0
    # 13e2. the same sweep, also solving for inputs (docs/CONCOLIC_DESIGN.md); only when
    #       EVAL_SWEEP_SOLVE names an SMT-LIB2 solver command, e.g. 'z3 -in -smt2'
    if [ -n "${EVAL_SWEEP_SOLVE:-}" ]; then
        if gcc -I"$ROOT/src" -I"$ROOT/src/c" "$ROOT/tests/symx_unit.c" "$ROOT/src/c/symx.c" \
                "$ROOT/src/common.c" -o "$TMP/symx_unit" 2>"$TMP/symx_unit.out" \
                && "$TMP/symx_unit" "$EVAL_SWEEP_SOLVE" >>"$TMP/symx_unit.out" 2>&1 </dev/null; then
            ok
        else
            bad "symx_unit"
            head -10 "$TMP/symx_unit.out" | sed 's/^/    /'
        fi
        if (cd "$ROOT/tests/cfg_exec" && sh ../eval_sweep.sh "$CEREAL" *.c \
                >"$TMP/exec_solve.out" 2>&1 </dev/null); then
            ok
        else
            bad "eval_sweep with the solver"
            head -10 "$TMP/exec_solve.out" | sed 's/^/    /'
        fi
        if sh "$ROOT/tests/eval_trapq.sh" "$CEREAL" >"$TMP/trapq.out" 2>&1 </dev/null; then
            ok
        else
            bad "eval_trapq (trapped-call queue)"
            head -10 "$TMP/trapq.out" | sed 's/^/    /'
        fi
        if sh "$ROOT/tests/eval_asm.sh" "$CEREAL" >"$TMP/asm.out" 2>&1 </dev/null; then
            ok
        else
            bad "eval_asm (asm in sweep calls)"
            head -10 "$TMP/asm.out" | sed 's/^/    /'
        fi
    fi
}
# 13f. native oracle (tests/asm_exec.py): --dump-asm output assembled,
#      linked and run against gcc on the same random arguments
j_asm_exec() {
    evalenv || return 0
    run_check "asm_exec" sh -c 'cd "$1/tests/cfg_exec" && python3 -P ../asm_exec.py "$2" *.c ../asm_exec/*.c' _ "$ROOT" "$CEREAL"
}
# 13g. evaluator (tests/eval.sh, src/c/eval.c): main() run in the
#      evaluator against the gcc build, and UB stopping with its reason
j_eval() { evalenv || return 0; run_check "eval" sh "$ROOT/tests/eval.sh" "$CEREAL"; }

# 14. C symbol index: golden `--dump-symbols` (plain and from cells), and
#     `--verify-symbols` (every resolved identifier has its event, the index
#     is well formed) over the checker and parser cases and cereal's sources
j_symidx() {
if [ -d "$ROOT/tests/symidx" ]; then
    cd "$ROOT/tests/symidx"
    for f in *.c; do
        for extra in "" "--cells -fparallel-chunk=1 -fparallel-threads=2"; do
            # shellcheck disable=SC2086
            "$CEREAL" check --target=x86_64-linux-gnu --dump-symbols $extra \
                "$f" >"$TMP/sym.out" 2>/dev/null
            if cmp -s "$TMP/sym.out" "${f%.c}.expected"; then
                ok
            else
                bad "symidx/$f $extra"
                diff "${f%.c}.expected" "$TMP/sym.out" | head -10 | sed 's/^/    /'
            fi
        done
    done
    # carried index (B3_DESIGN.md 12): NAME.old's index carried to NAME.c
    # against a fresh one; NAME.at: NAME.old stands in for that file instead
    cd "$ROOT/tests/symidx/carry"
    for f in *.c; do
        n=${f%.c}
        at=
        [ -f "$n.at" ] && at=@$(cat "$n.at")
        "$CEREAL" check -std=c99 --target=x86_64-linux-gnu \
            "--verify-carry=$n.old$at" "$f" >"$TMP/sym.out" 2>&1 </dev/null
        if cmp -s "$TMP/sym.out" "$n.expected"; then
            ok
        else
            bad "symidx/carry/$f"
            diff "$n.expected" "$TMP/sym.out" | head -10 | sed 's/^/    /'
        fi
    done
    cd "$ROOT"
fi
}
sym_verify() { # sym_verify LABEL FILES...: one verdict for the lot
    label=$1
    shift
    for f in "$@"; do
        extra=$(sed -n 's|^// flags: *||p' "$f" | head -1)
        case $extra in *-fdiagnostics-format*) continue ;; esac # JSON on stdout
        # shellcheck disable=SC2086
        "$CEREAL" -fsyntax-only -std=c99 -pedantic -I"$ROOT/src" \
            -D_POSIX_C_SOURCE=200809L $extra --verify-symbols "$f" \
            2>/dev/null </dev/null | grep -v '^symbols: ' | sed "s|^|$f: |"
    done >"$TMP/sv"
    if [ -s "$TMP/sv" ]; then
        bad "verify-symbols $label"
        head -10 "$TMP/sv" | sed 's/^/    /'
    else
        ok
    fi
}
j_sv() {
    cd "$ROOT/tests/check" && sym_verify tests/check ./*.c
    cd "$ROOT/tests/parse" && sym_verify tests/parse ./*.c
    cd "$ROOT/tests/symidx" && sym_verify tests/symidx ./*.c
    cd "$ROOT" && sym_verify sources src/*.c src/analysis/*.c src/lsp/*.c src/c/*.c
}

# 16. compile-commands replay: `check --compile-commands DB` per case
# (tests/ccdb/NAME.cmd: the arguments), stdout, stderr and exit status against
# NAME.expected with the checkout path as ROOT; -j1 and -j12 must print the
# same; a replayed -MD writes no .d file
ccdb_run() { # ccdb_run NAME JOBS
    (
        cd "$ROOT/tests/ccdb" || exit 9
        set -- $(cat "$1.cmd") "-j$2"
        mode=$1
        shift
        "$CEREAL" "$mode" "$@" >"$TMP/cc.o" 2>"$TMP/cc.e" </dev/null
        rc=$?
        { cat "$TMP/cc.o"; echo "--- stderr"; cat "$TMP/cc.e"; echo "exit $rc"; } |
            sed "s|$ROOT|ROOT|g"
    )
}
j_ccdb() {
    for f in "$ROOT"/tests/ccdb/*.cmd; do
        n=$(basename "$f" .cmd)
        ccdb_run "$n" 1 >"$TMP/cc.1"
        ccdb_run "$n" 12 >"$TMP/cc.12"
        if [ "${CCDB_UPDATE:-0}" = 1 ]; then
            cp "$TMP/cc.1" "$ROOT/tests/ccdb/$n.expected"
        fi
        if cmp -s "$TMP/cc.1" "$ROOT/tests/ccdb/$n.expected" && cmp -s "$TMP/cc.1" "$TMP/cc.12"; then
            ok
        else
            bad "ccdb/$n"
            diff "$ROOT/tests/ccdb/$n.expected" "$TMP/cc.1" | head -10 | sed "s/^/    /"
            cmp -s "$TMP/cc.1" "$TMP/cc.12" || echo "    -j1 and -j12 differ"
        fi
    done
    if [ -e "$ROOT/tests/ccdb/src/ok.d" ]; then
        rm -f "$ROOT/tests/ccdb/src/ok.d"
        bad "ccdb: replayed -MD wrote ok.d"
    else
        ok
    fi
}

# 17. -M family: every tests/deps/NAME.cmd (the arguments; run in a scratch
# copy of tests/deps by deps_case.sh) prints the rule, every file it writes
# and the exit status, against NAME.expected (gcc-13 output, regenerated with
# DEPS_UPDATE=1); when $DEPSCC (default gcc-13)
# exists it must print the same itself.  The .d file of -MD with -fparallel=on
# and a __COUNTER__ divergence is byte-identical to the sequential one.
j_deps() {
DEPSCC=${DEPSCC:-gcc-13}
if command -v "$DEPSCC" >/dev/null 2>&1; then have_depscc=1; else have_depscc=0; fi
for f in "$ROOT"/tests/deps/*.cmd; do
    n=$(basename "$f" .cmd)
    sh "$ROOT/tests/deps_case.sh" "$CEREAL" "$n" >"$TMP/dp.1"
    if [ "${DEPS_UPDATE:-0}" = 1 ]; then
        sh "$ROOT/tests/deps_case.sh" "$DEPSCC" "$n" >"$ROOT/tests/deps/$n.expected"
    fi
    if cmp -s "$TMP/dp.1" "$ROOT/tests/deps/$n.expected"; then
        ok
    else
        bad "deps/$n"
        diff "$ROOT/tests/deps/$n.expected" "$TMP/dp.1" | head -10 | sed "s/^/    /"
    fi
    if [ $have_depscc = 1 ]; then
        sh "$ROOT/tests/deps_case.sh" "$DEPSCC" "$n" >"$TMP/dp.g"
        cmp -s "$TMP/dp.g" "$ROOT/tests/deps/$n.expected" ||
            echo "note: deps/$n.expected differs from $DEPSCC (a different gcc?)"
    fi
done
for f in "$ROOT/tests/check/misc_240.c" "$ROOT"/src/lex.c "$ROOT"/src/pp.c; do
    for p in off on; do
        rm -f "$TMP/dp.$p.d"
        "$CEREAL" -E -MD -MP -MF "$TMP/dp.$p.d" -fparallel=$p -fparallel-threads=3 \
            -fparallel-chunk=1 -D_POSIX_C_SOURCE=200809L -I"$ROOT/src" "$f" >/dev/null 2>&1
    done
    if cmp -s "$TMP/dp.off.d" "$TMP/dp.on.d" && [ -s "$TMP/dp.off.d" ]; then
        ok
    else
        bad "deps parallel ${f#$ROOT/}: the .d files differ"
    fi
done
}

# 15. builtin table: every row's signature is "ret|arg|..." (a missing '|'
# made strchr(sig, '|') + 1 dereference NULL)
j_builtin() {
if awk -F'"' '/^    \{"/ && $6 !~ /\|/ {print FILENAME ":" NR ": " $0; bad = 1} END {exit bad}'     "$ROOT/src/c/cbuiltin_tab.h" >"$TMP/bt" 2>&1; then
    ok
else
    bad "cbuiltin_tab.h rows without '|' in the signature"
    head -5 "$TMP/bt" | sed 's/^/    /'
fi

# 15b. builtin table: every row ends in the numeric columns gnu, pure, nonnull, fmt
if awk '/^    \{"/ && $0 !~ /", [0-9]+, [0-9]+, [0-9]+, [0-9]+\},$/ {print FILENAME ":" NR ": " $0; bad = 1} END {exit bad}'     "$ROOT/src/c/cbuiltin_tab.h" >"$TMP/bt" 2>&1; then
    ok
else
    bad "cbuiltin_tab.h rows without the pure, nonnull, fmt columns"
    head -5 "$TMP/bt" | sed 's/^/    /'
fi
}

# 15c. request answers write positions only through PqFiles (the client's text,
# docs/CLIENT_TEXT_DESIGN.md 3): a snapshot line/column writer in features.c
# outside the allowlist fails.  The allowlist may only shrink: the publish
# paths (the snapshot's own text), c_edited (log text), snap_line (files with
# no client text) and the helpers' definitions.
j_poswrite() {
if awk -v ok=" put_diag lsp_publish_diagnostics lsp_publish_inactive c_edited snap_line json_pos json_range " '
    /^[A-Za-z].*\(/ && !/;[ \t]*$/ { fn = $0; sub(/\(.*/, "", fn); n = split(fn, a, /[ *]+/); fn = a[n] }
    /(json_pos|json_range|loc_to_pos|srcmgr_linecol)\(/ && index(ok, " " fn " ") == 0 {
        print FILENAME ":" NR ": in " fn ": " $0; bad = 1 }
    END { exit bad }' "$ROOT/src/lsp/features.c" >"$TMP/pw" 2>&1; then
    ok
else
    bad "features.c writes a snapshot position outside the allowlist (place through PqFiles)"
    head -5 "$TMP/pw" | sed 's/^/    /'
fi
}

# 18. a UTF-8 byte order mark is dropped for small (read) and large (mmap'd,
# >= 64 KiB) files alike
j_bom() {
for pad in 0 70000; do
    {
        printf '\357\273\277int x = 1;\n'
        [ "$pad" -gt 0 ] && head -c "$pad" /dev/zero | tr '\0' ' ' && printf '\n'
    } >"$TMP/bom$pad.c"
    if "$CEREAL" check "$TMP/bom$pad.c" >"$TMP/bom.out" 2>&1 && [ ! -s "$TMP/bom.out" ]; then
        ok
    else
        bad "BOM file (pad $pad) is not accepted"
        head -3 "$TMP/bom.out" | sed 's/^/    /'
    fi
done
}

# 19. the edit builder: tests/fix/NAME.edits (`cereal fix --edits=F --diff`
# in that directory); stdout, stderr and exit status against NAME.expected
j_fix_edits() {
    for f in "$ROOT"/tests/fix/*.edits; do
        [ -f "$f" ] || continue
        n=$(basename "$f" .edits)
        (
            cd "$ROOT/tests/fix" || exit 9
            "$CEREAL" fix "--edits=$n.edits" --diff >"$TMP/fx.o" 2>"$TMP/fx.e" </dev/null
            rc=$?
            { cat "$TMP/fx.o"; echo "--- stderr"; cat "$TMP/fx.e"; echo "exit $rc"; }
        ) >"$TMP/fx.all"
        if cmp -s "$TMP/fx.all" "$ROOT/tests/fix/$n.expected"; then
            ok
        else
            bad "fix/$n"
            diff "$ROOT/tests/fix/$n.expected" "$TMP/fx.all" | head -10 | sed 's/^/    /'
        fi
    done
}

# 20. fix-it columns are physical bytes: a byte order mark, CRLF line ends and
# a file past 64 KiB (mmap'd) leave cereal's fix-its identical to gcc-13's
j_fixit_cols() {
FIXITCC=${FIXITCC:-gcc-13}
if command -v "$FIXITCC" >/dev/null 2>&1; then
    for pad in 0 70000; do
        for eol in '\n' '\r\n'; do
            {
                printf '\357\273\277int value;'"$eol"
                [ "$pad" -gt 0 ] && head -c "$pad" /dev/zero | tr '\0' ' ' &&
                    printf "$eol"
                printf 'int f(void)'"$eol"'{'"$eol"'\treturn valeu + 1'"$eol"'}'"$eol"
            } >"$TMP/fxbom.c"
            for t in g c; do
                [ $t = g ] && p=$FIXITCC || p=$CEREAL
                "$p" -fsyntax-only -fdiagnostics-parseable-fixits \
                    "$TMP/fxbom.c" 2>&1 >/dev/null </dev/null |
                    grep '^fix-it:' >"$TMP/fxbom.$t.fix"
            done
            if [ -s "$TMP/fxbom.g.fix" ] &&
                cmp -s "$TMP/fxbom.g.fix" "$TMP/fxbom.c.fix"; then
                ok
            else
                bad "fix-it columns (BOM, pad $pad, eol $eol) differ from $FIXITCC"
                diff "$TMP/fxbom.g.fix" "$TMP/fxbom.c.fix" | head -4 | sed 's/^/    /'
            fi
        done
    done
fi
}

# 21. cereal fix on files: tests/fix/NAME.sh (run by tests/fix_case.sh in a
# scratch directory) against NAME.expected, at -j1 and -j12 (the same output)
j_fix_cases() {
    for f in "$ROOT"/tests/fix/*.sh; do
        n=$(basename "$f" .sh)
        [ "$n" = lib ] && continue
        [ "$n" = unwritable ] && [ "$(id -u)" = 0 ] && continue   # root can write
        sh "$ROOT/tests/fix_case.sh" "$CEREAL" "$n" 1 >"$TMP/fc1" 2>&1
        sh "$ROOT/tests/fix_case.sh" "$CEREAL" "$n" 12 >"$TMP/fc12" 2>&1
        if cmp -s "$TMP/fc1" "$ROOT/tests/fix/$n.expected" &&
            cmp -s "$TMP/fc1" "$TMP/fc12"; then
            ok
        else
            bad "fix/$n (-j1 against golden, then -j1 against -j12)"
            diff "$ROOT/tests/fix/$n.expected" "$TMP/fc1" | head -10 | sed 's/^/    /'
            diff "$TMP/fc1" "$TMP/fc12" | head -6 | sed 's/^/    /'
        fi
    done
}

# 22. project index records (docs/B5_DESIGN.md 14.2, 14.4): `index-summary
# --dump` goldens (tests/index/*.cmd); two --cache runs write the same bytes
# (the records and the manifest name; the manifest holds timings); --check accepts them and rejects a truncated,
# bit-flipped, version-changed or foreign-build copy of each file
j_index() {
for t in "$ROOT"/tests/index/*.cmd; do
    exp=${t%.cmd}.expected
    (cd "$ROOT/tests/index" && sh "$t" "$CEREAL") >"$TMP/q" 2>&1
    if diff -u "$exp" "$TMP/q" >"$TMP/qd"; then
        ok
    else
        bad "index/$(basename "$t")"
        sed 's/^/    /' "$TMP/qd" | head -40
    fi
done
rm -rf "$TMP/ic1" "$TMP/ic2" "$TMP/ix"
(cd "$ROOT/tests/index" && "$CEREAL" index-summary --cache "$TMP/ic1" ok.c &&
    "$CEREAL" index-summary --cache "$TMP/ic2" ok.c) >"$TMP/ixo" 2>&1
if [ "$(grep -c '^ok ' "$TMP/ixo")" = 2 ] && diff -r "$TMP/ic1"/index/*/rec "$TMP/ic2"/index/*/rec >/dev/null; then
    ok
else
    bad "index/determinism (two cache writes: records differ)"; head -3 "$TMP/ixo"
fi
mkdir -p "$TMP/ix"
for f in $(find "$TMP/ic1" -type f \( -name '*.tu' -o -name '*.rec' -o -name '*.sys' \)); do
    n=$(basename "$f")
    if "$CEREAL" index-summary --check "$f" >/dev/null 2>&1; then ok; else bad "index/check accepts $n"; fi
    sz=$(wc -c <"$f")
    head -c $((sz / 2)) "$f" >"$TMP/ix/trunc"
    head -c 20 "$f" >"$TMP/ix/short"
    for v in trunc short flip ver bid; do
        [ -f "$TMP/ix/$v" ] || cp "$f" "$TMP/ix/$v"
    done
    # flip a payload byte, a version byte, a build-id byte
    for spec in flip:$((sz - 3)) ver:12 bid:17; do
        v=${spec%%:*} off=${spec##*:}
        b=$(od -An -tu1 -j "$off" -N1 "$f" | tr -d ' ')
        printf "$(printf '\%03o' $(( (b ^ 85) & 255 )))" |
            dd of="$TMP/ix/$v" bs=1 seek="$off" conv=notrunc 2>/dev/null
    done
    for v in trunc short flip ver bid; do
        if "$CEREAL" index-summary --check "$TMP/ix/$v" >/dev/null 2>&1; then
            bad "index/corrupt ($v) of $n accepted"
        else
            ok
        fi
    done
    rm -f "$TMP"/ix/*
done
}

# 22b. invalidation (B5_DESIGN 7, 8.2): `index-summary --stale` over a small
# generated project.  Each step edits the tree and lists what the cache has
# fresh; unit lines are `<why> <main file> [file]`.
j_stale() {
IP="$TMP/ip"
rm -rf "$IP"
mkdir -p "$IP/src" "$IP/inc" "$IP/sysinc"
its=0
iput() { # iput FILE TEXT: write it with a distinct old mtime (nothing racy)
    its=$((its + 1))
    printf "$2" >"$IP/$1"
    touch -d "2020-01-01 00:00:$(printf %02d $its)" "$IP/$1"
}
iput src/a.c '#include "h.h"\n#include "cfg.h"\nint a(void) { return H + CFG; }\n'
iput src/b.c '#include "h.h"\n#if __has_include("gen.h")\n#include "gen.h"\n#endif\n#include <s.h>\nint b(void) { return H + S; }\n'
iput sysinc/s.h '#define S 1\n'
iput inc/h.h '#define H 1\n'
iput inc/cfg.h '#define CFG 1\n'
cat >"$IP/compile_commands.json" <<EOF
[{"directory":"$IP","file":"src/a.c","command":"cc -Iinc -DX=1 -c src/a.c"},
 {"directory":"$IP","file":"src/b.c","command":"cc -Iinc -isystem sysinc -c src/b.c"},
 {"directory":"$IP","file":"src/a.c","command":"cc -Iinc -DX=2 -c src/a.c"}]
EOF
istale() { (cd "$IP" && "$CEREAL" index-summary --root "$IP" --compdb compile_commands.json \
    --cache "$IP/cache" --stale "$@" 2>&1 | sed "s,$IP/,,g" | sort | tr '\n' ';'); }
iwrite() { for e in "$@"; do (cd "$IP" && "$CEREAL" index-summary --root "$IP" \
    --compdb compile_commands.json --cache "$IP/cache" --entry "$e" >/dev/null 2>&1); done; }
icheck() { # icheck NAME EXPECTED [--records]
    got=$(istale ${3:+"$3"})
    if [ "$got" = "$2" ]; then ok; else bad "index/stale $1: got '$got' want '$2'"; fi
}
icheck new "new src/a.c;new src/a.c;new src/b.c;"
iwrite 0 1 2
icheck fresh "fresh src/a.c;fresh src/a.c;fresh src/b.c;"
touch -d 2021-01-01 "$IP/inc/h.h"
icheck touched "fresh src/a.c;fresh src/a.c;fresh src/b.c;"
iput inc/h.h '#define H 2\n'
icheck header "file src/a.c inc/h.h;file src/a.c inc/h.h;file src/b.c inc/h.h;"
iput inc/h.h '#define H 1\n'
icheck restored "fresh src/a.c;fresh src/a.c;fresh src/b.c;"
iput inc/cfg.h '#define CFG 2\n'
icheck cfg "file src/a.c inc/cfg.h;file src/a.c inc/cfg.h;fresh src/b.c;"
iput inc/cfg.h '#define CFG 1\n'
iput inc/gen.h '#define G 1\n'
icheck miss "fresh src/a.c;fresh src/a.c;miss src/b.c gen.h;"
rm "$IP/inc/gen.h"
iput .cereal 'lint = off\n'
icheck cereal-new "file src/a.c .cereal;file src/a.c .cereal;file src/b.c .cereal;"
rm -f "$IP/.cereal"
icheck cereal-gone "fresh src/a.c;fresh src/a.c;fresh src/b.c;"
# a flag change is a new unit; the old manifest is no longer listed
sed -i 's/-DX=2/-DX=3/' "$IP/compile_commands.json"
icheck flags "fresh src/a.c;fresh src/b.c;new src/a.c;"
iwrite 2
iput sysinc/s.h '#define S 2\n'
icheck sysheader "file src/b.c sysinc/s.h;fresh src/a.c;fresh src/a.c;"
iwrite 1
icheck rewritten "fresh src/a.c;fresh src/a.c;fresh src/b.c;"
# corruption: a chunk, a manifest and a record, each removed or damaged
find "$IP/cache" -name '*.sys' -exec rm {} +
icheck chunk-gone "fresh src/a.c;fresh src/a.c;lost src/b.c;"
iwrite 1
# b.c's manifest, named: the cache also holds the -DX=2 unit's, no longer listed (flags above), and the names are
# hashes of the temporary path, so the first one find lists was that orphan about one run in 30 (e3, 2026-12-02)
# shellcheck disable=SC2046
rm $(grep -lF "$IP/src/b.c" $(find "$IP/cache" -name '*.tu'))
icheck manifest-gone "fresh src/a.c;fresh src/a.c;new src/b.c;"
iwrite 0 1 2
rec=$(find "$IP/cache" -name '*.rec' | head -1)
printf 'x' >>"$rec"
icheck rec-ok "fresh src/a.c;fresh src/a.c;fresh src/b.c;"
got=$(istale --records | grep -c 'lost ')
if [ "$got" -ge 1 ]; then ok; else bad "index/stale damaged record not found lost"; fi
rm -rf "$IP/cache"
# a #include_next that finds nothing is a miss searched from the directory after
# the wrapper's, not from the first (else the wrapper resolves it: stale for ever)
IP="$TMP/ip2"
rm -rf "$IP"
mkdir -p "$IP/src" "$IP/w"
iput src/c.c '#include <w.h>\nint c;\n'
iput w/w.h '#include_next <w.h>\n'
iput .cereal 'lint = off\n'
cat >"$IP/compile_commands.json" <<EOF
[{"directory":"$IP","file":"src/c.c","command":"cc -Iw -c src/c.c"}]
EOF
iwrite 0
icheck include_next "fresh src/c.c;"
# and a miss that really does resolve later is still found
mkdir -p "$IP/v"
sed -i 's/-Iw -c/-Iw -Iv -c/' "$IP/compile_commands.json"
icheck flags-changed "new src/c.c;"
iwrite 0
icheck still-fresh "fresh src/c.c;"
iput v/w.h '#define V 1\n'
icheck later "miss src/c.c w.h;"
rm -rf "$IP/cache"
# a config file written between its snapshot and the options built from it (the
# fault site index-cfg-race) is not what the manifest recorded: the unit is stale
CEREAL_FAULT=index-cfg-race
export CEREAL_FAULT
iwrite 0
unset CEREAL_FAULT
icheck cfg-race "file src/c.c .cereal;"
rm -rf "$IP/cache"
}
# 22c. the scheduler (B5_DESIGN 8, 9, 13): proj_test.py drives `cereal lsp` over a
# generated project; one row per scenario (each has its own project and cache), passing on the script's exit status
proj_scs="restart invalidate cancel fault memory readers progress paths wsym takeover spin corrupt config evict private wpos xref rename configs badoverlay renamecfg renamehdr"
j_proj() { run_check "proj_test $1" python3 -P "$ROOT/tests/proj_test.py" "$CEREAL" "$1"; }
# 23. unit self-tests (hidden `selftest` subcommand), long chains and the --prove block, one job (they share rep)
j_selftest() {
for t in bdd pcq diag punct intarith fparith idxset srcmgr pqmap; do   # the table in src/main.c, less prove (needs z3, below)
    if "$CEREAL" selftest $t </dev/null; then ok; else bad "selftest $t"; fi
done
# long chains (a4): plain check is linear in a chain's length.  Quadratic walks made a one-line 16000-term else-if
# chain take 149 s and a 16000-term && 3.8 s (2026-12-02); these take about 0.1 s.  (An else-if chain overflows the
# parser's recursion near 14000 terms under ASan, 40000 plain: PARKED.md "Recursion depth outside the unit-height limit".)
rep() {                     # rep <n> <awk format>: printf the format for i = 1 .. n-1 (i passed twice); POSIX sh has no for ((;;))
    awk -v n="$1" -v f="$2" 'BEGIN { for (i = 1; i < n; i++) printf f, i, i }'
}
chain() {                   # chain <and|elif> <terms>: one function, one line
    case $1 in
    and) printf 'int f(int j){ return j'; rep $2 ' && j'; printf ';}\n' ;;
    elif) printf 'int f(int j){ if (j == 0) return 0;'; rep $2 ' else if (j == %d) return %d;'; printf ' return -1;}\n' ;;
    esac
}
for ch in "and 40000" "elif 8000"; do
    # shellcheck disable=SC2086
    chain $ch >"$TMP/chain.c"
    if timeout 5 "$CEREAL" check --target=x86_64-linux-gnu "$TMP/chain.c" >/dev/null 2>&1 </dev/null; then ok; else bad "long chain $ch: over 5 s or failed"; fi
done
# an allocation's length is read through alen (docs/PROVE_READBACK_PLAN.md, F2): a direct reader would see the entry length after a
# fresh store.  Only these files may name the entry field; the list can only shrink.
if grep -l 'len0' "$ROOT"/src/c/prove_*.[ch] | grep -v -e '/prove_int\.h$' -e '/prove_state\.c$' -e '/prove_run\.c$' | grep -q .; then bad "prove/len0 named outside prove_int.h, prove_state.c, prove_run.c"; else ok; fi
# z3 runs the block below; look where the census scripts install it too. A machine without it fails here unless
# CEREAL_NO_Z3=1 says to skip the block: the gate once skipped all of it silently, having no z3 on PATH (2026-12-07)
[ -x "$HOME/tools/z3/z3" ] && PATH=$HOME/tools/z3:$PATH
if [ "${CEREAL_NO_Z3:-}" = 1 ]; then
    echo "note: CEREAL_NO_Z3=1, the --prove tests are skipped"
elif ! command -v z3 >/dev/null 2>&1; then
    bad "z3 not found on PATH or in ~/tools/z3 (CEREAL_NO_Z3=1 skips the --prove tests)"
else   # the prover's term DAG and solver pipe (docs/PROVER_DESIGN.md)
    if "$CEREAL" selftest prove </dev/null; then ok; else bad "selftest prove"; fi
    # differential soundness check of the tiers against brute force (src/c/prove_fuzz.c); 200 goals, about 15 s; sweep more seeds by hand
    if "$CEREAL" selftest prove-fuzz 200 1 </dev/null; then ok; else bad "selftest prove-fuzz"; fi
    # --prove goldens (tests/prove): the report and exit status of `check --prove` on each file (docs/PROVE_OBLIGATIONS_DESIGN.md)
    cd "$ROOT/tests/prove"
    for f in *.c; do
        n=${f%.c}
        { "$CEREAL" check --target=x86_64-linux-gnu --prove "$f" 2>&1 </dev/null; echo "exit $?"; } >"$TMP/prove.out"
        if diff -u "$n.expected" "$TMP/prove.out" >"$TMP/prove.diff"; then ok; else bad "prove/$n"; sed 's/^/    /' "$TMP/prove.diff" | head -20; fi
    done
    # flag independence (docs/PROVE_STRUCT_COPY_PLAN.md, T2, T3): the split is the prove consumer's first step, so --dump-cfg, --verify-cfg
    # and --dump-asm leave struct_copy.c's and struct_call.c's verdict lines as the plain --prove run prints them
    vl='^[A-Za-z_0-9]+: (unsupported|[0-9]+ proved)'
    for sf in struct_copy.c struct_call.c; do
        "$CEREAL" check --target=x86_64-linux-gnu --prove $sf 2>&1 </dev/null | grep -E "$vl" >"$TMP/sc.base"
        for fl in --dump-cfg --verify-cfg --dump-asm; do
            "$CEREAL" check --target=x86_64-linux-gnu --prove $fl $sf 2>&1 </dev/null | grep -E "$vl" >"$TMP/sc.flag"
            if [ -s "$TMP/sc.base" ] && cmp -s "$TMP/sc.base" "$TMP/sc.flag"; then ok; else bad "prove/$sf: verdict lines under $fl differ from --prove alone"; fi
        done
    done
    # a void ?: lowers to no node: no node of the graph keeps a no-node kid (call_void_cond.c exited 139 under each flag, 2026-12-14);
    # the flags neither crash nor report a verifier finding, with and without --prove
    for fl in --dump-cfg --verify-cfg --dump-asm; do
        for pv in "" --prove; do
            "$CEREAL" check --target=x86_64-linux-gnu $pv $fl call_void_cond.c >"$TMP/vc.out" 2>&1 </dev/null
            st=$?
            if [ $st -ge 128 ]; then bad "prove/call_void_cond.c $pv $fl: exit $st"
            elif grep -q 'verify-cfg:' "$TMP/vc.out"; then bad "prove/call_void_cond.c $pv $fl: verifier finding"
            else ok; fi
        done
    done
    # one solver per run, started by the first goal (y2): array_member's 18 functions spawn z3 once, a file with no goal never;
    # the wrapper counts starts (n) and earlier solvers still alive at a start (live)
    Z=$TMP/z3spawn
    mkdir -p "$Z"
    cat >"$Z/z3" <<EOF
#!/bin/sh
for q in \$(cat "$Z/pids" 2>/dev/null); do kill -0 \$q 2>/dev/null && echo x >>"$Z/live"; done
echo \$\$ >>"$Z/pids"; echo x >>"$Z/n"
exec $(command -v z3) "\$@"
EOF
    chmod +x "$Z/z3"
    printf 'int id(int a) { return a; }\n' >"$Z/nogoal.c"
    for p in array_member.c:1 "$Z/nogoal.c:0"; do
        rm -f "$Z/n" "$Z/pids" "$Z/live"
        PATH="$Z:$PATH" "$CEREAL" check --target=x86_64-linux-gnu --prove "${p%:*}" >/dev/null 2>&1 </dev/null
        ns=$(cat "$Z/n" 2>/dev/null | wc -l)
        if [ "$ns" = "${p##*:}" ]; then ok; else bad "prove: ${p%:*} started z3 $ns times, want ${p##*:}"; fi
    done
    # a link run keeps every file's Checker to the end, so a file's solver closes when the file is done: two files, two
    # starts, and no earlier solver alive at the second
    printf 'int qa(int a, int b) { return a / b; }\n' >"$Z/la.c"
    printf 'int qb(int a, int b) { return a %% b; }\n' >"$Z/lb.c"
    rm -f "$Z/n" "$Z/pids" "$Z/live"
    PATH="$Z:$PATH" "$CEREAL" check --target=x86_64-linux-gnu --prove --eval-link --eval-sweep=24,1234 "$Z/la.c" "$Z/lb.c" >/dev/null 2>&1 </dev/null
    ns=$(cat "$Z/n" 2>/dev/null | wc -l); nl=$(cat "$Z/live" 2>/dev/null | wc -l)
    if [ "$ns" = 2 ] && [ "$nl" = 0 ]; then ok; else bad "prove --eval-link: z3 started $ns times (want 2), $nl alive at a start (want 0)"; fi
    # the memo's run tier (a1): a header function checked by two files of one run is solved once; the second file's queries,
    # proofs included, are answered from memory (the wrapper logs what z3 is sent; -j1, since -jN files may ask at once)
    Q=$TMP/z3q
    mkdir -p "$Q"
    cat >"$Q/z3" <<EOF
#!/bin/sh
tee -a "$Q/q" | $(command -v z3) "\$@"
EOF
    chmod +x "$Q/z3"
    printf 'static inline int hq(int a, int b) { return a / b; }\nstatic inline int hp(int a) { if (a > 0) return 10 / a; return 0; }\n' >"$Q/h.h"
    printf '#include "h.h"\nint qa(int x) { return x; }\n' >"$Q/qa.c"
    printf '#include "h.h"\nint qb(int x) { return x + 0; }\n' >"$Q/qb.c"
    for p in "$Q/qa.c" "$Q/qa.c $Q/qb.c"; do
        rm -rf "$Q/q" "$Q/memo"
        # shellcheck disable=SC2086
        PATH="$Q:$PATH" CEREAL_PROVE_MEMO="$Q/memo" "$CEREAL" check --target=x86_64-linux-gnu --prove -j1 $p >/dev/null 2>&1 </dev/null
        n=$(grep -c 'set-option :rlimit' "$Q/q" 2>/dev/null); echo "${n:-0}"    # queries; each solver's start-up probe has no rlimit
    done >"$Q/counts"
    if [ "$(sed -n 1p "$Q/counts")" = "$(sed -n 2p "$Q/counts")" ] && [ "$(sed -n 1p "$Q/counts")" -gt 1 ]; then ok
    else bad "prove: the memo's run tier: z3 asked $(tr '\n' ' ' <"$Q/counts")times for one file then two (want equal, over 1)"; fi
    # retained contracts (tests/prove_sum, docs/PROVE_CALLS_FIELDS_PLAN.md T5): `--prove --dump-sums` lists each function's contract
    cd "$ROOT/tests/prove_sum"
    for f in *.c; do
        n=${f%.c}
        { "$CEREAL" check --target=x86_64-linux-gnu --prove --dump-sums "$f" 2>&1 </dev/null; echo "exit $?"; } >"$TMP/prove.out"
        if diff -u "$n.expected" "$TMP/prove.out" >"$TMP/prove.diff"; then ok; else bad "prove_sum/$n"; sed 's/^/    /' "$TMP/prove.diff" | head -20; fi
    done
    cd "$ROOT"
    # deep trees (w1): one height per unit bounds every pass that recurses over the lowered tree (lowering, CFG, prover,
    # back end); a unit past it refuses and none crashes.  2000 levels stay inside the parser's own recursion (about 10000
    # plain, 4000-5000 under ASan's larger frames, 2026-12-02).
    # asg (alternating widths, so each level adds an implicit cast) is the deepest per level: it crashed --dump-asm at
    # height ~660 without the limit (2026-12-02); block counts one level per nesting (the if; the compound statement is
    # not counted, d1), so 200 nested blocks, past the standard's 127, must not refuse.  bare nests braces alone: a block
    # directly in a block counts (without that, 11000 levels crashed every pass, 2026-12-02).
    deep() {                # deep <shape> <levels>: one function whose tree is about <levels> deep
        printf 'int f(int j)\n{\n'
        case $1 in
        asg) printf '    long a; char b;\n    '; rep $((($2 - 1) / 2 + 1)) 'a = b = '; [ $(($2 % 2)) = 0 ] && printf 'a = '; printf 'j;\n    return j;\n' ;;
        left) printf '    return j'; rep $2 ' + j'; printf ';\n' ;;
        right) printf '    return '; rep $2 '(j + '; printf 'j'; rep $2 ')'; printf ';\n' ;;
        cond) printf '    return '; rep $2 'j ? j : '; printf 'j;\n' ;;
        block) rep $2 'if (j) {\n'; printf 'j++;\n'; rep $2 '}\n'; printf '    return j;\n' ;;
        bare) rep $2 '{\n'; printf 'j++;\n'; rep $2 '}\n'; printf '    return j;\n' ;;
        esac
        printf '}\n'
    }
    for sh in left right cond block bare asg; do
        low=120; case $sh in block|bare) low=200 ;; esac
        for lv in $low 2000; do
            deep $sh $lv >"$TMP/deep.c"
            for m in --prove --dump-asm --dump-cfg; do
                timeout 60 "$CEREAL" check --target=x86_64-linux-gnu $m "$TMP/deep.c" >"$TMP/deep.out" 2>&1 </dev/null
                st=$?
                if [ $st = 124 ]; then bad "deep/$sh/$lv$m: over 60 s"   # a hang (x1 T1's first asg 120 --prove) fails, not stalls
                elif [ $st -ge 128 ]; then bad "deep/$sh/$lv$m: exit $st"
                elif [ $lv = $low ] && grep -q 'nested deeper' "$TMP/deep.out"; then bad "deep/$sh/$lv$m: refused"
                elif [ $lv = 2000 ] && ! grep -q 'nested deeper' "$TMP/deep.out"; then bad "deep/$sh/$lv$m: not refused"
                else ok; fi
            done
        done
    done
    # wide functions (d1): the poison sets (prove_pois.c) take memory linear in the function, not nodes times cells.  8000
    # locals or field stores beside one call took 502 MB and 333 MB with per-node bit arrays, 32 MB and 28 MB answered on
    # demand (2026-12-05; the process alone is about 28 MB).  Peak RSS, so not under ASan, whose shadow memory it counts.
    # calls (h1): each call beside a sibling call makes a fresh array per field array, so a linear name lookup in ps_var
    # (prove_smt.c) made the run quadratic in variables (400 such calls over 200 fields ran past 5 minutes); the timeout pins it.
    if [ -z "${ASAN_OPTIONS:-}" ] && [ -x /usr/bin/time ]; then
        for sh in locals fields calls; do
            case $sh in
            locals) { printf 'int ext(int);\nint f(int n)\n{\n    int s = 0;\n'; rep 8000 '    int v%d = n + %d;\n'
                      rep 8000 '    s = s + v%d - %d;\n'; printf '    return s + ext(n);\n}\n'; } >"$TMP/wide.c" ;;
            fields) { printf 'int ext(int);\nstruct S {\n'; rep 8000 '    int f%d; /* %d */\n'; printf '};\nint g(struct S *p, int n)\n{\n'
                      rep 8000 '    p->f%d = n + %d;\n'; printf '    return ext(n);\n}\n'; } >"$TMP/wide.c" ;;
            calls) { printf 'int ext(int);\nstruct S {\n'; rep 300 '    int f%d; /* %d */\n'; printf '};\nint g(struct S *p, int n)\n{\n'
                     rep 300 '    p->f%d = ext(n) + ext(%d);\n'; printf '    return 0;\n}\n'; } >"$TMP/wide.c" ;;
            esac
            /usr/bin/time -f %M -o "$TMP/wide.rss" timeout 60 "$CEREAL" check --target=x86_64-linux-gnu --prove "$TMP/wide.c" \
                >"$TMP/wide.out" 2>&1 </dev/null
            st=$?; rss=$(tail -n 1 "$TMP/wide.rss")
            if [ $st != 0 ]; then bad "wide/$sh: exit $st (124: over 60 s)"
            elif ! grep -q ' 0 unsupported$' "$TMP/wide.out"; then bad "wide/$sh: not analysed (a refusal would skip seq_mark)"
            elif [ -z "$rss" ] || [ "$rss" -gt 100000 ]; then bad "wide/$sh: peak RSS ${rss:-unknown} kB over 100000"
            else ok; fi
        done
    fi
    # cereal's own code under --prove (g1; calls and fields, docs/PROVE_CALLS_FIELDS_PLAN.md T10): each file's proved and
    # not-proved goal counts must equal its row. A function that stops translating lowers "proved"; a new failure raises
    # "not proved"; a gain fails too until the row is updated, so the not-proved counts can only shrink. Known unproved:
    # hash.h's 1 is m61_mul's ensures (k1 in PARKED.md); check_int.h's 50 are counterexamples in header helpers without a
    # requires (34 bounds reads, 10 callee validity; 2026-12-07; its proved were 0 at the plan's base 5abf6cf; 34 since csymidx.h's cindex_ev_len, 2026-12-08;
    # 50 since ident_by_id, srcmgr_file and diag_mark_last translate, two bounds goals each, docs/PROVE_POINTEE_C1_PLAN.md, 2026-12-10;
    # 37 and 55 since a member's address is a window and its goals are counted, docs/PROVE_WINDOW_PLAN.md, 2026-12-12)
    while read -r f wp wn; do
        "$CEREAL" check --target=x86_64-linux-gnu --prove -Isrc "$f" >"$TMP/prove.out" 2>&1 </dev/null
        np=$(grep -c '^  .*not proved' "$TMP/prove.out")
        pg=$(grep '^  .* proved ' "$TMP/prove.out" | grep -vc 'not proved')
        if [ "$pg" = "$wp" ] && [ "$np" = "$wn" ]; then ok
        else bad "prove/self $f: $pg proved, $np not proved; the row says $wp, $wn"; fi
    done <<'EOF'
src/hash.h 19 1
src/c/prove_fuzz.c 18 0
src/c/check_int.h 37 55
EOF
fi
}
# POSIX guard: the gate runs `sh tests/run.sh` (dash), where a bashism aborts the script before its count; under bash it would pass unseen
j_posix() {
    command -v dash >/dev/null 2>&1 || return 0
    if dash -n "$ROOT/tests/run.sh"; then ok; else bad "run.sh: not POSIX sh (dash -n)"; fi
}
# size guard: no src/c/prove_*.c over 1000 lines (the last allowlist entry, prove_smt.c, went when its self-test moved out)
j_size() {
    for f in "$ROOT"/src/c/prove_*.c; do
        if [ "$(wc -l <"$f")" -le 1000 ]; then ok; else bad "size guard: ${f##*/} exceeds 1000 lines"; fi
    done
}
# creator check: an integer array (FArr) is made only in fa_ensure, which homes a window's lookups, and a pointer cell (kind = SK_CELL) only in
# scan_cells, so every creator sees a window's parent (docs/PROVE_OBLIGATIONS_DESIGN.md section 12, W1); judged by the enclosing function (the last line in column 0 that opens one)
j_creators() {
    if awk 'FNR == 1 { f = "" }
            /^[A-Za-z_].*\)$/ { f = $0 }
            /vec_push\(&?\(?[A-Za-z_]+->fa[,) ]/ && f !~ /fa_ensure\(/ { print FILENAME ":" FNR ": an FArr made in " f; bad = 1 }
            /kind *= *(\([a-z0-9_ ]+\))? *SK_CELL/ && f !~ /scan_cells\(/ { print FILENAME ":" FNR ": a cell made in " f; bad = 1 }
            END { exit bad }' "$ROOT"/src/c/prove_*.c "$ROOT"/src/c/prove_int.h; then ok; else bad "creator check: see above"; fi
}
# array-term check: a field array is read and written only through mem_sel and mem_put (and mem_unput, mem_put's inverse), which take an address (aaddr), so no access can
# index a class array by a bare element index (docs/PROVE_OBLIGATIONS_DESIGN.md section 14, A2); the term layer itself is exempt
j_arrayterms() {
    if for f in "$ROOT"/src/c/prove_*.[ch]; do case ${f##*/} in prove_smt.[ch] | prove_smt_test.c | prove_walk.c) ;; *) echo "$f" ;; esac; done |
        xargs awk 'FNR == 1 { f = "" }
            /^[A-Za-z_].*\(/ && !/;$/ { f = $0 }
            /PS_ARR2|PS_SEL|ps_store\(/ && f !~ /[ *](mem_sel|mem_put|mem_unput|farr_sort)\(Ctx/ { print FILENAME ":" FNR ": an array term built in " f; bad = 1 }
            END { exit bad }'; then ok; else bad "array-term check: see above"; fi
}
# 24. presence conditions (S1c fold): the hidden CEREAL_PCDUMP hook against
# tests/pc/NAME.pc; NAME.flags adds flags (host macros, a system directory),
# NAME.dump the hook words (default 1; "why" lists the cheapest ways to enable).
j_pc() {
cd "$ROOT/tests/pc"
for f in *.c; do
    n=${f%.c} fl= dw=1
    [ -f "$n.flags" ] && fl=$(cat "$n.flags")
    [ -f "$n.dump" ] && dw=$(cat "$n.dump")
    # shellcheck disable=SC2086
    CEREAL_PCDUMP=$dw "$CEREAL" lint $fl "$f" 2>&1 >/dev/null </dev/null |
        grep '^pc:' >"$TMP/pc.out"
    if diff -u "$n.pc" "$TMP/pc.out" >"$TMP/pc.diff"; then ok; else bad "pc/$n"; sed 's/^/    /' "$TMP/pc.diff" | head -20; fi
done
}

# The runner (docs/SUITE_JOBS_DESIGN.md 3): SUITE_JOBS tokens, one line each, in a FIFO on fd 3.  `row NAME CMD...`
# takes a token, then a wrapper runs CMD in an inner subshell (own TMP, counts and output, fd 3 closed) and, however
# that ended, prints the job line (and at once the output of a row that failed, so a hung or killed run still names its
# failures) and gives the token back.  A row with no r<k> did not finish and counts one failure.
SUITE_JOBS=${SUITE_JOBS:-4}
case $SUITE_JOBS in '' | *[!0-9]* | 0) echo "run.sh: SUITE_JOBS must be a number >= 1, not '$SUITE_JOBS'"; exit 2 ;; esac
mkfifo "$JD/tok"
exec 3<>"$JD/tok"
i=0
while [ "$i" -lt "$SUITE_JOBS" ]; do echo >&3; i=$((i + 1)); done
t0=$(date +%s.%N)
nrow=0
gfail=0
row() {
    row_name=$1
    shift
    # a row naming no command would pass with nothing checked
    command -v "$1" >/dev/null 2>&1 || { echo "FAIL: guard: row $row_name: no command $1"; gfail=$((gfail + 1)); return; }
    read -r _ <&3
    nrow=$((nrow + 1))
    echo "$1" >>"$JD/ran"
    (
        k=$nrow
        s=$(date +%s.%N)
        (
            exec 3>&-
            cd "$ROOT" || exit 1
            TMP=$JD/j$k
            mkdir -p "$TMP"
            pass=0 fail=0
            "$@"
            echo "$pass $fail" >"$JD/r$k"
        ) >"$JD/o$k" 2>&1 </dev/null
        e=$(date +%s.%N)
        if [ -f "$JD/r$k" ]; then read -r p f <"$JD/r$k"; r="$p passed, $f failed"; else f=1 r="0 passed, 1 failed, did not finish"; fi
        {
            awk -v n="$row_name" -v t0="$t0" -v s="$s" -v e="$e" -v r="$r" \
                'BEGIN { printf "job %s: start %.0f s, %.0f s, %s\n", n, s - t0, e - s, r }'
            if [ "$f" != 0 ]; then cat "$JD/o$k"; : >"$JD/shown$k"; fi
        } >"$JD/l$k"
        cat "$JD/l$k"
        echo >&3
    ) &
}

# The table, longest row first: the order of the ASan job lines in docs/runs.md 2026-12-08-l1-san-j4 (eval_lazy's
# four chain groups, 143-212 s, lead its list; the rows sum to about 1740 s there)
for g in $(sh "$ROOT/tests/eval_lazy.sh" --groups); do row "eval_lazy $g" j_eval_lazy "$g"; done
row sv j_sv
row check_goldens j_check_goldens
row asm_exec j_asm_exec
row par j_par
row parse_self j_parse_self
row selftest j_selftest
row poswrite j_poswrite
row eval j_eval
row fuzz_cells run_check "cell cache fuzz (random edits vs full rebuilds)" python3 "$ROOT/tests/fuzz_cells.py" "$CEREAL" "${FUZZ_N:-40}" "${FUZZ_SEED:-1}"
row lsp j_lsp
row fix_cases j_fix_cases
row diff j_diff
for sc in $proj_scs; do row "proj $sc" j_proj "$sc"; done
row deps j_deps
row fuzz_par run_check "parallel fuzz" python3 "$ROOT/tests/fuzz_par.py" "$CEREAL" "${FUZZ_N:-40}" "${FUZZ_SEED:-1}"
row graph j_graph
row eval_sweep j_eval_sweep
row query j_query
row fuzz_gcc j_fuzz_gcc
row lib_oracle j_lib_oracle
row solve j_solve
row parse_goldens j_parse_goldens
row stale j_stale
row symidx j_symidx
row ccdb j_ccdb
row index j_index
row eval_link j_eval_link
row eval_state j_eval_state
row fix_edits j_fix_edits
row fixit_cols j_fixit_cols
row graph_fuzz j_graph_fuzz
row jobs j_jobs
row halt j_halt
row lint j_lint
row errcases j_errcases
row layout j_layout
row summary j_summary
row options j_options
row rsp j_rsp
row tast j_tast
row cfg j_cfg
row builtin j_builtin
row bom j_bom
row pc j_pc
row posix j_posix
row size j_size
row creators j_creators
row arrayterms j_arrayterms
wait
k=1
while [ "$k" -le "$nrow" ]; do [ -f "$JD/shown$k" ] || cat "$JD/o$k"; k=$((k + 1)); done
# guards: no check runs in the main shell, every job is in the table, every row names a command (gfail, in row)
[ "$pass" = 0 ] && [ "$fail" = 0 ] || { echo "FAIL: guard: $pass passed, $fail failed in the main shell, outside any row"; pass=0 fail=1; }
fail=$((fail + gfail))
for j in $(sed -n 's/^\(j_[a-z0-9_]*\)() *{.*/\1/p' "$ROOT/tests/run.sh"); do
    grep -qx "$j" "$JD/ran" || { echo "FAIL: guard: $j is in no row"; fail=$((fail + 1)); }
done
k=1
while [ "$k" -le "$nrow" ]; do
    if [ -f "$JD/r$k" ]; then read -r p f <"$JD/r$k"; else p=0 f=1; fi
    pass=$((pass + p)) fail=$((fail + f))
    k=$((k + 1))
done
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
