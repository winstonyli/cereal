import os
T=os.path.expanduser('~/g2r2/tree/src/c/')
def sub(fn,old,new):
    s=open(T+fn).read(); assert s.count(old)==1,(fn,old[:50],s.count(old)); open(T+fn,'w').write(s.replace(old,new))
sub('prove_run.c','if (!dup && nal < 64) als[nal++] = g_rec[b].al;','if (!dup && nal < 64) { als[nal++] = g_rec[b].al; nnn += g_rec[b].al >= 0; }')
sub('prove_run.c','int seen = 0, nal = 0,','int seen = 0, nal = 0, nnn = 0,')
sub('prove_run.c','nonzero_off=%d','nonnull_al=%d nonzero_off=%d')
sub('prove_run.c','nal, ninit, nas, nin, noff);','nal, ninit, nas, nin, nnn, noff);')
