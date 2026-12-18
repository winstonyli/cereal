set -e
cd ~/g2r4/x/sv_z/a1/t/src/c
perl -0pi -e 's|static int zp\(void\)|const char *zwhy;\nstatic int zp(void)|; s|if \(!zp\(\) && !inv_tree\(x, lv, st\)\)\n        return false;|zwhy = "eval";\n    if (!zp() \&\& !inv_tree(x, lv, st)) {\n        zwhy = "tree";\n        return false;\n    }|; s|(\*out = aaddr\(x, sc, p, off\);\n)|$1            zwhy = "watermark";\n|; s|if \(!\(ok = !seq_poisons\(x, i, \(int\)c\) && inv_addr|zwhy = NULL;\n        if (seq_poisons(x, i, (int)c))\n            zwhy = "poison";\n        if (!(ok = !seq_poisons(x, i, (int)c) \&\& inv_addr|' prove_frame.c
perl -0pi -e 's|fprintf\(zf, "%s head=%u cell=%zu\n", |fprintf(zf, "%s head=%u cell=%zu why=%s\n", |; s|i - x->sl.len\); fclose\(zf\);|i - x->sl.len, zwhy ? zwhy : "noarr"); fclose(zf);|' prove_run.c
sed -i 's|^int zprobe_mode(void);|int zprobe_mode(void);\nextern const char *zwhy;|' prove_int.h
sed -n 75,110p prove_frame.c
grep -n "zwhy" prove_run.c
cd ../.. && taskset -c 0-5 nice -n 10 make -j6 cereal 2>&1 | grep -E "error|warning" || true
cp cereal ../cereal_zp
cd ..
export PATH=$HOME/tools/z3/usr/bin:$PATH CEREAL_PROVE_MEMO=
A=$PWD
rm -rf out_m4; mkdir out_m4
export BIN=$A/cereal_zp OUT=$A/out_m4 ZLOG=$A/zlog_m4.txt
unset ZPROBE
rm -f $ZLOG
flock ~/g2r4/r1/corpus.lock bash ~/g2r4/r6/s/corprun.sh
echo M4DONE
