/* A callee whose contract does not lower (an __int128 ensures, a slice comparison) is refused at the call: its requires could not be checked. */
#pragma cereal requires x > 0
#pragma cereal ensures (__int128)return == 5
int f(int x);
int g(int x)
{
#pragma cereal ensures return == 5
    return f(x);
}
#pragma cereal requires a[0:1] == a[0:1] && x > 0
int s(int *a, int x);
int h(int *a)
{
#pragma cereal requires $len(a) >= 1
    return s(a, -1) * 0;
}
