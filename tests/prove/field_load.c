/* A field loads from its own array; p->f at offset 0 owes no bounds goal (a struct pointer parameter has at least one element). */
struct S { int x; int y; };

int same(struct S *p)
{
#pragma cereal ensures return == 0
    return p->x - p->x;
}

int twice(struct S *p)
{
#pragma cereal ensures return == 0
    int a = p->x;
    if (a != p->x)
        return 1;
    return 0;
}

int first(struct S *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 0
    return p->y - p->y;
}

int bad(struct S *p)
{
#pragma cereal ensures return == 0
    return p->x;
}
