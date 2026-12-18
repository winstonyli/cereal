#!/bin/bash
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
W=~/g2r4/x/w1; cd ~/cereal-s1; mkdir -p $W/fzm
for s in 1 2 3 4 5; do
  BASE=$W/cereal_base taskset -c 0-5 nice -n 10 python3 -P tests/fuzz_loop.py $W/cereal_mut 150 $s $W/fzm/loop </dev/null >> $W/fzm_log.txt 2>&1
  echo "mut loop seed $s exit $?" >> $W/fzm_log.txt
done
echo MUTDONE >> $W/drive.log
