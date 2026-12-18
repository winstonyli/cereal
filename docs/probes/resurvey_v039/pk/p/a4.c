/* row 386 ptrdiff, row 371 ordering */
struct S { int a; int b; };
long pd(int *p, int *q) { return q - p; }
int ord(int *p, int *q) { return p < q; }
long mp(struct S *p) { return (char *)&p->b - (char *)p; }
