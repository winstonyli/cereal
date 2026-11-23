/* A bitwise operator in a spec is refused, not guessed. */
int get(int *a, unsigned n)
{
#pragma cereal requires $len(a) >= 8 && (n & 7) == 0
    return a[0];
}
