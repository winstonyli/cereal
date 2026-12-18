#!/bin/bash
cd ~/g2r4/x/sv_u/atk_u2; rm -f gl.txt
for s in $(seq 5 40); do taskset -c 5-7 nice -n 10 python3 -P gen.py $s 80 gw/s$s $PWD/cereal_n2 $PWD/cereal_base </dev/null >> gl.txt 2>&1; done
echo ALLDONE >> gl.txt
