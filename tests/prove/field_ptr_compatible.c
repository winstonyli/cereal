/* A struct view through a pointer of another struct type is refused. */
struct S { int x; };
struct T { int x; };

int f(struct S *p)
{
    return ((struct T *)p)->x;
}
