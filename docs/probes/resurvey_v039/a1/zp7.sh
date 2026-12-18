cd ~/g2r4/x/sv_z/a1/t/src/c
sed -i '1d' prove_frame.c
head -3 prove_frame.c | cut -c1-80
perl -0pi -e 's#            return c < 0 \|\| !st\[c\];#            if (!(c < 0 || !st[c]) && !zwhy2) zwhy2 = "sym-stored";\n            return c < 0 || !st[c];#' prove_frame.c
grep -n "sym-stored" prove_frame.c
cd ../.. && taskset -c 0-5 nice -n 10 make -j6 cereal 2>&1 | grep -E "error|warning"
cp cereal ../cereal_zp
cd ..
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
A=$PWD
rm -rf out_m4; mkdir out_m4
export BIN=$A/cereal_zp OUT=$A/out_m4 ZLOG=$A/zlog_m4.txt
unset ZPROBE
rm -f $ZLOG
flock ~/g2r4/r1/corpus.lock bash ~/g2r4/r6/s/corprun.sh
echo M7DONE
