/* A pointer field inside an object is a path allocation named s->p (L1). */
struct N { int *p; int d; };
int through_field(int i)
{
    struct N n;
    return n.p[i];
}
