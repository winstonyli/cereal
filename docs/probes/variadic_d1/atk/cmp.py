import sys,re
b=sys.argv[1]
def load(p):
    d={}
    for l in open(p):
        m=re.match(r"^(\w+): (\d+) proved, (\d+) not proved, (\d+) unsupported",l)
        if m: d[m.group(1)]=tuple(map(int,m.groups()[1:]))
        m=re.match(r"^(\w+): unsupported",l)
        if m: d[m.group(1)]="UNSUP"
    return d
B=load(b+".base.out"); N=load(b+".b.out")
for f in sorted(set(B)|set(N), key=lambda x:(x not in N, x)):
    pb=B.get(f); pn=N.get(f)
    flag=""
    if isinstance(pn,tuple) and pn[1]==0 and pn[2]==0 and pn[0]>0: flag="FULL"
    if isinstance(pn,tuple) and pn[1]==0 and pn[2]==0 and pn[0]==0: flag="NOGOAL"
    print("%-28s base=%-16s new=%-16s %s %s"%(f,pb,pn,flag,"BAD-NAME" if f.endswith("_bad") and flag.startswith(("FULL","NOGOAL")) else ""))
