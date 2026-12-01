import os,re,sys
exec(open(os.path.expanduser("~/g2r2/cmp.py")).read().split("home=os.path.expanduser")[0])
home=os.path.expanduser("~/g2r2")
def full(u): return {k for k,v in u.items() if v["tr"] and sum(v["goals"])>0 and v["goals"][1]==0 and v["goals"][2]==0}
def reach(u): return {k for k,v in u.items() if v["tr"] and sum(v["goals"])>0}
def trn(u): return {k for k,v in u.items() if v["tr"]}
b=parse(home+"/o0")
print("o0",len(b),len(trn(b)),len(reach(b)),len(full(b)))
for i in range(1,8):
    c=parse(home+"/o%d"%i)
    lost=[k for k in b if b[k]["tr"] and not c.get(k,{"tr":False})["tr"]]
    print("o%d"%i,len(c),len(trn(c)),len(reach(c)),len(full(c)),"gain",len(trn(c))-len(trn(b)),len(reach(c))-len(reach(b)),len(full(c))-len(full(b)),"lost",len(lost), "setgain",len(trn(c)-trn(b)),len(reach(c)-reach(b)),len(full(c)-full(b)))
