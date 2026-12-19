#!/bin/bash
# run.sh file.c : run base and new, print per-function summary diff
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
D=$HOME/g2r4/x/d1; f=$1; b=$(basename $f .c)
cd $D/atk
for v in base b; do
  taskset -c 0-5 nice -n 10 $D/cereal_$v check --target=x86_64-linux-gnu --prove $f </dev/null > $b.$v.out 2>&1; echo "exit $?" >> $b.$v.out
done
python3 -P cmp.py $b </dev/null
