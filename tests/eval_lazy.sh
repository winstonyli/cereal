#!/bin/sh
# eval_lazy.sh CEREAL: the sweep reaches what the old fixed layout's budget lost
# (docs/LAZY_BLOBS_DESIGN.md).  tests/cfg_lazy/lazy_downcast.c is the shape of Lua's luaV_execute: a
# pointer cast to the larger struct it starts, and a pointer inside it that decides the result.  The
# sweep must print calls with the five results of lz_run past the first pointer (the first four result bytes, hex; -1, the call's NULL path, may or may not show and is left out).
# Each group below is independent, so they run in parallel (EVAL_LAZY_JOBS at a time, default 4; the file ran
# serially for 202 s under ASan).  `eval_lazy.sh CEREAL GROUP[:ARG]` runs one group; with no GROUP it runs them
# all and prints their output in order.  A group exits 1 on its first failure.  `eval_lazy.sh --groups` prints the
# list (tests/run.sh makes one row of each).
GROUPS_ALL="chain:7 chain:1 chaingcc chain:1234 solver downcast guard stop paralias list size selfptr igoto free realloc addr uninit"
if [ "${1:-}" = --groups ]; then echo "$GROUPS_ALL"; exit 0; fi
C=${1:?cereal binary}
D=$(cd "$(dirname "$0")" && pwd)
g_downcast() {
got=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 "$D/cfg_lazy/lazy_downcast.c" 2>/dev/null </dev/null |
    awk '$1 == "call" && $2 == "lz_run" && $4 == "=>" { print substr($5, 1, 8) }' | grep -v ffffffff | sort -u | tr '\n' ' ')
want="01000000 02000000 03000000 fdffffff feffffff "
if [ "$got" != "$want" ]; then
    echo "eval_lazy: lz_run results: got '$got', want '$want'"
    exit 1
fi
echo "eval_lazy: ok"
}
g_guard() {
# With the solver, lazy calls are solved too: lg_run's guard needs k[0] == 331, behind a pointer.
if command -v z3 >/dev/null 2>&1; then
    got=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 --eval-solve='z3 -in -smt2' "$D/cfg_lazy/lazy_guard.c" 2>/dev/null </dev/null |
        awk '$1 == "call" && $2 == "lg_run" && $4 == "=>" { print substr($5, 1, 8) }' | sort -u | tr '\n' ' ')
    case "$got" in
    *09000000*) ;;
    *) echo "eval_lazy: lg_run with the solver: got '$got', want 09000000 among them"; exit 1 ;;
    esac
    echo "eval_lazy: solver ok"
fi
}
g_stop() {
# Fixtures where the sweep must stop instead of differing from gcc: lazy_ptrbyte.c reads a stored pointer back through a
# char; lazy_ptrcopy.c copies part of one with memcpy; lazy_constwrite.c writes a static const object; lazy_overwrite.c sets a whole pointer slot as an integer (allowed).
for f in lazy_ptrbyte lazy_ptrcopy lazy_constwrite lazy_overwrite; do
    if ! sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/$f.c" >/dev/null 2>&1; then
        echo "eval_lazy: $f.c differs from gcc"
        exit 1
    fi
done
n=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 "$D/cfg_lazy/lazy_overwrite.c" 2>/dev/null </dev/null | grep -ac '^call lo_run .* =>')
if [ "$n" -lt 40 ]; then
    echo "eval_lazy: lazy_overwrite.c: the sweep ran too few calls of lo_run (the whole-slot store stopped them)"
    exit 1
fi
echo "eval_lazy: stop fixtures ok"
}
g_paralias() {
# Two pointer parameters subtracted: the retry makes the later one share the earlier, so every call finishes (11 of 24 without it).
sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_paralias.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_paralias.c differs from gcc"; exit 1; }
n=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 "$D/cfg_lazy/lazy_paralias.c" 2>/dev/null </dev/null | grep -ac '^call pa_run .* =>')
if [ "$n" -lt 24 ]; then
    echo "eval_lazy: lazy_paralias.c: only $n of 24 calls of pa_run finished (the parameter alias retry)"
    exit 1
fi
echo "eval_lazy: parameter alias ok"
}
g_list() {
# A walk over six list elements, each subtracted from one field of the head: one hint for the pointee size makes them all share
# (hints per cell stop at the fifth element: 17 of 200 calls finish without a hint for the size).
sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_list.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_list.c differs from gcc"; exit 1; }
n=$("$C" check --target=x86_64-linux-gnu --eval-sweep=200,1234 "$D/cfg_lazy/lazy_list.c" 2>/dev/null </dev/null | grep -ac '^call ll_run .* =>')
if [ "$n" -lt 180 ]; then
    echo "eval_lazy: lazy_list.c: only $n of 200 calls of ll_run finished (the size hint)"
    exit 1
fi
echo "eval_lazy: size hint ok (list)"
}
g_size() {
# Ten fields of one pointee size subtracted from an eleventh: one hint for the size makes them all share (a hint per cell or per offset
# stops at the ninth).  Calls whose one NULL lands on a pointer cell stop for good, so the count stays under 200.
sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_size.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_size.c differs from gcc"; exit 1; }
n=$("$C" check --target=x86_64-linux-gnu --eval-sweep=200,1234 "$D/cfg_lazy/lazy_size.c" 2>/dev/null </dev/null | grep -ac '^call sz_run .* =>')
if [ "$n" -lt 155 ]; then
    echo "eval_lazy: lazy_size.c: only $n of 200 calls of sz_run finished (the size hint)"
    exit 1
fi
echo "eval_lazy: size hint ok"
}
g_selfptr() {
# A cell drawn to share its own object (a pointer read as an int): the retry redraws the cell as a new blob (958 of 1000 finish without it).
sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_selfptr.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_selfptr.c differs from gcc"; exit 1; }
n=$("$C" check --target=x86_64-linux-gnu --eval-sweep=1000,1234 "$D/cfg_lazy/lazy_selfptr.c" 2>/dev/null </dev/null | grep -ac '^call sp_run .* =>')
if [ "$n" -lt 965 ]; then
    echo "eval_lazy: lazy_selfptr.c: only $n of 1000 calls of sp_run finished (the pointer-read retry)"
    exit 1
fi
echo "eval_lazy: pointer-read retry ok"
}
g_igoto() {
# A computed goto over drawn bytes (the dispatch of Lua's luaV_execute): the sweep follows it, so every call finishes, and gcc agrees.
sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_igoto.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_igoto.c differs from gcc"; exit 1; }
n=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 "$D/cfg_lazy/lazy_igoto.c" 2>/dev/null </dev/null | grep -ac '^call ig_run .* =>')
if [ "$n" -lt 24 ]; then
    echo "eval_lazy: lazy_igoto.c: only $n of 24 calls of ig_run finished (the computed goto)"
    exit 1
fi
echo "eval_lazy: computed goto ok"
}
g_solver() {
# Bytes read by memcpy are zero unless the solver sets them: with it, mc_eq's unequal edge and mc_const's equal edge are reached
# (without it the first always returns 1 and the second 0), and gcc agrees on the bytes it set.
if command -v z3 >/dev/null 2>&1; then
    sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_memcpy.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_memcpy.c differs from gcc"; exit 1; }
    out=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 --eval-solve='z3 -in -smt2' "$D/cfg_lazy/lazy_memcpy.c" 2>/dev/null </dev/null)
    for w in "mc_eq 00000000" "mc_const 01000000" "mc_init 01000000"; do
        set -- $w
        echo "$out" | awk -v f="$1" -v r="$2" '$1 == "call" && $2 == f && $4 == "=>" && substr($5, 1, 8) == r { found = 1 } END { exit !found }' ||
            { echo "eval_lazy: $1 with the solver never gave $2 (untyped reads of blob bytes are not symbolic)"; exit 1; }
    done
    echo "eval_lazy: untyped read ok"
    # Pointer offsets are the solver's too (D11): ps_win needs two pointers 4 to 7 bytes apart, ps_cell two cells 3 bytes apart;
    # the plain draws are whole 8-byte steps, so only a solver round gives 1.  gcc must agree on the offsets it set.
    EVAL_SWEEP_SOLVE='z3 -in -smt2' sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_ptrsolve.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_ptrsolve.c differs from gcc"; exit 1; }
    out=$("$C" check --target=x86_64-linux-gnu --eval-sweep=200,1234 --eval-solve='z3 -in -smt2' "$D/cfg_lazy/lazy_ptrsolve.c" 2>/dev/null </dev/null)
    for f in ps_win ps_cell; do
        echo "$out" | awk -v f="$f" '$1 == "call" && $2 == f && $4 == "=>" && substr($5, 1, 8) == "01000000" { found = 1 } END { exit !found }' ||
            { echo "eval_lazy: $f with the solver never gave 1 (pointer offsets are not the solver's)"; exit 1; }
    done
    echo "eval_lazy: pointer offset ok"
    # Whether a pointer cell is NULL is the solver's too (D11a): behind a guard that only a solved call passes, ns_null needs
    # NULL (1) and ns_deep needs NULL (1) and then a second cell that is NULL (4); gcc must agree on those calls.
    EVAL_SWEEP_SOLVE='z3 -in -smt2' sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_nullsolve.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_nullsolve.c differs from gcc"; exit 1; }
    out=$("$C" check --target=x86_64-linux-gnu --eval-sweep=200,1234 --eval-solve='z3 -in -smt2' "$D/cfg_lazy/lazy_nullsolve.c" 2>/dev/null </dev/null)
    for w in "ns_null 01000000" "ns_deep 01000000" "ns_deep 04000000"; do
        set -- $w
        echo "$out" | awk -v f="$1" -v r="$2" '$1 == "call" && $2 == f && $4 == "=>" && substr($5, 1, 8) == r { found = 1 } END { exit !found }' ||
            { echo "eval_lazy: $1 with the solver never gave $2 (whether a pointer is NULL is not the solver's)"; exit 1; }
    done
    echo "eval_lazy: pointer null ok"
    # A computed goto through a table (symbolic table read): the table read is symbolic and the solver asks which index reaches the
    # label no call has gone to; gt_run's handler is 1 of 256 entries and needs p[1] == 0x5a as well.  gcc must agree.
    EVAL_SWEEP_SOLVE='z3 -in -smt2' sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_gototab.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_gototab.c differs from gcc"; exit 1; }
    out=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 --eval-solve='z3 -in -smt2' "$D/cfg_lazy/lazy_gototab.c" 2>/dev/null </dev/null)
    echo "$out" | awk '$1 == "call" && $2 == "gt_run" && $4 == "=>" && substr($5, 1, 8) == "01000000" { found = 1 } END { exit !found }' ||
        { echo "eval_lazy: gt_run with the solver never gave 1 (a table read is not symbolic, or the goto does not ask for its labels)"; exit 1; }
    echo "eval_lazy: goto table ok"
    # A table of 257 entries read at a loaded byte plus one (a ctype table): over the cap it is read concretely and the flag edge is
    # never asked.  gcc must agree.
    EVAL_SWEEP_SOLVE='z3 -in -smt2' sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_tab257.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_tab257.c differs from gcc"; exit 1; }
    out=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 --eval-solve='z3 -in -smt2' "$D/cfg_lazy/lazy_tab257.c" 2>/dev/null </dev/null)
    echo "$out" | awk '$1 == "call" && $2 == "tb_run" && $4 == "=>" && substr($5, 1, 8) == "01000000" { found = 1 } END { exit !found }' ||
        { echo "eval_lazy: tb_run with the solver never gave 1 (a table of 257 entries is not read symbolically)"; exit 1; }
    echo "eval_lazy: table 257 ok"
fi
}
g_free() {
# A function that frees what the sweep drew (a lazy blob is never freed, on either side): every call finishes.
for fn in lf_run lf_twice lf_own; do
    n=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 "$D/cfg_lazy/lazy_free.c" 2>/dev/null </dev/null | grep -ac "^call $fn .* =>")
    if [ "$n" -lt 24 ]; then
        echo "eval_lazy: lazy_free.c: only $n of 24 calls of $fn finished (free of a lazy blob)"
        exit 1
    fi
done
echo "eval_lazy: lazy free ok"
sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_free.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_free.c differs from gcc"; exit 1; }
echo "eval_lazy: lazy free agrees with gcc"
}
g_realloc() {
# A function that reallocs what the sweep drew (a lazy blob grows in place and the pointer stays, on either side): every call finishes.
for fn in lr_grow lr_twice lr_own; do
    n=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 "$D/cfg_lazy/lazy_realloc.c" 2>/dev/null </dev/null | grep -ac "^call $fn .* =>")
    if [ "$n" -lt 24 ]; then
        echo "eval_lazy: lazy_realloc.c: only $n of 24 calls of $fn finished (realloc of a lazy blob)"
        exit 1
    fi
done
echo "eval_lazy: lazy realloc ok"
sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_realloc.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_realloc.c differs from gcc"; exit 1; }
echo "eval_lazy: lazy realloc agrees with gcc"
}
g_addr() {
# A pointer into a lazy blob read as an integer has a fixed address on both sides (docs/LAZY_ADDR_DESIGN.md): the calls finish.
# An integer turned back into a pointer and dereferenced stops (a NULL draw still finishes, so la_ctl is the count to stay under).
la_n() { "$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 "$D/cfg_lazy/lazy_addr.c" 2>/dev/null </dev/null | grep -ac "^call $1 .* =>"; }
for fn in la_align la_diff la_hash la_ctl la_neg; do
    n=$(la_n $fn)
    if [ "$n" -lt 24 ]; then
        echo "eval_lazy: lazy_addr.c: only $n of 24 calls of $fn finished (address as an integer)"
        exit 1
    fi
done
la_stops() { "$C" check --target=x86_64-linux-gnu --eval-sweep=24,1234 "$D/cfg_lazy/lazy_addr.c" 2>/dev/null </dev/null | grep -ac "^call $1 .* unsupported $2"; }
for fn in la_back la_pun la_eq la_re; do
    n=$(la_n $fn)
    s=$(la_stops $fn "[a-z ]*model address")
    if [ "$n" -ge 24 ] || [ "$s" -lt 1 ]; then
        echo "eval_lazy: lazy_addr.c: $fn finished $n calls and stopped $s on a model address (want a stop on one, and fewer than 24 finished)"
        exit 1
    fi
done
n=$(la_n la_own)
s=$(la_stops la_own "address as an integer")
if [ "$n" -ne 0 ] || [ "$s" -lt 1 ]; then
    echo "eval_lazy: lazy_addr.c: la_own finished $n calls and stopped $s on an address as an integer (the function own block stays unsupported)"
    exit 1
fi
# the lib oracle (tests/eval_sweep.sh, EVAL_SWEEP_LIB=1) counts the calls that stopped, by reason
h=$(EVAL_SWEEP_LIB=1 EVAL_SWEEP_LINK=1 EVAL_SWEEP_N=24 sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_addr.c" 2>&1 | grep -c ": stops: [0-9]* unsupported .*model address")
if [ "$h" -lt 2 ]; then
    echo "eval_lazy: lazy_addr.c: the lib oracle printed $h stop-reason lines for a model address (want at least 2)"
    exit 1
fi
echo "eval_lazy: lazy address ok"
sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_addr.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_addr.c differs from gcc"; exit 1; }
echo "eval_lazy: lazy address agrees with gcc"
}
g_uninit() {
# uninitialised bytes copied into the state: both sides see zero (the gcc driver zero-initialises its stack)
sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_uninit.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_uninit.c differs from gcc"; exit 1; }
echo "eval_lazy: lazy uninit agrees with gcc"
}
# a chain of self-links ends at a fixed depth (LCHAIN in src/c/eval_run.c): an unbounded walk down it finishes, and agrees with gcc
# (seed 1234: 8 of 24 finished without the rule, 18 with it; seeds 1 and 7 gave 17 and 16; the rest are share draws that close the
# chain into a cycle: the step limit.  The bound 14 leaves slack for a draw-stream change; it does not pin LCHAIN.)
g_chain() { # g_chain SEED
    s=$1
    n=$("$C" check --target=x86_64-linux-gnu --eval-sweep=24,$s "$D/cfg_lazy/lazy_chain.c" 2>/dev/null </dev/null | grep -ac '^call lc_up .* =>')
    if [ "$n" -lt 14 ]; then
        echo "eval_lazy: lazy_chain.c: only $n of 24 calls of lc_up finished on seed $s (the chain of self-links must end)"
        exit 1
    fi
    echo "eval_lazy: lazy chain seed $s ok"
}
g_chaingcc() {
sh "$D/eval_sweep.sh" "$C" "$D/cfg_lazy/lazy_chain.c" >/dev/null 2>&1 || { echo "eval_lazy: lazy_chain.c differs from gcc"; exit 1; }
echo "eval_lazy: lazy chain agrees with gcc"
}
if [ -n "${2:-}" ]; then "g_${2%%:*}" "${2#*:}"; exit $?; fi
O=$(mktemp -d "${TMPDIR:-/tmp}/eval_lazy.XXXXXX") || exit 1
trap 'rm -rf "$O"' EXIT
# shellcheck disable=SC2086
printf '%s\n' $GROUPS_ALL | xargs -P "${EVAL_LAZY_JOBS:-4}" -I{} sh -c 'sh "$1" "$2" "$3" >"$4/$3.out" 2>&1 || touch "$4/$3.bad"' _ "$0" "$C" {} "$O"
rc=0
for g in $GROUPS_ALL; do
    cat "$O/$g.out"
    [ -e "$O/$g.bad" ] && rc=1
done
exit $rc
