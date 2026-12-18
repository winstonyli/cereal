#!/bin/bash
# usage: cmpw.sh file.c : per function base vs w1 verdict; flags fully proved _bad
W=~/g2r4/x/w1; A=$W/atk
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
f=$1; b=$(basename $f .c)
for v in base new; do
  if [ $v = base ]; then B=$W/cereal_base; else B=$A/cereal; fi
  taskset -c 5 nice -n 10 $B check --target=x86_64-linux-gnu --prove $f </dev/null > $A/out_${b}_$v.txt 2>&1
done
pat="^[A-Za-z0-9_]+: ([0-9]+ proved|unsupported)"
join -t'|' <(grep -E "$pat" $A/out_${b}_base.txt | sed -E 's/^([A-Za-z0-9_]+): (.*)$/\1|\2/' | cut -c1-90) <(grep -E "$pat" $A/out_${b}_new.txt | sed -E 's/^([A-Za-z0-9_]+): (.*)$/\1|\2/' | cut -c1-90) | awk -F'|' '{ m = ($2==$3) ? "  " : "**"; printf "%s %-10s base: %-40s new: %s\n", m, $1, $2, $3 }'
echo "--- refusals new:"; grep -c "scan missed" $A/out_${b}_new.txt
