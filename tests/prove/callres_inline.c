/* A call's pointer result used inline is one allocation per call node, the same as one reached through a local alias (docs/PROVE_CALLRES_PLAN.md, R1). */
#include <stdlib.h>
#include <string.h>
struct N { int k; int j; struct N *next; int m; };
struct C { int nn; int *nodes; struct N *pool; };
struct N *lookup(struct C *c);
struct N *lookup2(struct C *c);
int *getbuf(struct C *c);
void *generic(struct C *c);
char *getstr(struct C *c);
void use(int *p);
void usen(struct N *p);
void poke(struct C *c);
void sink(void *p);
struct N *ident(struct N *n);
int *(*gp)(struct C *);
int rd(struct C *c) { return lookup(c)->k; }
void wr(struct C *c) { lookup(c)->k = 5; }
int buf(struct C *c, int i) { return getbuf(c)[i]; }
void addr(struct C *c) { use(&lookup(c)->m); }
void passes(struct C *c) { usen(lookup(c)); }
int chain(struct C *c) { return lookup(c)->next->k; }
int deref_star(struct C *c) { return *getbuf(c); }
int storeread(struct C *c) { lookup(c)->k = 4; return lookup(c)->k; }
int twostmt(struct C *c) { int a = lookup(c)->k; int b = lookup(c)->k; return a + b; }
int ident_eq(struct N *n) { struct N *a = ident(n); a->k = 1; n->k = 2; return a->k; }
int loop_inline(struct C *c, int n) { int s = 0, i; for (i = 0; i < n; i++) s += lookup(c)->k; return s; }
int loop_buf(struct C *c, int n) { int i; for (i = 0; i < n; i++) getbuf(c)[i] = i; return 0; }
struct N *ret_call(struct C *c) { return lookup(c); }
int *ret_plus(struct C *c) { return getbuf(c) + 1; }
void discard(struct C *c) { lookup(c); }
