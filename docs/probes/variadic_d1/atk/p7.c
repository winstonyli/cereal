struct R { int i; int j; };
struct R mkv(int, ...);
struct R mkp(struct R *, ...);
struct R mku();
int t01_taut(struct R *d) { *d = mkv(1, 2); return d->i == d->i; }
int t02_bad(struct R *d) { d->i = 5; *d = mkv(1); return 10 / d->i; }
int t03_ok(void) { struct R l = mkv(1); l.i = 5; return 10 / l.i; }
int t04_bad(void) { struct R l; l.i = 5; l = mkv(1); return 10 / l.i; }
int t05_bad(struct R *d) { d->i = 5; *d = mkp(d); return 10 / d->i; }
int t06_bad(struct R *d) { d->i = 5; mkv(1); return 10 / d->i; }
int t07_bad(struct R *d) { d->i = 5; mkp(d); return 10 / d->i; }
int t08_bad(void) { struct R l = mku(); return 10 / l.i; }
int t09_ok(void) { struct R l = mku(); l.j = 3; return 10 / l.j; }
int t10_bad(void) { struct R l = mku(); l.j = 3; mku(); return 10 / (l.j - 3); }
int t11_bad(struct R *d, int i) { d[0].i = 5; d[1] = mkv(i); return 10 / d[0].i; }
int t12_unseq(struct R *d, int i) { d[i] = mkv(i++); return 0; }
int t13_bad(struct R *d) { d->i = 1; *d = mkv(d->i = 0); return 10 / (d->i + 1 - 1); }
int t14_bad(struct R *d) { d->j = 5; *d = mkv(1); return 10 / d->j; }
int t15_ok(struct R *d) { d->j = 5; struct R t = d[0]; t = mkv(1); return 10 / (d->j); }
int t16_bad(struct R *d, struct R *e) { e->i = 5; *d = mkp(e); return 10 / e->i; }
int t17_bad(struct R *d, struct R *e) { e->i = 5; *d = mku(e); return 10 / e->i; }
int t18_ok(struct R *d, struct R *e) { *d = mku(e); return d->i - d->i; }
