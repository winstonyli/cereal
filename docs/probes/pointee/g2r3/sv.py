import os,re,glob,collections,sys
exec(open(os.path.expanduser("~/g2r2/cmp.py")).read().split("home=os.path.expanduser")[0])
home=os.path.expanduser("~")
for d in ("cp/cr_ptrsfin","g2r2/o0"):
    u=parse(home+"/"+d)
    print(d,len(u),sum(v["tr"] for v in u.values()), sum(1 for v in u.values() if v["tr"] and sum(v["goals"])>0), sum(1 for v in u.values() if v["tr"] and sum(v["goals"])>0 and v["goals"][1]==0 and v["goals"][2]==0))
    # notes histogram: all notes (split by ;) among untranslated
    c=collections.Counter()
    for k,v in u.items():
        if not v["tr"]:
            for n in set((v["unsup"] or "").split("; ")):
                n=re.sub(r"the pointer local \S+","the pointer local X",n)
                n=re.sub(r"the pointer \S+ to a non-integer","the pointer X to a non-integer",n)
                c[n]+=1
    for n,m in c.most_common(14): print("  ",m,n)
