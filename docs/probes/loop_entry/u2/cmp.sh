#!/bin/bash
# usage: cmp.sh file.c [NEWBIN] : per function, base verdict vs new verdict (the "N proved, M not proved" line)
U=~/g2r4/x/sv_u/u2
N=${2:-$U/cereal_n1}
f=$1
bash $U/run.sh $U/base/cereal $f > $U/last_base.out 2>&1
bash $U/run.sh $N $f > $U/last_new.out 2>&1
pat='^[A-Za-z0-9_]+: ([0-9]+ proved|unsupported)'
join -t'|' <(grep -E "$pat" $U/last_base.out | sed -E 's/^([A-Za-z0-9_]+): (.*)$/\1|\2/' | cut -c1-90) <(grep -E "$pat" $U/last_new.out | sed -E 's/^([A-Za-z0-9_]+): (.*)$/\1|\2/' | cut -c1-90) | awk -F'|' '{ m = ($2==$3) ? "  " : "**"; printf "%s %-12s base: %-42s new: %s\n", m, $1, $2, $3 }'
