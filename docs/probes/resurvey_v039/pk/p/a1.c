/* row 316 / 317 / 362: pointer ?: register, string literals, return literal, strlen */
const char *plural(int n) { return n == 1 ? "" : "s"; }
int litlen(void) { const char *s = "abc"; return s[1]; }
int litb(int i) { const char *s = "abc"; return s[i]; }
const char *lret(void) { return "abc"; }
int pick(int c, const char *a, const char *b) { const char *p = c ? a : b; return p[0]; }
