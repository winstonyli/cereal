root='/home/winstonyli/g2r4/x/sv_u/u2/t/src/c/'
def sub(fn, old, new, cnt=1):
    s=open(root+fn).read()
    assert s.count(old)==cnt, (fn, old[:40], s.count(old))
    open(root+fn,'w').write(s.replace(old,new))
sub('prove_run.c','''    vec_free(&ads);
    return ok ? m : 0;''','''    vec_free(&ads);
    if (getenv("U2_DBG")) {
        FILE *f = fopen(getenv("U2_DBG"), "a");
        if (f) { fprintf(f, "%s %zu\n", ok ? "frame" : "decl", ads.len); fclose(f); }
    }
    return ok ? m : 0;''')
