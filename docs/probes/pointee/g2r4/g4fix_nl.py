import os
p = os.path.expanduser('~/g2r4/v/src/c/prove_state.c')
s = open(p).read()
bad = 'G4LOG %s %s:%u %s' + chr(10) + '", fn'
s = s.replace(bad, 'G4LOG %s %s:%u %s' + chr(92) + 'n", fn')
open(p, 'w').write(s)
