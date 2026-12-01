import re,glob,os,pickle,collections
home=os.path.expanduser('~/g2r2')
rows=[]
for f in glob.glob(home+'/o5/*.txt'):
    for line in open(f,errors='replace'):
        m=re.match(r'PLOC (\S+) (\S+) distinct_al=(\d+) init=(\d+) assign=(\d+) inloop=(\d+) nonnull_al=(\d+) call=(\d+) callin=(\d+) nonzero_off=(\d+)',line)
        if m: rows.append((m.group(1),m.group(2))+tuple(int(x) for x in m.groups()[2:]))
nt,nr,un=pickle.load(open(home+'/newly_o5.pkl','rb'))
by=collections.defaultdict(list)
for r in rows: by[r[0]].append(r)
def loc_inloop(r): return r[1]!='preg' and r[4]>0 and r[5]>0     # a local assigned in a loop region
def multi(r): return (r[1]=='preg' or r[4]>0) and r[2]>1
def multi_nn(r): return (r[1]=='preg' or r[4]>0) and r[6]>1
S=set(nt); R=set(nr)
A=set(k for k in S if not any(loc_inloop(r) for r in by[k]))         # P: in-loop-assigned local refused
B=set(k for k in A if not any(multi(r) for r in by[k]))               # cap 1
C=set(k for k in A if not any(multi_nn(r) for r in by[k]))            # cap 2 w/ NULL (>=2 non-null als refused)
print('V5 ceiling',len(S),len(R))
print('P (loop-assigned locals refused)',len(A),len(A&R))
print('P cap 1 (any multi-valued refused)',len(B),len(B&R))
print('cap with NULL-vs-1-al allowed, >=2 non-null refused',len(C),len(C&R))
# no pointer REGISTERS at all (locals only) = V1 numbers; then split
L=set(k for k in S if not any(r[1]=='preg' for r in by[k]))
print('functions touching no pointer reg:',len(L),len(L&R))
# offset-only: no reassign at all, no preg
D=set(k for k in S if not any(r[1]=='preg' or r[4]>0 for r in by[k]))
print('init-only locals (no reassign, no preg):',len(D),len(D&R))
E=set(k for k in S if not any(r[1]=='preg' for r in by[k]) and not any(r[2]>1 and r[4]>0 for r in by[k]) and not any(loc_inloop(r) for r in by[k]))
print('locals only, single al, none assigned in loop:',len(E),len(E&R))
def mi(r): return (r[1]!='preg' and r[4]>0 or r[1]=='preg') and r[8]>0
F=set(k for k in S if not any(multi(r) for r in by[k]) and not any(mi(r) for r in by[k]))
print('static-al + offset slot, no pal, no partition, multi-instance scan rule:',len(F),len(F&R))
G=set(k for k in S if not any(multi_nn(r) for r in by[k]) and not any(mi(r) for r in by[k]))
print('... plus NULL-vs-1-alloc joins allowed (needs partition cap2 or null flag):',len(G),len(G&R))
H=set(k for k in S if not any(mi(r) for r in by[k]))
print('P with partition + multi-instance rule (set-before-use in loops assumed):',len(H),len(H&R))
print('multi-instance-refused funcs',sorted(set(S)-H))
