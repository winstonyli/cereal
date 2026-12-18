#!/bin/bash
# usage: fz2.sh BIN FIRSTSEED : fuzz_loop seeds FIRSTSEED-20 on cpus 0-4 (after the one running ends), fuzz_alias seeds 1-8 on cpu 5 at once
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
U=~/g2r4/x/sv_u/u2; BIN=$(readlink -f $1); BASEB=$U/base/cereal
cd $U/t
( for s in $(seq 1 8); do
    taskset -c 5 nice -n 10 python3 -P tests/fuzz_alias.py $BIN 40 $s $U/fzw/alias </dev/null >> $U/fz_alias_log.txt 2>&1
    echo "alias seed $s exit $?" >> $U/fz_alias_log.txt
  done; echo ALIASDONE >> $U/fz_alias_log.txt ) &
while pgrep -f "fuzz_loop.py $BIN 150 $(( $2 - 1 )) " >/dev/null; do sleep 5; done
for s in $(seq $2 20); do
  BASE=$BASEB taskset -c 0-4 nice -n 10 python3 -P tests/fuzz_loop.py $BIN 150 $s $U/fzw/loop </dev/null >> $U/fz_log.txt 2>&1
  echo "loop seed $s exit $?" >> $U/fz_log.txt
done
echo LOOPDONE >> $U/fz_log.txt
wait
