import glob,re,collections,os
d=os.path.expanduser("~/cp/cr_ptrsfin")
fn={}
for f in sorted(glob.glob(d+"/src_*.txt")):
    for line in open(f,errors="replace"):
        m=re.match(r"^([A-Za-z_0-9]+): unsupported: (.*)$",line.rstrip("\n"))
        if m: fn.setdefault(m.group(1),m.group(2).split("; "))
c=collections.Counter()
for k,v in fn.items():
    n=v[0]
    if re.match(r"^the pointer .* to a non-integer$",n) or "incomplete" in n:
        c[re.sub(r"the pointer \S+","the pointer X",n)]+=1
print(c.most_common(8))
ex=[(k,v[0]) for k,v in fn.items() if re.match(r"^the pointer .* to a non-integer$",v[0])][:12]
print(ex)
