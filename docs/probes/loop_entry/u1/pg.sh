#!/bin/bash
# usage: pg.sh <tree> : run every tests/prove golden of <tree>; diffs in <tree>.d/
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
t=$(readlink -f $1); d=$t.d
mkdir -p "${d:?}"; rm -f "${d:?}"/*
cd $t/tests/prove
ls *.c | taskset -c 0-5 xargs -P 6 -I{} nice -n 10 bash -c "n=\${0%.c}; { $t/cereal check --target=x86_64-linux-gnu --prove \$0 2>&1 </dev/null; echo \"exit \$?\"; } > $d/\$n.out; diff -u \$n.expected $d/\$n.out > $d/\$n.diff || echo DIFF \$n" {}
echo done
