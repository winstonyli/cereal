#!/bin/bash
# usage: fz3.sh CPU SEEDS... : fuzz_alias on cereal_cong with U2_CONG=1, one process on one cpu
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO= U2_CONG=1
U=~/g2r4/x/sv_u/u2; BIN=$U/cereal_cong; cpu=$1; shift
cd $U/t
for s in "$@"; do
  taskset -c $cpu nice -n 10 python3 -P tests/fuzz_alias.py $BIN 40 $s $U/fzw/aliascong </dev/null >> $U/fz_cong_log.txt 2>&1
  echo "cong alias seed $s exit $?" >> $U/fz_cong_log.txt
done
echo "DONE cpu $cpu" >> $U/fz_cong_log.txt
