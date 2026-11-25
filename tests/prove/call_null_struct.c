/* A null pointer argument has no allocation: refused. */
struct S { int x; };
int get(struct S *s);
int nul(void) { return get(0); }
