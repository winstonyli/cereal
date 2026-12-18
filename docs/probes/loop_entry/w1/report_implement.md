<!-- agent report, wf_f4b1dd22-0ff implement, 2026-12-17; verbatim, paths are WSL ~/g2r4/x/w1 at the time -->

w1 (N1 frame + structural back-edge guard) is built and verified, but it needed four changes outside the brief (D1–D4 below). The final build passes `make test` ("2780 passed, 0 failed"), all 208 goldens, the corpus (identical to le_t1), 20 fuzz_loop seeds and 8 fuzz_alias seeds with no false proof. Nothing is committed.

## Diff stat (checkout, uncommitted)
Tracked files:
```
 src/c/prove_int.h                   | 13 +++++++---
 src/c/prove_run.c                   | 52 +++++++++++++++++++++++++++----------
 src/c/prove_state.c                 | 19 ++++++++++++++
 src/c/prove_vc.c                    |  2 +-    (field_base exported)
 tests/prove/loop_carry.c            |  4 +--
 tests/prove/loop_entry_adv.c        |  4 +--
 tests/prove/loop_entry_adv.expected | 17 +++++-------
 tests/run.sh                        |  4 +--
```
New files:
- `src/c/prove_frame.c` (175 lines)
- `tests/prove/loop_frame.c`
- `tests/prove/loop_frame.expected`

`PARKED.md` and `docs/PROVE_LOOP_ENTRY_PLAN.md` also show as modified in `git status`. Those changes are not mine; I left them alone.

## Design as built
- **`prove_run.c`**:
  - `loop_stores` gained an `LS_HARD` bit for a call or an unknown-target store.
  - `loop_nodes` was split out of `loop_stores`.
  - `region_start` does a warm-up pass of `frame_mem` before the watermark `wm` (the PS_VAR index taken just before the fresh cells are made). It then frees every cell except the frame-eligible FArr cells (`st[i] == LS_FRESH`, no HARD or STALE), which get `frame_mem` or fall back to `cell_fresh`.
  - `head_save` sets `keep[i] = 2` for a cell with a frame.
  - `arrive` checks keep 2 with `frame_held` and keeps the old term-equality test for keep 1.
- **`prove_int.h`**:
  - `HeadRef` gained `fr` and `nfr`, the per-cell frame address lists. `Addr` moved above it.
  - Declarations for `frame_mem`, `frame_held` and `mem_unput`.
- **`prove_frame.c`**:
  - `new_var`, `inv_tree` (the syntactic whitelist), `same_term`, `inv_addr` (evaluates the address once on a scratch copy, rolls back, and rejects any PS_VAR at or above `wm`), and `frame_mem`, which returns the arrival memory with each distinct address holding a fresh value and records the addresses in `HeadRef`.
  - `frame_held(x, h, c, m)`, the guard. It accepts `h->v[c]` itself, an ite of two accepted memories, or `mem_put(accepted, frame address, v)`. Successes are memoized in a `PsSet`.
- **`prove_state.c`**: `mem_unput(x, m, &base, &addr)`, the inverse of `mem_put`. It reads the class shape (`store(M, slot, store(sel(M, slot), idx, v))`) before the plain shape.
- No getenv switches and no debug output remain.

## Deviations from the brief
- **D1: terms are not hash-consed.** `mk()` in `prove_smt.c` pushes a new node every time, so two `bv0` constants have different ids and `==` never matched. My first guard build refused obj_loop, loop_entry, unseq_reg, struct_copy and loop_carry. Addresses are now compared with a structural `same_term`, which compares a variable by its index. The memory base is still compared by id, which is sound because it is the same node.
- **D2: new file `prove_frame.c`.** The code could not stay in `prove_run.c`: it reached 1039 lines and `make test` has a 1000-line size guard.
- **D3: allowlist edit in `tests/run.sh`.** The array-term check refused a `PS_SEL` mention outside `mem_sel` and `mem_put`. I added `mem_unput` to that allowlist and to its comment, since it is `mem_put`'s inverse and lives beside it.
- **D4: `loop_carry.c` edit.** With the frame, `q10_bad` became fully proved, and that proof is sound: it stores `a[1]` and the ensures speaks of `a[0]`. I changed its second loop to `a[j & 1] = 0` and fixed its comment, so it still tests a whole-memory free. `loop_carry.expected` is unchanged.
- **D5: w1_bad and w2_bad dropped from `loop_frame.c`.** They are the char and short views of an int array, and both are `unsupported` (pointer arithmetic with another element size) on base and on w1, so they never reach a loop. That leaves 46 functions: 35 `_bad` and 11 `_ok`. The `_ok` function f2_ok is documented in the header as not fully proved, because the bounds of a call's result stay open.

## Numbers
- **Goldens (all 208, pinned, pg.sh style):**
  - Every one matches its `.expected`.
  - `loop_entry_adv.expected` verdict changes (ignoring :line:col): only pe4_ok, st15_ok and w4_ok, each 3 proved + 1 not proved to 4 proved + 0 not proved.
  - One witness-only 'with' line changed, in al1_ok.
  - The `loop_entry_adv.c` header gap line now lists only al1_ok, with its cause and a pointer to PARKED.md.
- **loop_frame.c against base:** 10 `_ok` functions gain a proof (f2_ok gains 1 goal); no `_bad` function is fully proved and there is no back-edge refusal.
- **Full suite:** `make test` ends "2780 passed, 0 failed".
  - An earlier run failed 2 checks (size guard, array-term check); D2 and D3 fix them.
- **seq_pois refusals:** no new "a loop changes a cell the loop scan missed" in the goldens, the corpus, or the 20 fuzz seeds.
- **Corpus (flock held, w1 against le_t1):**
  - Tuple (3777, 1372, 1164, 377, 4318, 6217) on both sides.
  - Changed verdict lines: 0. No regressions, no gains, 0 new refusals.
  - Wall 95 s.
- **fuzz_loop seeds 1-20 (150 functions each, BASE = HEAD binary):** all exit 0, FALSE PROOFS empty on every seed, gained totals 30 (sum of the per-seed gained counts).
- **fuzz_alias seeds 1-8 (40 bodies):** all exit 0, no false proof.

## Cut c4 (delete `inv_tree`, keep the watermark): not kept
- The guard turns `m1_bad` in `loop_frame.c` into a refusal; all other goldens are unchanged.
- Corpus: tuple (3777, 1371, 1163, 377, 4308, 6197), 23 changed verdict lines, and 3 new refusals.
- It loses proofs in `compute_parents` (`src_c_check.c`) and changes the `index_check_graph` message.
- So `inv_tree` stays in. Without it the guard turns a whole-fresh fallback into a refusal and does not recover the proofs.

## Non-vacuity mutant
The mutant is a copy of the tree in which `inv_addr` accepts every address (no whitelist, no watermark).
- **What the guard caught:** `loop_frame.c` refuses n2_bad, k2_bad, m1_bad and p3_bad, and `loop_entry_adv.c` refuses st13_bad.
- **What it missed:** two false proofs, `mc_bad` (`loop_frame.c:241`, divisor) and `s2_bad` (`loop_frame.c:396`, divisor).
  - Their frame address mentions the loop's own head variable, so the end-of-iteration address equals the frame address and the guard accepts it.
  - So the watermark is load-bearing, and the guard covers only the whitelist.
- **fuzz_loop seeds 1-5 on the mutant:** no false proofs; refusals by the guard in seeds 3, 4 and 5 (6, 4 and 4 lines).
  - The fuzzer does not catch the mutant's missed cases; `loop_frame.c` does, via `mc_bad` and `s2_bad`.

## Not done
I removed no tunables or docs, and wrote no PARKED or plan text.

Scratch files are in WSL `~/g2r4/x/w1`. They include `cereal_base`, `cereal_w1`, `cereal_c4`, `cereal_mut`, `co_w1`, `co_c4`, the fuzz logs and `drive.log`. No processes are left running.

Checkout files: `C:\Users\Winston Li\Documents\GitHub\cereal\src\c\prove_run.c`, `prove_frame.c`, `prove_state.c`, `prove_int.h`, `prove_vc.c`; tests under `C:\Users\Winston Li\Documents\GitHub\cereal\tests\prove\` and `tests\run.sh`.
