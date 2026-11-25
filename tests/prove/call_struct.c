/* A struct-pointer parameter points to at least one element: a call owes it, with or without a contract. */
struct S { int x; int y; };
int get(struct S *s);
int ok(struct S *s) { return get(s); }
int off(struct S *s) { return get(s + 1); }
