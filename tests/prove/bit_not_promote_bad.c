/* ~c on an unsigned char promotes to int first: ~c is -1 - c, in [-256, -1], never the 8-bit value 255 - c.
   -(~c) is c + 1, in [1, 256]: a[-(~c)] reads a[256] at c = 255, one past 256 elements. */
int back(int *a, unsigned char c)
{
#pragma cereal requires $len(a) >= 256
    return a[-(~c)];
}
