import glob,re,collections,os,sys,pickle
d=os.path.expanduser('~/cp/cr_ptrsfin')
fn={}
cnt=0
for f in sorted(glob.glob(d+'/src_*.txt')):
    for line in open(f,errors='replace'):
        m=re.match(r'^([A-Za-z_0-9]+): unsupported: (.*)$',line.rstrip('\n'))
        if m:
            cnt+=1
            fn.setdefault(m.group(1),(f,m.group(2).split('; ')))
print(cnt,len(fn))
def gen(n):
    n=re.sub(r'^the pointer local \S+$','PLOCAL',n)
    n=re.sub(r'^the pointer .* to a non-integer$','PTR-NONINT',n)
    n=re.sub(r'^the pointer .* to an incomplete struct$','PTR-INCOMPLETE',n)
    n=re.sub(r'^the object \S+ of a type outside the subset$','OBJ-OUTSIDE',n)
    n=re.sub(r'^the global, static or function \S+$','GLOBAL',n)
    n=re.sub(r'^a field of the integer pointer .*$','FIELD-OF-INTPTR',n)
    return n
firsts=collections.Counter(gen(v[1][0]) for v in fn.values())
for k,v in firsts.most_common(40): print(v,k)
pl=[k for k,v in fn.items() if any(gen(x)=='PLOCAL' for x in v[1])]
print('PLOCAL anywhere',len(pl))
only=[k for k,v in fn.items() if all(gen(x)=='PLOCAL' for x in v[1])]
print('only PLOCAL',len(only))
pf=[k for k,v in fn.items() if gen(v[1][0])=='PLOCAL']
print('first PLOCAL',len(pf))
