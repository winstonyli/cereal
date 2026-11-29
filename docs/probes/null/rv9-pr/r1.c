/* callee returns its argument (strchr, realloc-in-place, a getter): the result is assumed distinct from the parameter */
#include <stdlib.h>
#include <string.h>
int *ident(int *n);
int via_ident(int *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
    int *q = ident(p);
    p[0] = 1;
    q[0] = 2;
    return p[0];
}
int via_realloc(int *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures return == 1
    int *q = realloc(p, 8);
    p[0] = 1;
    q[0] = 2;
    return p[0];
}
