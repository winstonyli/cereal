cd ~/g2r4/x/sv_z/a1/t/src/c
perl -0pi -e 's|const char \*zwhy;|const char *zwhy, *zwhy2;|; s|return c < 0 \|\| !st\[c\];|if (!(c < 0 \|\| !st[c]) \&\& !zwhy2) zwhy2 = "sym-stored";\n            return c < 0 \|\| !st[c];|; s|if \(l->op != TO_DEREF && l->op != TO_FIELD\)\n            return false;|if (l->op != TO_DEREF \&\& l->op != TO_FIELD) {\n            if (!zwhy2) zwhy2 = "load-lv";\n            return false;\n        }|; s|if \(c < 0 \? !is_ptr\(x->c, t->ty\) : st\[c\]\)([^\n]*)\n            return false;|if (c < 0 ? !is_ptr(x->c, t->ty) : st[c]) {$1\n            if (!zwhy2) zwhy2 = c < 0 ? "load-nonptr" : "load-stored-cell";\n            return false;\n        }|; s|    default:\n        return false;\n    \}\n    for \(j = 0; j < t->nkids; j\+\+\)\n        if \(!inv_tree|    default:\n        if (!zwhy2) zwhy2 = opn[t->op];\n        return false;\n    }\n    for (j = 0; j < t->nkids; j++)\n        if (!inv_tree|; s|zwhy = "eval";|zwhy = "eval"; zwhy2 = NULL;|' prove_frame.c
sed -i 's/^const char \*zwhy;.*//' prove_int.h
sed -i 's|^extern const char \*zwhy;|extern const char *zwhy, *zwhy2;|' prove_int.h
sed -i 's/why=%s/why=%s %s/; s/zwhy ? zwhy : "noarr")/zwhy ? zwhy : "noarr", zwhy2 ? zwhy2 : "-")/' prove_run.c
grep -n "zwhy2" prove_frame.c prove_run.c prove_int.h | cut -c1-140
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
echo M6DONE
