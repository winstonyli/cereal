/* $len(p+k) is what remains past the offset, 0 at or past the end. */
int a(int *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures $len(p + 1) >= $len(p)
    return 0;
}

int b(int *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures $len(p + 1) < $len(p)
    return 0;
}

int c(int *p)
{
#pragma cereal requires $len(p) == 0
#pragma cereal ensures $len(p + 1) == 0
    return 0;
}

int d(int *p, unsigned k)
{
#pragma cereal requires k > $len(p)
#pragma cereal ensures $len(p + k) == 0
    return 0;
}
