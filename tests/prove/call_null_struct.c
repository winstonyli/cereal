/* A NULL given to a struct pointer is refused: the callee assumes one element (docs/PROVE_NULL_PLAN.md, N3). */
struct S { int x; };
int get(struct S *s);
int nul(void) { return get(0); }
