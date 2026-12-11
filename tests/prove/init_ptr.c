/* W6 (docs/PROVE_POINTEE_C1_PLAN.md): an initialiser that puts a pointer into a struct or array local is refused.  The initialiser's
 * values are evaluated and dropped, so the pointer field would read as an object of its own, apart from q: each refused function
 * below proved its divisor, which is 0. */
struct S { char *p; long n; };
struct O { struct S in; long k; };
struct T { char *a[2]; long n; };
int flat(char *q) { q[0] = 1; struct S o = { q, 0 }; o.p[0] = 0; return 10 / q[0]; }
int designated(char *q) { q[0] = 1; struct S o = { .p = q }; o.p[0] = 0; return 10 / q[0]; }
int nested(char *q) { q[0] = 1; struct O o = { { q, 0 }, 0 }; o.in.p[0] = 0; return 10 / q[0]; }
int array_member(char *q) { q[0] = 1; struct T o = { { q, q }, 0 }; o.a[0][0] = 0; return 10 / q[0]; }
int copied(char *q) { struct S t = { 0, 0 }; struct S u = t; q[0] = 1; u.p[0] = 0; return 10 / q[0]; }
int literal(void) { struct S o = { "ab", 0 }; return o.p[0]; }

/* what still translates: no pointer goes in */
struct P { int x; int y; };
struct Q { struct P in; int v[2]; };
int nulls(void) { struct S o = { 0, 5 }; return 10 / (int)o.n; }
int ints(void) { long v[3] = { 1, 2, 3 }; return (int)v[1]; }
int chars(void) { char a[8] = ""; return a[0]; }
int nested_ints(void) { struct Q o = { { 1, 2 }, { 3, 4 } }; return o.in.y + o.v[1]; }
int copied_ints(void) { struct P t = { 1, 2 }; struct P u = t; return u.x; }
