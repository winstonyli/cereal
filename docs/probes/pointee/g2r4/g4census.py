# usage: g4census.py <outdir_base> [<bypass name> ...]  : refusal census of the baseline + "only" counts from bypass runs (out/<name>)
import sys, re, collections, os
src = open("/home/winstonyli/proto-runs/cmp.py").read().split("b = parse")[0]
exec(src)
OUT = os.path.expanduser("~/g2r4/out/")
def uni(d):
    p = parse(d); u = {}
    for (f, fn), v in sorted(p.items()):
        if fn not in u or (v["tr"] and not u[fn]["tr"]): u[fn] = dict(v, file=f)
    return u
def norm(w):
    w = re.sub(r"^the (pointer|object|global, static or function|pointer local|pointer register|member) \S+", r"the \1 X", w)
    w = re.sub(r"^a field of the integer pointer \S+", "a field of the integer pointer X", w)
    w = re.sub(r"^the (\S+) operation.*", r"the \1 operation", w)
    return w
b = uni(OUT + "base")
bad = {k: v for k, v in b.items() if not v["tr"]}
print("functions", len(b), "translated", sum(v["tr"] for v in b.values()), "not translated", len(bad))
notes = {k: v["why"].split("; ") for k, v in bad.items()}
first = collections.Counter(norm(n[0]) for n in notes.values())
print("\n== first refusal note per untranslated function (top 25 of %d distinct); the note order is the scan's (scan notes are listed together, in scan order; an evaluator refusal is a single note)" % len(first))
for w, c in first.most_common(25): print("%5d  %s" % (c, w[:140]))
anyc = collections.Counter(norm(m) for n in notes.values() for m in set(n))
print("\n== (for reference) functions naming the note anywhere, top 12")
for w, c in anyc.most_common(12): print("%5d  %s" % (c, w[:120]))
# class by note text
cls = {
 "a  pointer store to a field / through a pointer": lambda m: m.startswith("a field that is not one of the pointer's integer arrays") or m.startswith("a pointer that is not a parameter plus an index") or m.startswith("a store through a view"),
 "b  T** / pointer-to-pointer ('the pointer X to a non-integer', 'a pointer element')": lambda m: re.match(r"the pointer .* to a non-integer", m) is not None,
 "c  NULL/int write to a pointer local ('a pointer assigned a non-pointer')": lambda m: m.startswith("a pointer assigned a non-pointer"),
 "d  'the pointer local X'": lambda m: m.startswith("the pointer local "),
 "e  'an assignment to a parameter or a pointer'": lambda m: m.startswith("an assignment to a parameter or a pointer"),
 "f  'a comparison or pointer used as a value' (pointer parameter assigned)": lambda m: m.startswith("a comparison or pointer used as a value"),
}
print("\n== by message text (NOT bypass): functions whose FIRST note is of the class / whose ONLY notes (all of them) are of the class")
for name, f in cls.items():
    fi = sum(1 for n in notes.values() if f(n[0]))
    on = sum(1 for n in notes.values() if all(f(m) for m in n))
    print("%5d first  %5d all-notes-in-class   %s" % (fi, on, name))
print("\n== ONLY, by bypass (bypass the one refusal in a scratch build; the function translates): baseline-untranslated functions that the bypass run translates")
runs = {"a": "ca", "b": "cb", "c": "v2", "d": "cd", "e": "ce", "f": "cf"}
for k, nm in runs.items():
    if not os.path.isdir(OUT + nm): continue
    n = uni(OUT + nm)
    gain = [fn for fn in bad if n.get(fn, {"tr": False})["tr"]]
    reach = [fn for fn in gain if n[fn]["goals"]]
    print("%5d translate (%d reach)   bypass %s (run %s)" % (len(gain), len(reach), k, nm))
    if len(sys.argv) > 1 and k in sys.argv[1:]:
        print("      ", sorted(gain)[:40])
print("\n== where the functions of each class go when only that refusal is bypassed (their note in the bypass run, top 6): first-note-of-class functions that still do not translate")
for k, nm in runs.items():
    if not os.path.isdir(OUT + nm): continue
    n = uni(OUT + nm)
    f = list(cls.values())["abcdef".index(k)]
    still = [fn for fn in bad if f(notes[fn][0]) and not n.get(fn, {"tr": True})["tr"]]
    h = collections.Counter(norm(n[fn]["why"].split("; ")[0]) for fn in still)
    print(" bypass %s: %d still stopping; next notes: %s" % (k, len(still), "; ".join("%d %s" % (c, w[:60]) for w, c in h.most_common(6))))
