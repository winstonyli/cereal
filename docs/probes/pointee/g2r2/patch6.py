import os,re
T=os.path.expanduser('~/g2r2/tree/src/c/')
def rd(fn): return open(T+fn).read()
def wr(fn,s): open(T+fn,'w').write(s)
s=rd('prove_int.h'); s=s.replace('int kind, inloop, off0; } PRec;','int kind, inloop, off0, par; } PRec;'); wr('prove_int.h',s)
s=rd('prove_vc.c')
n=s.count('r->off0 = raw.k == V_PTR ? is_const0(x, raw.t) : 1;')
assert n==2,n
s=s.replace('r->off0 = raw.k == V_PTR ? is_const0(x, raw.t) : 1;','r->off0 = raw.k == V_PTR ? is_const0(x, raw.t) : 1; r->par = (raw.k == V_PTR && raw.al >= 0) ? x->al.data[raw.al].parent : 0;'); wr('prove_vc.c',s)
s=rd('prove_run.c')
assert s.count('r->off0 = v.k == V_PTR ? is_const0(x, v.t) : 1;')==1
s=s.replace('r->off0 = v.k == V_PTR ? is_const0(x, v.t) : 1;','r->off0 = v.k == V_PTR ? is_const0(x, v.t) : 1; r->par = (v.k == V_PTR && v.al >= 0) ? x->al.data[v.al].parent : 0;')
s=s.replace('int seen = 0, nal = 0, nnn = 0,','int seen = 0, nal = 0, nnn = 0, ncall = 0, ncallin = 0,')
s=s.replace('nas += g_rec[b].kind;','ncall += g_rec[b].par == PAR_LOCAL; ncallin += g_rec[b].par == PAR_LOCAL && g_rec[b].inloop; nas += g_rec[b].kind;')
s=s.replace('nonnull_al=%d nonzero_off=%d','nonnull_al=%d call=%d callin=%d nonzero_off=%d')
s=s.replace('nal, ninit, nas, nin, nnn, noff);','nal, ninit, nas, nin, nnn, ncall, ncallin, noff);')
wr('prove_run.c',s)
