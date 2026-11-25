/* A store to one field leaves the other; a later load reads the stored value. */
struct S { int x; int y; };

int keep(struct S *p)
{
#pragma cereal ensures return == 0
    int old = p->y;
    p->x = 7;
    if (old != p->y)
        return 1;
    return 0;
}

int back(struct S *p)
{
#pragma cereal ensures return == 7
    p->x = 7;
    return p->x;
}

int bad(struct S *p)
{
#pragma cereal ensures return == 0
    p->x = 7;
    if (p->y != 7)
        return 0;
    return 1;
}
