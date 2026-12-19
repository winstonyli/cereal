<!-- agent report, d1 attack, 2026-12-18; verbatim, paths are WSL ~/g2r4/x/d1 at the time -->

D1 ATTACK REPORT. No false proof attributable to the d1 change was found. Measured: about 275 hand-written probe functions, 36 fuzzer runs, a metamorphic sweep and two gcc-oracle fuzzers all came back clean. Two false proofs exist that base also produces; they are listed below as pre-existing.

SETUP (measured)
- ~/g2r4/x/d1/cereal_b is byte-identical to ~/cereal-s1/cereal (cmp). cereal_base is the HEAD binary.
- All attack work is in ~/g2r4/x/d1/atk: probes p1-p13.c, run.sh/cmp.py, variants.py, gen2.py, gen3.py.
- Probe sources are also in C:\Users\Winston Li\AppData\Local\Temp\claude\c8c23bbdd4301ba3\730a0456-c7bf-495c-92bf-e4ad997844de\scratchpad\d1atk.
- The checkout and ~/cereal-s1 were not edited. No git was run. No processes are left (checked with pgrep).

1. HAND PROBES (measured; ~275 functions, each run on base and new)
- Base refused nearly all of them. For every function that new fully proves (0 not proved, 0 unsupported) I read the source to decide whether the proof is true. Every one is true or conservative. The remaining claims in this report were not individually gcc-run, except where a result is marked "gcc-run".
- Variadic callees writing memory: through direct pointer args, `&s->a[0]`, a struct pointer, `%n`, `a+1`, a copy of the pointer, a pointer inside a struct (`s->p`, `s->next`), and a byte-cast pointer.
  - Calls in loops, loop conditions, loop increments, short-circuit, ternary and `if` conditions.
  - Nested variadic calls as arguments.
- Address-taken local scalars, globals, statics, pointer locals, function pointers, struct and union by value, float, double, long double, `__int128` and complex: all refused as unsupported (`addr operation`, `the global, static or function ...`, `pointer local`, and similar). A call forgets every memory object, so no memory fact survives it. These refusals are the same as before the change.
- Results: char, signed char, unsigned char, short, unsigned short, uint, long, ulong, llong, _Bool, enum, in both variadic and unprototyped form.
  - Ranges and sign are right (for example `10/(gc()+129)` is proved, `+128` is not).
  - `aarch64-linux-gnu` is respected for plain char (`(c>>7)^1` is proved on x86 and not proved on aarch64).
- Pointer results: aliasing a parameter, two results of one call node in a loop, results compared with a parameter, results with a `$len(return) >= 4` ensures, writes through the result. Verdicts match the non-variadic twin (w03/w04, w06, w08, w12, w14 are identical on base and new).
- Argument side effects and order (`x = 0`, `--x`, `a[0] = 0`, comma, `?:` assignment, `&&` assignment, 70-argument calls): all not proved when they should not be.
  - `vp("%d %d", 10/a[0], vp("%p", a))` is not proved, so the right-to-left evaluation of gcc is covered.
- Struct results through variadic and unprototyped callees (`*d = mkv(..)`, `struct R l = mku()`, `mkp(d)` given its own destination): no false proof.
- Contracts on variadic callees:
  - Before, after and in the definition; unprototyped-then-prototype order.
  - Call before the contract (`caller_before_v_bad`, `caller_hv_before_bad`): the contract is correctly not seen.
  - Extra arguments are refused (`cv_extra`, `rv2`).
  - Noreturn with `_Noreturn`, `__attribute__((noreturn))`, `__attribute__((__noreturn__))`, and with a contract.
- setjmp-like names (`setjmp`, `_setjmp`, `sigsetjmp`, `__sigsetjmp`) are all refused by `returns_twice`.

2. METAMORPHIC SWEEP (measured)
- variants.py rewrote every contract-free body-less prototype in the 88 tests/prove files that have one, as `(params, ...)` (V1) and as `()` where promotion-stable (V2). That gave 115 variants.
- No verdict changed except where a refusal disappeared:
  - null_arg v2 `a_struct`.
  - call_null_struct v2 `nul`: a NULL given to a struct pointer parameter is refused only when the callee is prototyped. An unprototyped callee drops the refusal, which is harmless because no contract is applied.
- Other differences in that run were variants the front end rejected (conflicting types or `...` placement), not prover differences.

3. FUZZERS, as asked (measured)
- fuzz_loop seeds 21-30 (150 each, BASE=cereal_base): `FALSE PROOFS: []` for all 10.
- fuzz_alias seeds 17-24 (40 each): `FALSE PROOFS: []` for all 8.

4. gcc-ORACLE FUZZERS I WROTE (measured)
- gen2.py: random functions mixing variadic and unprototyped calls with guarded uses, loops with invariants, and `cp(a)[k]` pointer results. Stubs scribble over every pointer argument and return random values; ASan is on.
  - 31 seeds x 40 functions (seeds 1-31): 348 fully proved functions (seed 1 gave 7; seeds 2-31 summed to 348 from g2.log, which does not include seed 1). None crashed.
- gen3.py: result-range fuzz. Guarded divisions over casts, masks and shifts of results of 18 variadic and unprototyped callees, with stubs returning edge values; UBSan marks overflow runs as excused.
  - 40 x86 seeds and 20 aarch64 seeds x 100 functions (60 runs): 2865 fully proved functions with goals. 0 crashes and 0 UB-excused.
  - Teeth check on seed 1: 26 of 60 functions crash under the oracle, and the 33 fully proved ones do not.

5. FALSE PROOFS FOUND: NONE BY d1. Two pre-existing (base gives the same), for the record
- K&R definition behind a contract (gcc-run: SIGFPE).
  - Repro (/home/winstonyli/g2r4/x/d1/atk/p9.c, fa.c):
    ```
    #pragma cereal ensures return == c
    int kr6(int c);
    int kr6(c) char c; { return c; }
    int fa_bad(void) { return 10 / (kr6(300) - 44); }
    ```
  - Base and new both report "1 proved".
  - The K&R definition is refused as a unit ("unsupported: K&R definition"), so the contract is never checked against the char truncation. Callers trust it ("callee contracts are trusted" in the banner).
- Returns-twice names are matched by name only.
  - `__builtin_setjmp`, a user wrapper (`mysetjmp`) and `swapcontext` are not in the `returns_twice` list. The pattern `x = 5; if (mysetjmp(env) == 0) { x = 0; helper(env); return 0; } return 10 / x;` reports no goal, so 0 not proved.
  - On base this is the same when the callee is prototyped.
  - `x` is indeterminate per the standard, so this is a definition-level caveat, not a d1 regression. Only the unprototyped `int setjmp();` is newly reachable, and it is refused.

6. WRONG REFUSALS AND IMPRECISION (all conservative)
- A variadic call forgets all memory objects, including parameter arrays and literal contents. So `a[0] = 5; printf("hi"); return 10 / a[0];` is not proved, and neither is `s = "abc"; vp("%s", s); 10/(s[1]-97)` (lit4_ok). Only register locals survive a call.
- Contracts with memory loads are unsupported ("a load through a pointer in a spec"). Extra arguments to a contract-bearing variadic callee are refused (cv_extra, rv2 recursion). `__builtin_printf`/`__builtin_va_*` and other `__builtin_*` intrinsics ("intrin operation") are unsupported.
- Loops with variadic calls need invariants, as for any call.

7. COVERAGE NOT REACHED
- Defined variadics that use `va_arg`: unsupported ("the va operation"), so their bodies were never proved.
- Callees that write globals, statics or address-taken locals: the prover refuses all of those, so I could not test the soundness of what it would assume.
- Indirect calls through function pointers: refused.
- Record, float or `__int128` through `...`: refused, not probed beyond the refusal messages.
- Real libc headers: `#include <stdio.h>` was never run, only hand-declared prototypes.
- The gen2 and gen3 oracles do not cover record arguments or K&R definitions. Unprototyped callees with contracts are unreachable by construction, so I could not attack them, as the implementer said.

DEVIATIONS
- I ran `python3 -P - </dev/null` and `python3 -P gen_many.py </dev/null` (nonexistent file) once each, both with stdin from /dev/null. They exited at once.
- One bare `cat > /tmp/s1.c` on the git-bash side hung on stdin. I stopped it with TaskStop.
- The fuzzers, probes and oracle runs all ran under `taskset -c 0-5 nice -n 10`, sometimes at the same time, so total busy threads stayed within the 6 allowed CPUs. All waits were condition loops with deadlines.