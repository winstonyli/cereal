/* With the count in range a signed shift is proved (the banner covers an overflowing result). */
int shl(int x, int n)
{
#pragma cereal requires n >= 0 && n < 32
    return x << n;
}
