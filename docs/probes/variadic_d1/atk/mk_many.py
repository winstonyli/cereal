n = 70
args = ", ".join("a[%d]" % (i % 4) for i in range(n))
args2 = ", ".join("x + %d" % i for i in range(n))
args3 = ", ".join("(a[%d] = %d)" % (i % 4, i) for i in range(n))
print("int vp(const char *f, ...);\nint g();")
print("int m1_ok(int *a, int x)\n{\n#pragma cereal requires $len(a) >= 4\n    return vp(\"x\", %s);\n}" % args)
print("int m2_ok(int x)\n{\n    return vp(\"x\", %s);\n}" % args2)
print("int m3_bad(int *a)\n{\n#pragma cereal requires $len(a) >= 4\n    return vp(\"x\", %s);\n}" % args3)
print("int m4_ok(int *a, int x)\n{\n#pragma cereal requires $len(a) >= 4\n    return g(%s);\n}" % args)
