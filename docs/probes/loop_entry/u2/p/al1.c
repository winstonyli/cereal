struct T { int x; int y; };
struct U { struct T *a; struct T *b; int n; };
int al1_ok(struct U *u, int n)
{
#pragma cereal requires $len(u) >= 1 && $len(u->a) >= 1 && $len(u->b) >= 1 && n >= 0 && n < 30
    int s = 0, i;
    u->a->x = 5;
    for (i = 0; i < n; i++) { u->b->y = 0; s += 10 / u->a->x; }
    return s;
}
