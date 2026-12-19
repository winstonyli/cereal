export PATH=$HOME/tools/z3/usr/bin:$PATH
A=$HOME/g2r4/x/d1/atk; cd $A; : > g3.log
for s in $(seq 2 41); do taskset -c 0-5 nice -n 10 python3 -P gen3.py $s 100 $A/g3/x$s $HOME/g2r4/x/d1/cereal_b x86_64-linux-gnu </dev/null >> g3.log 2>&1; done
for s in $(seq 2 21); do taskset -c 0-5 nice -n 10 python3 -P gen3.py $s 100 $A/g3/a$s $HOME/g2r4/x/d1/cereal_b aarch64-linux-gnu </dev/null >> g3.log 2>&1; done
touch g3.done
