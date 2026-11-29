/* Two call nodes from one macro body can share a source position; each is still its own allocation, with its own witness name (docs/PROVE_CALLRES_PLAN.md). */
struct C { int nn; };
struct N { int k; };
struct N *lookup(struct C *c);
#define GET(c) (lookup(c)->k)
int sum(struct C *c) {
    int a = GET(c);
    int b = GET(c);
    return a + b;
}
