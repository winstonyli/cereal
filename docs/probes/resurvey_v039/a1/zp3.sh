set -e
cd ~/g2r4/x/sv_z/a1
mv out_m1 out_m1_dropall; mv zlog_m1.txt zlog_m1_dropall.txt; mv tuple_m1.txt tuple_m1_dropall.txt
cd t/src/c
perl -0pi -e 's|static int zp\(void\) \{ const char \*e = getenv\("ZPROBE"\); return e \? atoi\(e\) : 0; \}|static int zp(void) { const char *e = getenv("ZPROBE"); return e \&\& atoi(e) == 2; }|' prove_frame.c
perl -0pi -e 's|\(zprobe_mode\(\) == 1 \? s->loc\[i\] : cell_fresh|(zprobe_mode() == 1 \|\| zprobe_mode() == 3 ? s->loc[i] : cell_fresh|; s|\(zprobe_mode\(\) \? 0 : KEEP_FRAME\)|(zprobe_mode() == 2 ? 0 : KEEP_FRAME)|' prove_run.c
grep -n "zprobe_mode" prove_run.c; grep -n "static int zp" prove_frame.c
cd ../.. && taskset -c 0-5 nice -n 10 make -j6 cereal 2>&1 | grep -E "error|warning" || true
cp cereal ../cereal_zp
cd ..
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
A=$PWD
mkdir out_m3
export BIN=$A/cereal_zp OUT=$A/out_m3 ZLOG=$A/zlog_m3.txt ZPROBE=3
rm -f $ZLOG
flock ~/g2r4/r1/corpus.lock bash ~/g2r4/r6/s/corprun.sh
python3 -P ~/g2r4/scripts/g4an.py ~/g2r4/out/le_t1 $A/out_m3 </dev/null > $A/tuple_m3.txt 2>&1
echo M3DONE
