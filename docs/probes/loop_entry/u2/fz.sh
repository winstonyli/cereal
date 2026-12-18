#!/bin/bash
# usage: fz.sh BIN : fuzz_loop seeds 1-20 (BASE=base for non-vacuity), then fuzz_alias seeds 1-8
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
U=~/g2r4/x/sv_u/u2; BIN=$(readlink -f $1); BASEB=$U/base/cereal
cd $U/t
rm -rf $U/fzw $U/fz_log.txt; mkdir -p $U/fzw
for s in $(seq 1 20); do
  BASE=$BASEB taskset -c 0-4 nice -n 10 python3 -P tests/fuzz_loop.py $BIN 150 $s $U/fzw/loop </dev/null >> $U/fz_log.txt 2>&1
  echo "loop seed $s exit $?" >> $U/fz_log.txt
done
for s in $(seq 1 8); do
  taskset -c 0-4 nice -n 10 python3 -P tests/fuzz_alias.py $BIN 40 $s $U/fzw/alias </dev/null >> $U/fz_log.txt 2>&1
  echo "alias seed $s exit $?" >> $U/fz_log.txt
done
echo ALLDONE >> $U/fz_log.txt
