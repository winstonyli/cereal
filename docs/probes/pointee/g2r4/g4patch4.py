# patch 4 (on top of g4patch.py, g4patch2.py, g4patch3.py): with G4 flag L, log the cell key of every ignored pointer store and of every
# pointer load from memory, in evaluation order, with the region: ST@<region>@F:<holder alloc>:<byte off> | ST@<region>@E:<holder alloc>
# (an element store; alloc -1: the holder is not resolved), LD@... the same for loads.  Read by g4rb.py.
import os
T = os.path.expanduser('~/g2r4/v/src/c/')
def sub(fn, old, new):
    s = open(T + fn).read(); assert s.count(old) == 1, (fn, old[:60], s.count(old)); open(T + fn, 'w').write(s.replace(old, new))
sub('prove_vc.c', '''            g4log(x, n, tag);
        }
        return v;
    }''', '''            g4log(x, n, tag);
        }
        if (g4('L')) {
            char k[64];
            uint32_t d2, o2;
            const char *w2;
            if (t->op == TO_FIELD) {
                int ha = field_chain(x, lv, &d2, &o2, &w2) ? chain_alloc(x, d2) : -1;
                snprintf(k, sizeof k, "ST@%u@F:%d:%u", x->cur, ha, ha < 0 ? 0 : o2);
            } else
                snprintf(k, sizeof k, "ST@%u@E:%d", x->cur, ptr_root(x, lv));
            g4log(x, n, k);
        }
        return v;
    }''')
sub('prove_vc.c', '''        return unsup(x, "a pointer field that is not one of the pointer's allocations");''', '''        return unsup(x, "a pointer field that is not one of the pointer's allocations");
    if (g4('L')) {
        char k[64];
        snprintf(k, sizeof k, "LD@%u@F:%d:%u", x->cur, p.al, off);
        g4log(x, ld, k);
    }''')
sub('prove_vc.c', '''            access(x, s, p, nd(x->L, lv)->loc, false);
            r.al = ea;''', '''            access(x, s, p, nd(x->L, lv)->loc, false);
            if (g4('L')) {
                char k[64];
                snprintf(k, sizeof k, "LD@%u@E:%d", x->cur, p.al);
                g4log(x, n, k);
            }
            r.al = ea;''')
print("patched4")
