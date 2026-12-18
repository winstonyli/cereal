#!/bin/bash
# usage: atkcmp.sh file.c : per function base vs n2 verdict line
A=~/g2r4/x/sv_u/atk_u2
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
for b in cereal_base cereal_n2; do
  taskset -c 5-7 nice -n 10 $A/$b check --target=x86_64-linux-gnu --prove $1 </dev/null > $A/out_$b.txt 2>&1
done
pat="^[A-Za-z0-9_]+: ([0-9]+ proved|unsupported)"
join -t'|' <(grep -E "$pat" $A/out_cereal_base.txt | sed -E 's/^([A-Za-z0-9_]+): (.*)$/\1|\2/' | cut -c1-80) <(grep -E "$pat" $A/out_cereal_n2.txt | sed -E 's/^([A-Za-z0-9_]+): (.*)$/\1|\2/' | cut -c1-80) | awk -F'|' '{ m = ($2==$3) ? "  " : "**"; printf "%s %-9s base: %-38s new: %s\n", m, $1, $2, $3 }'
