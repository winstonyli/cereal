# patch 6: with G4 flag u, field_chain refuses a member that is not the only named field over its bytes (an anonymous union's member):
# two models of one memory.  Measures what the rule costs on the corpus (run `u` against base).
import os
T = os.path.expanduser('~/g2r4/v/src/c/')
def sub(fn, old, new):
    s = open(T + fn).read(); assert s.count(old) == 1, (fn, old[:60], s.count(old)); open(T + fn, 'w').write(s.replace(old, new))
sub('prove_scan.c', '''bool field_chain(Ctx *x, uint32_t n, uint32_t *deref, uint32_t *off, const char **why)
{''', '''static bool member_alone(Ctx *x, uint32_t fl);
bool field_chain(Ctx *x, uint32_t n, uint32_t *deref, uint32_t *off, const char **why)
{''')
sub('prove_scan.c', '''        if ((*why = qual_why(x, t->ty, true)))
            return false;''', '''        if ((*why = qual_why(x, t->ty, true)))
            return false;
        if (g4('u') && !member_alone(x, n)) {
            *why = "a member that shares its bytes with another (an anonymous union)";
            return false;
        }''')
print("patched6")
