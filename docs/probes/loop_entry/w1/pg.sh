#!/bin/bash
# usage: pg.sh BIN OUTDIR [TESTDIR] : run every tests/prove golden; list differing names
BIN=$(readlink -f $1); mkdir -p $2; D=$(readlink -f $2); rm -f "${D:?}"/*
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
cd ${3:-~/cereal-s1/tests/prove}
ls *.c | taskset -c 0-5 xargs -P 6 -I{} bash -c "n=\${0%.c}; { nice -n 10 $BIN check --target=x86_64-linux-gnu --prove \$0 2>&1 </dev/null; echo \"exit \$?\"; } > $D/\$n.out; diff -u \$n.expected $D/\$n.out > $D/\$n.diff || echo DIFF \$n" {}
echo done
