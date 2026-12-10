#!/bin/bash
# usage: g4run.sh <name> <G4 flags or ""> <bin tree: base|v>   -> ~/g2r4/out/<name>/ (one report per file); sources always from ~/g2r4/base
name=$1; flags=$2; tree=$3
export PATH=/home/winstonyli/tools/z3/usr/bin:$PATH
out=$HOME/g2r4/out/$name; rm -rf $out $out.err; mkdir -p $out $out.err
bin=$HOME/g2r4/$tree/cereal
cd $HOME/g2r4/base || exit 1
s=$(date +%s)
export G4=$flags BIN=$bin OUT=$out
xargs -P6 -a $HOME/g2r4/files.txt -I{} sh -c 'o=$OUT/$(echo {} | tr / _).txt; nice -n 10 taskset -c 0-7,10,11 timeout 900 $BIN check --target=x86_64-linux-gnu --prove -Isrc {} > $o 2> $o.errx </dev/null; echo "exit=$?" >> $o; mv $o.errx $OUT.err/$(basename $o)'
echo "$name flags=[$flags] tree=$tree wall $(( $(date +%s) - s ))s files $(ls $out | wc -l)" | tee -a $HOME/g2r4/out/walltimes.txt
