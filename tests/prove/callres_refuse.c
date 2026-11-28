/* What a call result still refuses (docs/PROVE_CALLRES_PLAN.md, R1). */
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
void r_discard_void(void) { malloc(8); }
void r_void_arg(void) { sink(malloc(8)); }
int r_cond(struct C *c) { struct N *p = lookup(c); if (p) return 1; return 0; }
int r_not(struct C *c) { return !lookup(c); }
int r_compare(struct C *c) { return lookup(c) == lookup2(c); }
int r_sum(struct C *a, struct C *b) { return lookup(a)->k + lookup(b)->k; }
int r_compound(struct C *c) { lookup(c)->k += 1; return 0; }
void r_memcpy(struct C *c, char *d) { memcpy(d, getbuf(c), 4); }
int r_indirect(struct C *c) { return gp(c)[0]; }
int r_cast_int(struct C *c) { return ((long)lookup(c)) != 0; }
