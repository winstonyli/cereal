#include <stdarg.h>
int vf(int n, ...)
{
#pragma cereal ensures return == n
    va_list ap;
    va_start(ap, n);
    int x = va_arg(ap, int);
    va_end(ap);
    return n + x - x;
}
int vg(int n, ...)
{
#pragma cereal requires n > 0
#pragma cereal ensures return == 7
    return 7;
}
int c1(void)
{
#pragma cereal ensures return == 3
    return vf(3);
}
int c2(void)
{
#pragma cereal ensures return == 3
    return vf(3, 9);
}
int c3(void)
{
#pragma cereal ensures return == 7
    return vg(0);
}
int c4(void)
{
#pragma cereal ensures return == 7
    return vg(1);
}
int c5(void)
{
#pragma cereal ensures return == 7
    return vg(1, 2, 3);
}
int u(int a);
int uu();
int c6(void)
{
    return uu(1);
}
