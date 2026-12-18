export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
A=$HOME/g2r4/x/sv_z/a1
cd $A
for m in 0 1 2; do
  mkdir -p out_m$m
  export BIN=$A/cereal_zp OUT=$A/out_m$m ZLOG=$A/zlog_m$m.txt
  rm -f $ZLOG
  if [ $m = 0 ]; then unset ZPROBE; else export ZPROBE=$m; fi
  flock ~/g2r4/r1/corpus.lock bash ~/g2r4/r6/s/corprun.sh
  echo done m$m
done
for m in 0 1 2; do echo "== m$m"; python3 -P ~/g2r4/scripts/g4an.py ~/g2r4/out/le_t1 $A/out_m$m </dev/null | head -4; done > $A/tuples.txt 2>&1
echo ALLDONE
