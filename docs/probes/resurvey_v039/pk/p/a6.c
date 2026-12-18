/* row 396/397: loop varying index store, field overlap */
struct B { int y; };
struct A { int x; };
struct U { struct A *a; struct B *b; };
int al1(struct U *u) {
#pragma cereal requires $len(u) >= 1 && $len(u->a) >= 1 && $len(u->b) >= 1
    u->a->x = 5; u->b->y = 0; return 10 / u->a->x; }
int vi(int *a, int n) {
#pragma cereal requires $len(a) >= 10 && n >= 1 && n <= 5
    a[9] = 7;
    for (int i = 0; i < n; i++)
#pragma cereal invariant i >= 0 && i <= n
        a[i] = 1;
    return 10 / a[9]; }
