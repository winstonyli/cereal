import re,glob,os,pickle,collections
home=os.path.expanduser("~/g2r2")
rows=[]
for f in glob.glob(home+"/o5/*.txt"):
    for line in open(f,errors="replace"):
        m=re.match(r"PLOC (\S+) (\S+) distinct_al=(\d+) init=(\d+) assign=(\d+) inloop=(\d+) nonnull_al=(\d+) call=(\d+) callin=(\d+) nonzero_off=(\d+)",line)
        if m: rows.append((m.group(1),m.group(2))+tuple(int(x) for x in m.groups()[2:]))
nt,nr,un=pickle.load(open(home+"/newly_o5.pkl","rb"))
by=collections.defaultdict(list)
for r in rows: by[r[0]].append(r)
S=set(nt);R=set(nr)
def multi_nn(r): return (r[1]=="preg" or r[4]>0) and r[6]>1
def mi(r): return ((r[1]!="preg" and r[4]>0) or r[1]=="preg") and r[8]>0
def mi_local_only(r): return (r[1]!="preg" and r[4]>0) and r[8]>0
X1=set(k for k in S if not any(multi_nn(r) for r in by[k]))
X2=set(k for k in X1 if not any(mi(r) for r in by[k]))
X3=set(k for k in X1 if not any(mi_local_only(r) for r in by[k]))
for n,s in (("G1 no loop rule, with NULL bit",X1),("G1 plan rule (locals+pregs)",X2),("G1 loop rule locals only",X3)):
    print(n,len(s),len(s&R))
print("pregs in S:",sum(1 for k in S if any(r[1]=="preg" for r in by[k])))
D=set(k for k in S if not any(r[1]=="preg" or r[4]>0 for r in by[k]))
print("D",len(D),len(D&R))
off=set(k for k in D if any(r[9]>0 for r in by[k]))
print("D with nonzero offset init",len(off),len(off&R))
nooff=sorted(D-off); print(nooff)
for k in nooff[:6]: print(k,[r[1:] for r in by[k]], un.get(k))
