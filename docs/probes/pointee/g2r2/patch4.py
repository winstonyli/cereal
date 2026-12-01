import os
T=os.path.expanduser('~/g2r2/tree/src/c/')
def sub(fn,old,new):
    s=open(T+fn).read(); assert s.count(old)==1,(fn,old[:50],s.count(old)); open(T+fn,'w').write(s.replace(old,new))
sub('prove_vc.c','''(raw.k == V_PTR || raw.k == V_BV))
            return raw;
        if (g_v >= 1''','''(raw.k == V_PTR || raw.k == V_BV)) {
            if (g_nrec < 8192) { PRec *r = &g_rec[g_nrec++]; r->sym = 0x3f000000u | (uint32_t)t->val; r->al = raw.k == V_PTR ? raw.al : -1; r->kind = 1; r->inloop = x->cur != 0; r->off0 = raw.k == V_PTR ? is_const0(x, raw.t) : 1; }
            return raw;
        }
        if (g_v >= 1''')
sub('prove_run.c','cident(x.c, csym(x.c, g_rec[a].sym)->name), nal','(g_rec[a].sym >> 24) == 0x3f ? "preg" : cident(x.c, csym(x.c, g_rec[a].sym)->name), nal')
