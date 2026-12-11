#include "hdr.h"
int f5(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 1
    s->buf = mk(8);
    if (!s->buf)
        return 1 / (int)(s->n - s->n);   /* reachable when mk returns NULL: must not be proved */
    return 0;
}
