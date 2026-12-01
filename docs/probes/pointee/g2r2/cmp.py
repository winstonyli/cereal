import re,glob,os,sys,collections
def parse(d):
    u={}
    for f in sorted(glob.glob(d+'/src_*.txt')):
        for line in open(f,errors='replace'):
            line=line.rstrip('\n')
            m=re.match(r'^([A-Za-z_0-9]+): unsupported: (.*)$',line)
            if m:
                u.setdefault(m.group(1),{'tr':False,'goals':[],'unsup':m.group(2)}); continue
            m=re.match(r'^([A-Za-z_0-9]+): (\d+) proved, (\d+) not proved, (\d+) unsupported',line)
            if m:
                k=m.group(1); v=u.setdefault(k,{})
                if not v.get('tr'): u[k]={'tr':True,'goals':[int(m.group(2)),int(m.group(3)),int(m.group(4))],'unsup':None}
    return u
home=os.path.expanduser('~')
def summ(u):
    tr=sum(1 for v in u.values() if v['tr']); rc=sum(1 for v in u.values() if v['tr'] and sum(v['goals'])>0)
    full=sum(1 for v in u.values() if v['tr'] and sum(v['goals'])>0 and v['goals'][1]==0 and v['goals'][2]==0)
    return len(u),tr,rc,full
a=parse(home+'/cp/cr_ptrsfin'); b=parse(home+'/g2r2/'+sys.argv[1]); c=parse(home+'/g2r2/'+sys.argv[2])
print('corpus',summ(a)); print(sys.argv[1],summ(b)); print(sys.argv[2],summ(c))
print('base==corpus translated set',{k for k,v in a.items() if v['tr']}=={k for k,v in b.items() if v['tr']})
nt=[k for k in b if not b[k]['tr'] and c.get(k,{'tr':False})['tr']]
nr=[k for k in b if not (b[k]['tr'] and sum(b[k]['goals'])>0) and c.get(k,{'tr':False})['tr'] and sum(c[k]['goals'])>0]
lost=[k for k in b if b[k]['tr'] and not c.get(k,{'tr':False})['tr']]
print('newly translated',len(nt),'newly reach',len(nr),'lost',lost)
import pickle
pickle.dump((nt,nr,{k:b[k]['unsup'] for k in nt}),open(home+'/g2r2/newly_'+sys.argv[2]+'.pkl','wb'))
fullb={k for k,v in b.items() if v['tr'] and sum(v['goals'])>0 and v['goals'][1]==0 and v['goals'][2]==0}
fullc={k for k,v in c.items() if v['tr'] and sum(v['goals'])>0 and v['goals'][1]==0 and v['goals'][2]==0}
print('newly fully proved',len(fullc-fullb),'lost fully',len(fullb-fullc))
