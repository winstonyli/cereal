int sl_pe4(int *a)
{
#pragma cereal requires $len(a) >= 3
    int *q = a;
    a[0] = 5;
    q[1] = 0;
    return 10 / a[0];
}
int sl_w4(unsigned char *b)
{
#pragma cereal requires $len(b) >= 2
    b[0] = 5;
    b[1] = 0;
    return 10 / b[0];
}
int sl_st15(int *a, int n)
{
#pragma cereal requires $len(a) >= 40 && n >= 1 && n < 20
    a[1] = 5;
    a[2] = 0;
    return 10 / a[1];
}
