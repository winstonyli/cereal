/* Each function names one field shape the prover refuses (one reason each). */
struct B { int a : 3; int b; };
union U { int i; int j; };
struct W { union U u; int k; };
struct V { volatile int v; int k; };
struct P { char c; int i; } __attribute__((packed));
struct A { int n; char name[16]; };
struct Q { int *ptr; int k; };
struct S { int x; int y; };
struct Inc;

int bitf(struct B *p) { return p->a; }
int unio(struct W *p) { return p->u.i; }
int vol(struct V *p) { return p->v; }
int pack(struct P *p) { return p->i; }
int arr(struct A *p) { return p->name[0]; }
int ptrf(struct Q *p) { return *p->ptr; }
int addr(struct S *p) { int *q = &p->x; return *q; }
int copy(struct S *p, struct S *q) { *p = *q; return 0; }
int incomp(struct Inc *p) { return 0; }
