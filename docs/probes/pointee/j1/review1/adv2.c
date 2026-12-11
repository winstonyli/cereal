#include "hdr.h"
/* nov: store value identity */
char *nov_ne(struct S *s)
{
#pragma cereal ensures return != s->buf
    s->buf[0] = 0;
    return s->buf = mk(8);
}
char *nov_eq(struct S *s)
{
#pragma cereal ensures return == s->buf
    s->buf[0] = 0;
    return s->buf = mk(8);
}
/* nopar: child path survives the store */
int child_fp(struct S *s)
{
#pragma cereal requires $len(s->nx->buf) >= 101
    s->nx = (struct S *)mk(8);
    return s->nx->buf[100];     /* must not be proved */
}
int child_fp2(struct S *s)
{
    s->nx->buf[0] = 2;
    s->nx = (struct S *)mk(8);
    return 10 / (s->nx->buf[0] - 1);
}
int child_fp3(struct S *s)
{
    int r = s->nx->n;
    s->nx->n = 5;
    s->nx = (struct S *)mk(8);
    return 10 / (int)(s->nx->n - 5);     /* must not be proved */
}
/* noarr */
int arr_fp(struct S *s)
{
#pragma cereal requires $len(s->buf) >= 1
    s->buf[0] = 1;
    s->buf = mk(8);
    if (s->buf[0] != 1) return 1 / (int)s->n;
    return 0;
}
/* nocz: a pointer cell held by P stored before the re-point */
int cz(struct S *s, struct S *t)
{
    s->nx->nx = t;
    s->nx = (struct S *)mk(8);
    return 0;
}
