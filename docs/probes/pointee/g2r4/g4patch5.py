# patch 5 (on top of patch 4): a store's log line also carries its block's placed position and whether the block is in any loop body
# (ST@<region>@<key>@<pos>@<inloop>); a load's carries the placed position of its region's head (LD@<region>@<key>@<headpos>, 0 in region 0).
import os
T = os.path.expanduser('~/g2r4/v/src/c/')
def sub(fn, old, new, count=1):
    s = open(T + fn).read(); assert s.count(old) == count, (fn, old[:60], s.count(old)); open(T + fn, 'w').write(s.replace(old, new))
sub('prove_vc.c', '''static Val path_load(Ctx *x, St *s, uint32_t ld)''', '''static unsigned g4inloop(Ctx *x)
{
    uint32_t c;
    for (c = 0; c < x->nblk; c++)
        if (x->cut[c] && x->body[(size_t)c * x->nblk + x->curblk])
            return 1;
    return 0;
}
static unsigned g4head(Ctx *x) { return x->cur ? (unsigned)x->L->b.data[x->regs.data[x->cur].blk].pos : 0; }

static Val path_load(Ctx *x, St *s, uint32_t ld)''')
sub('prove_vc.c', '''snprintf(k, sizeof k, "ST@%u@F:%d:%u", x->cur, ha, ha < 0 ? 0 : o2);''', '''snprintf(k, sizeof k, "ST@%u@F:%d:%u@%u@%u", x->cur, ha, ha < 0 ? 0 : o2, (unsigned)x->L->b.data[x->curblk].pos, g4inloop(x));''')
sub('prove_vc.c', '''snprintf(k, sizeof k, "ST@%u@E:%d", x->cur, ptr_root(x, lv));''', '''snprintf(k, sizeof k, "ST@%u@E:%d@%u@%u", x->cur, ptr_root(x, lv), (unsigned)x->L->b.data[x->curblk].pos, g4inloop(x));''')
sub('prove_vc.c', '''snprintf(k, sizeof k, "LD@%u@F:%d:%u", x->cur, p.al, off);''', '''snprintf(k, sizeof k, "LD@%u@F:%d:%u@%u", x->cur, p.al, off, g4head(x));''')
sub('prove_vc.c', '''snprintf(k, sizeof k, "LD@%u@E:%d", x->cur, p.al);''', '''snprintf(k, sizeof k, "LD@%u@E:%d@%u", x->cur, p.al, g4head(x));''')
print("patched5")
