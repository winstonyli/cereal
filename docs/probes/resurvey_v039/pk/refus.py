import re, sys, os, collections
d = sys.argv[1]
seen = {}
for f in sorted(os.listdir(d)):
    for ln in open(os.path.join(d, f), encoding='utf-8', errors='replace'):
        m = re.match(r'^([A-Za-z_0-9]+): unsupported: (.*)$', ln.rstrip('\n'))
        if m:
            fn, r = m.group(1), m.group(2)
            if fn not in seen:
                seen[fn] = (r, f)
def norm(r):
    r = r.split(';')[0]
    r = re.sub(r'\b[A-Za-z_][A-Za-z_0-9]*\(\)', 'F()', r)
    r = re.sub(r'(the |a |an )?(pointer|value|argument|operand|result)? ?[a-z_0-9]+ to a non-integer', 'X to a non-integer', r)
    return r.strip()
c = collections.Counter(norm(r) for r, f in seen.values())
print(len(seen))
for k, v in c.most_common(int(sys.argv[2]) if len(sys.argv) > 2 else 70):
    print(v, k)
