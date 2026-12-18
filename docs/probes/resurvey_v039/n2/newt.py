import sys
src = open("/home/winstonyli/proto-runs/cmp.py").read().split("b = parse")[0]
exec(src)
b = parse(sys.argv[1]); n = parse(sys.argv[2])
for k in sorted(n):
    if n[k]["tr"] and not b.get(k, {"tr": False})["tr"]:
        g = n[k]["goals"]
        print(k, "goals=%d proved=%d" % (len(g), sum(1 for x in g if x[1]=="proved")), "was:", b[k]["why"][:150])
