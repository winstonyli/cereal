#include "hdr.h"
int use2(int a, char *b);
int f6(struct S *s) { return use2(s->buf[0], s->buf = mk(8)); }
int f6b(struct S *s) { return use2(s->buf[0], mk(8)) + (s->buf = mk(8))[0]; }
int f6c(struct S *s) { return (s->buf = mk(8)) != 0 ? s->buf[0] : 0; }
