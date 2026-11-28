/* The type of a void-pointer call result is the outermost pointer cast above it; a typed result keeps its own (docs/PROVE_CALLRES_PLAN.md, R1). */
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
int cast_field(struct C *c) { return ((struct N *)generic(c))->k; }
int cast_local(struct C *c) { struct N *n = generic(c); return n->k; }
int cast_int(struct C *c) { return ((int *)generic(c))[0]; }
int malloc_local(void) { struct N *n = malloc(sizeof *n); n->k = 1; return n->k; }
int viewed_char(struct C *c) { return ((char *)getbuf(c))[0]; }
int viewed_chain(struct C *c) { struct N *p = (struct N *)(void *)lookup(c); return p->k; }
int through_void(struct C *c) { void *v = lookup(c); struct N *p = v; return p->k; }
