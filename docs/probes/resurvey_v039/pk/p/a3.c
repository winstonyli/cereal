/* rows 340 341 338 342: record by value shapes */
struct S { int a; int b; };
struct A { int a[2]; int b; };
void cl(struct S *p) { *p = (struct S){1, 2}; }
void cp(struct S *d, struct S *s) { __builtin_memcpy(d, s, sizeof *d); }
void cz(struct S *d) { __builtin_memset(d, 0, sizeof *d); }
int ex(struct S *p, struct S *q) { return (*p = *q).a; }
void ca(struct A *d, struct A *s) { *d = *s; }
