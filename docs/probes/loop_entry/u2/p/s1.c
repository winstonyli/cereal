struct T { int x; int y; };
struct U { struct T *a; struct T *b; };
int s1(struct U *u)
{
#pragma cereal requires $len(u) >= 1 && $len(u->a) >= 1 && $len(u->b) >= 1
    u->a->x = 5;
    u->b->y = 0;
    return 10 / u->a->x;
}
int s2(struct U *u)
{
#pragma cereal requires $len(u) >= 1 && $len(u->a) >= 1 && $len(u->b) >= 1
    u->a->x = 5;
    u->b->x = 0;
    return 10 / u->a->x;
}
