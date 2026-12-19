export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
D=$HOME/g2r4/x/d1; A=$D/atk; cd $A
export BASE=$D/cereal_base
: > $A/fz.log
for s in $(seq 21 30); do mkdir -p $A/fw/l$s; echo "loop $s" >> $A/fz.log; taskset -c 0-5 nice -n 10 python3 -P tests/fuzz_loop.py $D/cereal_b 150 $s $A/fw/l$s </dev/null 2>&1 | tail -3 >> $A/fz.log; done
for s in $(seq 17 24); do mkdir -p $A/fw/a$s; echo "alias $s" >> $A/fz.log; taskset -c 0-5 nice -n 10 python3 -P tests/fuzz_alias.py $D/cereal_b 40 $s $A/fw/a$s </dev/null 2>&1 | tail -3 >> $A/fz.log; done
touch $A/fz.done
