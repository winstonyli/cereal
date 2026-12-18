#!/bin/bash
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
W=~/g2r4/x/w1; cd $W
corp() { # name bin
  rm -rf $W/co_$1; mkdir -p $W/co_$1; export BIN=$W/$2 OUT=$W/co_$1; s=$(date +%s)
  flock ~/g2r4/r1/corpus.lock bash ~/g2r4/r6/s/corprun.sh
  echo "$1 wall $(( $(date +%s)-s ))s files $(ls $W/co_$1 | wc -l)" >> $W/drive.log
}
echo START >> $W/drive.log
corp w1 cereal_w1
cd ~/cereal-s1 && taskset -c 0-5 nice -n 10 make test -j6 > $W/make_test.log 2>&1; echo "make test exit $?" >> $W/drive.log
cd ~/cereal-s1
rm -rf $W/fzw; mkdir -p $W/fzw
for s in $(seq 1 20); do
  BASE=$W/cereal_base taskset -c 0-5 nice -n 10 python3 -P tests/fuzz_loop.py $W/cereal_w1 150 $s $W/fzw/loop </dev/null >> $W/fz_log.txt 2>&1
  echo "loop seed $s exit $?" >> $W/fz_log.txt
done
for s in $(seq 1 8); do
  taskset -c 0-5 nice -n 10 python3 -P tests/fuzz_alias.py $W/cereal_w1 40 $s $W/fzw/alias </dev/null >> $W/fz_log.txt 2>&1
  echo "alias seed $s exit $?" >> $W/fz_log.txt
done
echo ALLDONE >> $W/drive.log
