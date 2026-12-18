import sys
p="src/c/prove_run.c"
s=open(p,encoding="utf-8").read()
old=s[s.index("        x->base.len = 0;\n"):s.index("        if (r > 0)\n            head_save")]
new=
