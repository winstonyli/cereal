# --prove on real code: what it refuses (run 2026-11-22-n1-corpus)

`cereal check --prove` over 166 files (`src/*.c`, `src/c/`, `src/lsp/`, `src/analysis/`, `tests/eval/`), commit 0d69ff6, no contracts, 343 s in all
(slowest file 7.3 s). Raw output: `%LOCALAPPDATA%\claude-runs\cereal\2026-11-22-n1-corpus` (`all.txt`, `files.tsv`); script `~/n1.sh` in WSL.
The corpus is the compiler itself plus small eval programs: struct-heavy, so it overstates the struct share for typical array code.

Result: 10663 functions. 10639 are refused at their first out-of-subset construct, 24 reach obligations (7 proved, 19 not proved
(sat): all are bounds writes or reads on pointer parameters with no `requires`, so the lengths are unconstrained; expected).

First refusal reason per function (top of the list):

| count | reason | home |
|---|---|---|
| 7645 | the pointer to a non-integer (struct and pointer-to-pointer parameters) | `PARKED.md` chunk heap row |
| 483 | an object of a type outside the subset | same |
| 473 | the intrin operation (atomics, builtins) | none |
| 461 | binary `&` (bit and); with `\|` 60, `^` 40, `~` 7: 568 bitwise | none |
| 344 | a load of a field | chunk heap |
| 194 | a store to a reg | none |
| 178 | a comparison or pointer used as a value | `PARKED.md` `?:` row |
| 126 | a call | none |
| 104 | a switch, computed goto or open block | none |

None of the refusals is index arithmetic: the Int tier's gaps (conversions, path facts into loops) do not show up here.
Cheapest next step by count: bitwise operators in the bit-vector tier. Largest: structs (a design change, see the chunk heap row).
