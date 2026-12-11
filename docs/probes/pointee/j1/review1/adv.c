#include "hdr.h"
/* noc0: a store to s[i] with an earlier non-call store to the same cell */
int c0_fp(struct S *s, char *a, long i)
{
    s->buf = a;
    s[i].buf = mk(8);
    a[0] = 1;
    s->buf[0] = 2;
    return 10 / (a[0] - 2);       /* real: i != 0 gives a[0] == 2, div by zero */
}
/* nov: store value identity */
#pragma cereal ensures return != s->buf
char *nov_ne(struct S *s) { s->buf[0] = 0; return s->buf = mk(8); }
#pragma cereal ensures return == s->buf
char *nov_eq(struct S *s) { s->buf[0] = 0; return s->buf = mk(8); }
/* nopar: child path survives the store */
int child_fp(struct S *s)
{
#pragma cereal requires (s->nx->buf) >= 101
    s->nx = (struct S *)mk(8);
    return s->nx->buf[100];     /* must not be proved */
}
/* nolb: bound alias */
int lb_fp(struct S *s)
{
    char *o = s->buf;
    s->buf = mk(8);
    s->buf[0] = 2;
    return 10 / (o[0] - 1);     /* o is the old object: o[0] may be 1; model o[0]==2 */
}
/* noptr: pointer entry (stored local) */
int pt_fp(struct S *s, long n)
{
    char *o = s->buf;
    o++;
    s->buf = mk(8);
    s->buf[1] = 2;
    return 10 / (o[0] - 1);
}
/* noarr */
int arr_fp(struct S *s)
{
#pragma cereal requires (s->buf) >= 1
    s->buf[0] = 1;
    s->buf = mk(8);
    if (s->buf[0] != 1) return 1 / (int)s->n;
    return 0;
}
