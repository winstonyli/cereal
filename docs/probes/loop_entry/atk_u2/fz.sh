#!/bin/bash
# fuzz_loop seeds 21-40 (BASE=base binary), fuzz_alias seeds 9-16, against n2
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
A=~/g2r4/x/sv_u/atk_u2; BIN=$A/cereal_n2; BASEB=$A/cereal_base
cd $A/t
rm -rf $A/fzw $A/fz_log.txt; mkdir -p $A/fzw
for s in $(seq 21 40); do
  BASE=$BASEB taskset -c 0-4 nice -n 10 python3 -P tests/fuzz_loop.py $BIN 150 $s $A/fzw/loop </dev/null >> $A/fz_log.txt 2>&1
  echo "loop seed $s exit $?" >> $A/fz_log.txt
done
for s in $(seq 9 16); do
  taskset -c 0-4 nice -n 10 python3 -P tests/fuzz_alias.py $BIN 40 $s $A/fzw/alias </dev/null >> $A/fz_log.txt 2>&1
  echo "alias seed $s exit $?" >> $A/fz_log.txt
done
echo ALLDONE >> $A/fz_log.txt
