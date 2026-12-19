import random,subprocess,sys,re,os
seed=int(sys.argv[1]); N=int(sys.argv[2]); binp=sys.argv[3]; wd=sys.argv[4]
os.makedirs(wd,exist_ok=True); rnd=random.Random(seed)
def body():
    nc=rnd.randint(1,6); vals=rnd.sample(range(-3,11),nc)
    items=[("case",v) for v in vals]
    if rnd.random()<0.8: items.append(("default",None))
    rnd.shuffle(items)
    s="  int r = %d;\n  switch (x) {\n"%rnd.randint(-2,3)
    for k,v in items:
        s+="  case %d:\n"%v if k=="case" else "  default:\n"
        for _ in range(rnd.randint(0,2)):
            t=rnd.randint(0,2)
            s+=["    r = %d;\n"%rnd.randint(-5,20),"    r += %d;\n"%rnd.randint(-3,6),"    if (x > %d) r += %d;\n"%(rnd.randint(-3,8),rnd.randint(1,4))][t]
        t=rnd.randint(0,3)
        if t==0: s+="    break;\n"
        elif t==1: s+="    return r + %d;\n"%rnd.randint(0,3)
    s+="  }\n  return r;\n"
    if rnd.random()<0.3: s=s.replace("switch (x)","switch (x & 7)").replace("if (x >","if (x >")
    return s
funcs=[];
for i in range(N): funcs.append(body())
# oracle
c="#include <stdio.h>\n"
for i,b in enumerate(funcs): c+="int f%d(int x){\n%s}\n"%(i,b)
c+="int main(void){\n"
for i in range(N): c+="{int lo=1<<30,hi=-(1<<30);for(int x=-4;x<=12;x++){int v=f%d(x);if(v<lo)lo=v;if(v>hi)hi=v;}printf(\"%%d %%d \",lo,hi);}\n"%i
c+="return 0;}\n"
open(wd+"/o.c","w").write(c)
subprocess.run(["gcc","-w","-O0","-o",wd+"/o",wd+"/o.c"],check=True)
t=subprocess.run([wd+"/o"],capture_output=True,text=True,stdin=subprocess.DEVNULL).stdout.split(); mm=[(int(t[2*i]),int(t[2*i+1])) for i in range(N)]
src=""; exp={}
for i,b in enumerate(funcs):
    lo,hi=mm[i]
    for k,(cond,truth) in enumerate([("return <= %d"%hi,True),("return >= %d"%lo,True),("return <= %d"%(hi-1),False),("return >= %d"%(lo+1),False)]):
        n="g%d_%d"%(i,k)
        src+="int %s(int x){\n#pragma cereal requires x >= -4 && x <= 12\n#pragma cereal ensures %s\n%s}\n"%(n,cond,b)
        exp[n]=truth
open(wd+"/p.c","w").write(src)
out=subprocess.run([binp,"check","--target=x86_64-linux-gnu","--prove",wd+"/p.c"],capture_output=True,text=True,stdin=subprocess.DEVNULL).stdout
res={}
for l in out.split("\n"):
    m=re.match(r"^(g\d+_\d)\S*: (\d+) proved, (\d+) not proved, (\d+) unsupported",l)
    if m: res[m.group(1)]=tuple(map(int,m.groups()[1:]))
fp=[n for n,t in exp.items() if not t and res.get(n,(0,0,0))[0]>0 and res[n][1]==0]
fpv=[n for n,t in exp.items() if not t and res.get(n,(0,0,0))[0]>0]
pr=sum(1 for n,t in exp.items() if t and res.get(n)==(1,0,0)); tot=sum(1 for t in exp.values() if t)
uns=sum(1 for n in exp if res.get(n,(0,0,1))[2]>0)
print("seed",seed,"funcs",len(exp),"true-specs proved %d/%d"%(pr,tot),"unsupported",uns,"FALSE PROOFS",fpv)
