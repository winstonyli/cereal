/* A load through a pointer cast to a narrower integer type is not the allocation's element: refused. */
int get(int *a)
{
#pragma cereal requires $len(a) >= 1
    return *(short *)a;
}
