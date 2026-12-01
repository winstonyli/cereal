#!/bin/bash
export PATH=$HOME/tools/z3/usr/bin:$PATH
export LD_LIBRARY_PATH=$HOME/tools/z3/usr/lib/x86_64-linux-gnu:$LD_LIBRARY_PATH
cd ~/g2r3
for f in "$@"; do echo "=== $f"; taskset -c 12-15 nice -n 10 timeout 120 ~/cereal-s1/cereal check --target=x86_64-linux-gnu --prove $f 2>&1 </dev/null | sed -E 's/: assuming .*proved provided no signed arithmetic overflows/: assuming .../'; done
