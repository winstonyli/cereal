/* What a callee says about $len holds past the call, relative to the argument's offset. */
#pragma cereal requires $len(a) >= 1
#pragma cereal ensures return == 5
int five(int *a);
int use(int *p)
{
#pragma cereal requires $len(p) >= 3
#pragma cereal ensures return == 5
    return five(p + 1);
}
int too_short(int *p)
{
#pragma cereal requires $len(p) >= 1
    return five(p + 1);
}
