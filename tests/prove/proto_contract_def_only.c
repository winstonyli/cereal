/* A prototype without specs and a definition with them: the definition's contract stands (a pin, no change from before). */
int f(int *a);

int f(int *a)
{
#pragma cereal requires $len(a) >= 2
    return a[1];
}
