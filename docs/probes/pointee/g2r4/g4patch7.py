# patch 7: with flag L, (a) a pointer store whose holder is an element-site allocation or lies under one logs `elemholder`
# (another load site of the same element is another allocation, so its cell would not be the store's); (b) a non-constant pointer
# element of a struct local's initialiser logs as a store to cell (the local, the element's offset): today it is evaluated and dropped.
import os
T = os.path.expanduser('~/g2r4/v/src/c/')
def sub(fn, old, new):
    s = open(T + fn).read(); assert s.count(old) == 1, (fn, old[:60], s.count(old)); open(T + fn, 'w').write(s.replace(old, new))
sub('prove_vc.c', '''            g4log(x, n, k);
        }
        return v;
    }''', '''            g4log(x, n, k);
            {
                int ha = t->op == TO_FIELD ? (field_chain(x, lv, &d2, &o2, &w2) ? chain_alloc(x, d2) : -1) : ptr_root(x, lv);
                for (; ha >= 0; ha = x->al.data[ha].parent)
                    if (x->al.data[ha].parent >= 0 && ptr_elems(x, x->al.data[ha].parent)) {
                        g4log(x, n, "elemholder");
                        break;
                    }
            }
        }
        return v;
    }''')
sub('prove_run.c', '''        if (int_ty(x, nd(L, v)->ty, &w, &sg))
            ev(x, s, v);''', '''        if (g4('L') && nd(L, k)->op == TO_ELEM && is_ptr(x->c, nd(L, v)->ty)) {
            uint32_t cv = v, c2;
            unsigned inl = 0;
            char kk[64];
            while (nd(L, cv)->op == TO_CAST)
                cv = kid(L, cv, 0);
            for (c2 = 0; c2 < x->nblk; c2++)
                inl |= x->cut[c2] && x->body[(size_t)c2 * x->nblk + x->curblk];
            if (nd(L, cv)->op != TO_CONST) {
                snprintf(kk, sizeof kk, "ST@%u@F:%d:%u@%u@%u", x->cur, alloc_of_sym(x, nd(L, n)->sym), (unsigned)nd(L, k)->val, (unsigned)L->b.data[x->curblk].pos, inl);
                g4log(x, n, kk);
                g4log(x, n, "initstore");
            }
        }
        if (int_ty(x, nd(L, v)->ty, &w, &sg))
            ev(x, s, v);''')
print("patched7")
