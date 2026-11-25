/* A prototype's unnamed parameter keeps the positions of the ones after it: the requires on `n` and `b` bind the definition's
   second and third parameters. */
#pragma cereal requires $len(b) >= 3 && n == 7
int pick(int, int *b, int n);

int pick(int u, int *b, int n)
{
    return b[2] + u * 0;
}
