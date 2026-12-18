set -e
cd ~/g2r4/x/sv_z/a1/t/src/c
perl -0pi -e 's|/\* Is n a variable made at or after|static int zp(void) { const char *e = getenv("ZPROBE"); return e ? atoi(e) : 0; }\n\n/* Is n a variable made at or after|; s|if \(!inv_tree\(x, lv, st\)\)\n        return false;|if (!zp() && !inv_tree(x, lv, st))\n        return false;|; s|ok = !\(out->slot && ps_any\(&x->ps, &seen, out->slot, new_var, \(int\)wm\)\) && !ps_any\(&x->ps, &seen, out->idx, new_var, \(int\)wm\);|ok = zp() \|\| (!(out->slot && ps_any(&x->ps, &seen, out->slot, new_var, (int)wm)) && !ps_any(&x->ps, &seen, out->idx, new_var, (int)wm));|' prove_frame.c
perl -0pi -e 's|PsT frame_mem\(|int zprobe_mode(void) { const char *e = getenv("ZPROBE"); return e ? atoi(e) : 0; }\n\nPsT frame_mem(|' prove_frame.c
perl -0pi -e 's|s->loc\[i\] = m \? m : cell_fresh\(x, i, r\);|if (!m && getenv("ZLOG")) {\n                FILE *zf = fopen(getenv("ZLOG"), "a");\n                if (zf) { fprintf(zf, "%s head=%u cell=%zu\\n", x->L->e->fsym ? cident(x->L->e->c, csym(x->L->e->c, x->L->e->fsym)->name) : "?", t, i - x->sl.len); fclose(zf); }\n            }\n            s->loc[i] = m ? m : (zprobe_mode() == 1 ? s->loc[i] : cell_fresh(x, i, r));|; s|h->keep\[i\] = h->fr\[i\] \? KEEP_FRAME :|h->keep[i] = h->fr[i] ? (zprobe_mode() ? 0 : KEEP_FRAME) :|' prove_run.c
grep -q zprobe_mode prove_int.h || sed -i 's|^bool frame_held(|int zprobe_mode(void);\nbool frame_held(|' prove_int.h
diff ~/cereal-s1/src/c/prove_frame.c prove_frame.c || true
diff ~/cereal-s1/src/c/prove_run.c prove_run.c || true
diff ~/cereal-s1/src/c/prove_int.h prove_int.h || true
