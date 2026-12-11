#include "hdr.h"
char *mk(long n);
int loop_then_fresh(struct S *s, long n)
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        s->buf[i] = 0;
    }
    s->buf = mk(8);
    return s->buf[0];
}
int loop_no_fresh(struct S *s, long n)
{
#pragma cereal requires n >= 0 && $len(s->buf) >= (unsigned long)n
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        s->buf[i] = 0;
    }
    return s->buf[0];
}
