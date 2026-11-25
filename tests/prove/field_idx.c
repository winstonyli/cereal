/* p[i].f and (p+k)->f owe i < $len(p); p->f at offset 0 owes nothing. */
struct S { int x; int y; };

int ok(struct S *p, unsigned i)
{
#pragma cereal requires i < $len(p)
    return p[i].y;
}

int unchecked(struct S *p, unsigned i)
{
    return p[i].y;
}

int at_len(struct S *p)
{
#pragma cereal requires $len(p) == 1
    return p[1].x;
}

int plus_one(struct S *p)
{
#pragma cereal requires $len(p) == 1
    return (p + 1)->x;
}

int plus_zero(struct S *p)
{
#pragma cereal requires $len(p) == 1
    return (p + 0)->x;
}

int neg(struct S *p, int i)
{
#pragma cereal requires i < 0
    return p[i].x;
}
