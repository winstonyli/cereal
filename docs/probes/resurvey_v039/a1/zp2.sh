set -e
cd ~/g2r4/x/sv_z/a1/t/src/c
perl -0pi -e 's|PsT m = frame_mem\(x, s, i, in, st, wm, h\);|PsT m = zprobe_mode() == 1 ? 0 : frame_mem(x, s, i, in, st, wm, h);|' prove_run.c
grep -n "zprobe_mode() == 1" prove_run.c
cd ../.. && taskset -c 0-5 nice -n 10 make -j6 cereal 2>&1 | grep -E "error|warning" || true
cp cereal ../cereal_zp
cd ..
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
A=$PWD
rm -rf out_m1; mkdir out_m1
export BIN=$A/cereal_zp OUT=$A/out_m1 ZLOG=$A/zlog_m1.txt ZPROBE=1
rm -f $ZLOG
flock ~/g2r4/r1/corpus.lock bash ~/g2r4/r6/s/corprun.sh
python3 -P ~/g2r4/scripts/g4an.py ~/g2r4/out/le_t1 $A/out_m1 </dev/null > $A/tuple_m1.txt 2>&1
echo M1DONE
