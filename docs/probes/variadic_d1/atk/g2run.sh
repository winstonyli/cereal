export PATH=$HOME/tools/z3/usr/bin:$PATH
A=$HOME/g2r4/x/d1/atk; cd $A; : > g2.log
for s in $(seq 2 31); do taskset -c 0-5 nice -n 10 python3 -P gen2.py $s 40 $A/g2/s$s $HOME/g2r4/x/d1/cereal_b </dev/null >> g2.log 2>&1; done
touch g2.done
