#!/bin/bash
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
C=$HOME/g2r4/x/sv_z/pk/t/cereal
cd $HOME/g2r4/x/sv_z/pk/t/tests/prove
mkdir -p ../../../gold
for f in *.c; do n=${f%.c}; [ -f $n.expected ] || continue
 { $C check --target=x86_64-linux-gnu --prove $f 2>&1 </dev/null; echo "exit $?"; } > ../../../gold/$n.out
 if diff -q $n.expected ../../../gold/$n.out >/dev/null; then echo "ok $n"; else echo "DIFF $n"; fi
done
echo finished
