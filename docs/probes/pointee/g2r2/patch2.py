import os
T=os.path.expanduser('~/g2r2/tree/src/c/')
def sub(fn,old,new):
    s=open(T+fn).read(); assert s.count(old)==1,(fn,old[:40],s.count(old)); open(T+fn,'w').write(s.replace(old,new))
sub('prove_int.h','extern uint32_t g_ploc[4096];','typedef struct PRec { uint32_t sym; int al; int kind, inloop, off0; } PRec; extern PRec g_rec[8192]; extern int g_nrec;\nextern uint32_t g_ploc[4096];')
sub('prove_state.c','uint32_t g_ploc[4096];','PRec g_rec[8192]; int g_nrec;\nuint32_t g_ploc[4096];')
sub('prove_vc.c','''            if (isl && (raw.k == V_PTR || raw.k == V_BV))
                return raw;''','''            if (isl && (raw.k == V_PTR || raw.k == V_BV)) {
                if (g_nrec < 8192) { PRec *r = &g_rec[g_nrec++]; r->sym = t->sym; r->al = raw.k == V_PTR ? raw.al : -1; r->kind = 1; r->inloop = x->cur != 0; r->off0 = raw.k == V_PTR ? is_const0(x, raw.t) : 1; }
                return raw;
            }''')
sub('prove_run.c','''            v = ev(x, s, kid(L, n, 0));
            if (g_v < 1 &&''','''            v = ev(x, s, kid(L, n, 0));
            if (g_v >= 1 && al >= 0 && (v.k == V_PTR || v.k == V_BV) && g_nrec < 8192) { PRec *r = &g_rec[g_nrec++]; r->sym = nd(L, n)->sym; r->al = v.k == V_PTR ? v.al : -1; r->kind = 0; r->inloop = x->cur != 0; r->off0 = v.k == V_PTR ? is_const0(x, v.t) : 1; }
            if (g_v < 1 &&''')
sub('prove_run.c','''    if ((x.bad || unsupported) && x.c->opt.tast_bad)''','''    if (g_v >= 1) {
        int a, b;
        for (a = 0; a < g_nrec; a++) {
            int seen = 0, nal = 0, nas = 0, nin = 0, noff = 0, ninit = 0, als[64];
            for (b = 0; b < a; b++) seen |= g_rec[b].sym == g_rec[a].sym;
            if (seen) continue;
            for (b = 0; b < g_nrec; b++) if (g_rec[b].sym == g_rec[a].sym) {
                int k, dup = 0;
                for (k = 0; k < nal; k++) dup |= als[k] == g_rec[b].al;
                if (!dup && nal < 64) als[nal++] = g_rec[b].al;
                nas += g_rec[b].kind; ninit += !g_rec[b].kind; nin += g_rec[b].inloop; noff += !g_rec[b].off0;
            }
            fprintf(out, "PLOC %s %s distinct_al=%d init=%d assign=%d inloop=%d nonzero_off=%d\n", fn, cident(x.c, csym(x.c, g_rec[a].sym)->name), nal, ninit, nas, nin, noff);
        }
    }
    g_nrec = 0;
    if ((x.bad || unsupported) && x.c->opt.tast_bad)''')
