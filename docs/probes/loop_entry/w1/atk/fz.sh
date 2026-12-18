#!/bin/bash
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
W=~/g2r4/x/w1; A=$W/atk; cd $A; rm -rf fzw fz_log.txt; mkdir -p fzw
BIN=$A/cereal
for s in $(seq 21 40); do
  BASE=$W/cereal_base taskset -c 0-4 nice -n 10 python3 -P tests/fuzz_loop.py $BIN 150 $s fzw/loop </dev/null >> fz_log.txt 2>&1
  echo "loop seed $s exit $?" >> fz_log.txt
done
for s in $(seq 9 16); do
  taskset -c 0-4 nice -n 10 python3 -P tests/fuzz_alias.py $BIN 40 $s fzw/alias </dev/null >> fz_log.txt 2>&1
  echo "alias seed $s exit $?" >> fz_log.txt
done
for s in $(seq 41 60); do
  taskset -c 0-4 nice -n 10 python3 -P ~/g2r4/x/sv_u/atk_u2/gen.py $s 60 fzw/gen$s $BIN $W/cereal_base </dev/null >> fz_log.txt 2>&1
  echo "gen seed $s exit $?" >> fz_log.txt
done
echo ALLDONE >> fz_log.txt
