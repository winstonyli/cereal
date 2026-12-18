#!/bin/bash
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
cd ~/g2r4/x/sv_u/atk_u1/a
for s in $(seq 21 40); do
  BASE=$HOME/g2r4/x/sv_u/atk_u1/base/cereal taskset -c 0-5 nice -n 10 python3 -P tests/fuzz_loop.py ./cereal 150 $s ../fzw </dev/null > ../fz_$s.txt 2>&1; echo "exit $?" >> ../fz_$s.txt
done
for s in $(seq 9 16); do
  taskset -c 0-5 nice -n 10 python3 -P tests/fuzz_alias.py ./cereal 40 $s ../faw </dev/null > ../fa_$s.txt 2>&1; echo "exit $?" >> ../fa_$s.txt
done
echo ALLDONE > ../fz_done
