int use(int *p);
int callreq(int *a, int c)
{
#pragma cereal requires $len(a) >= 4
    return use(a);
}
