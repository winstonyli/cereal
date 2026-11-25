/* A store through a pointer cast to a narrower integer type is refused. */
void put(int *p)
{
#pragma cereal requires $len(p) >= 1
    *(short *)p = 1;
}
