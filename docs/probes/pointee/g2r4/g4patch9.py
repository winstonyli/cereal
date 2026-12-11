# patch 9: U as the plan specifies it after round 4.  member_alone counts the named leaves over the member's bytes, descending through
# unnamed struct and union members at their summed offsets; an unnamed non-record field (padding) is no leaf; a member of unknown or
# zero size shares nothing.  (Unflagged: the scan's own use of member_alone changes too; flag u still gates the field_chain call.)
import os
T = os.path.expanduser('~/g2r4/v/src/c/')
def sub(fn, old, new):
    s = open(T + fn).read(); assert s.count(old) == 1, (fn, old[:60], s.count(old)); open(T + fn, 'w').write(s.replace(old, new))
sub('prove_scan.c', '''static bool member_alone(Ctx *x, uint32_t fl)
{''', '''static unsigned leaves_over(Ctx *x, const Record *r, uint64_t base, uint64_t lo, uint64_t hi)
{
    TypeTable *tt = &x->c->tt;
    unsigned n = 0;
    uint32_t i;
    bool ok;
    for (i = 0; i < r->nfields; i++) {
        const Field *f = &tt->fields.data[r->fields + i];
        uint64_t flo = base + f->off_bits / 8, fhi;
        if (!f->name) {
            if (!f->width && type_is_record(tt, f->ty))
                n += leaves_over(x, type_record(tt, f->ty), flo, lo, hi);
            continue;
        }
        fhi = f->width ? base + (f->off_bits + f->width + 7) / 8 : flo + type_size(tt, f->ty, &ok);
        n += flo < hi && lo < fhi;
    }
    return n;
}

static bool member_alone(Ctx *x, uint32_t fl)
{''')
sub('prove_scan.c', '''    if (!ok)
        return false;
    for (i = 0; i < r->nfields; i++) {
        const Field *f = &tt->fields.data[r->fields + i];
        uint64_t flo = f->off_bits / 8, fhi = f->width ? (f->off_bits + f->width + 7) / 8 : flo + type_size(tt, f->ty, &ok);
        if (flo < hi && lo < fhi)
            n += f->name && flo == lo ? 1 : 2;      /* an unnamed field (an anonymous union or struct holds the member) is not the member */
    }
    return n == 1;''', '''    if (!ok || hi == lo)
        return true;
    n = leaves_over(x, r, 0, lo, hi);
    (void)i;
    return n == 1;''')
print("patched9")
