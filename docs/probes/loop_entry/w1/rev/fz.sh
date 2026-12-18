#!/bin/bash
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
R=~/g2r4/x/w1/rev; W=~/g2r4/x/w1
cd $R; rm -rf $R/fz; mkdir -p $R/fz; : > $R/fz_log.txt
for s in $(seq 21 36); do
  BASE=$W/cereal_base taskset -c 0-5 nice -n 10 python3 -P tests/fuzz_loop.py $R/cereal 150 $s $R/fz/loop </dev/null >> $R/fz_log.txt 2>&1
  echo "loop seed $s exit $?" >> $R/fz_log.txt
done
echo ALLDONE >> $R/fz_log.txt
