/* A call result stored into a pointer field carries the length its contract gives (docs/PROVE_STORED_LEN_PLAN.md, S3).  The callees of
 * pp_fresh.c have no contract; these do. */
struct N { int x; };
struct S { char *buf; long n; int *ip; long *lp; struct N *nd; };
char *mk(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) >= n
    ;
}
int *imk(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) >= n
    ;
}
void *alloc(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) >= n
    ;
}
void *alloc_eq(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) == n
    ;
}
int direct(struct S *s) { s->buf = mk(8); return s->buf[7]; }       /* proved */
int over(struct S *s) { s->buf = mk(8); return s->buf[8]; }         /* not proved */
int viavoid(struct S *s) { s->ip = alloc(8 * sizeof(int)); return s->ip[7]; }       /* proved */
int viavoid_over(struct S *s) { s->ip = alloc(8 * sizeof(int)); return s->ip[8]; }  /* not proved */
int viavoid_60(struct S *s) { s->lp = (long *)alloc(60); return s->lp[6] + s->lp[7]; }      /* [6] proved, [7] not: 60 bytes are seven longs */
int lazy(struct S *s)       /* proved on both paths: the entry length, or the stored one */
{
#pragma cereal requires $len(s->buf) >= 8
    if (!s->n) s->buf = mk(8);
    return s->buf[7];
}
int merge(struct S *s, int c)       /* [1] proved on both paths, [7] only where the store ran */
{
#pragma cereal requires $len(s->buf) >= 2
    if (c) s->buf = mk(8);
    return s->buf[1] + s->buf[7];
}
int grow(struct S *s, long i)       /* proved */
{
#pragma cereal requires i >= 0 && i < 100
    s->buf = mk(i + 1);
    return s->buf[i];
}
int two(struct S *s) { s->buf = mk(8); s->buf = mk(2); return s->buf[7]; }      /* not proved: the second store's length */
int other_size(struct S *s) { s->lp = (long *)imk(8); return s->lp[0]; }        /* not proved: eight ints are not eight longs, the length stays unknown */
void loopfill(struct S *s, long n)      /* proved: the fresh store runs once, before the loop, and the loop stores nothing that names it (PROVE_LOOP_ENTRY_PLAN.md) */
{
#pragma cereal requires n >= 0 && n < 1000
    s->buf = mk(n);
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        s->buf[i] = 0;
    }
}
void loopfill_inv(struct S *s, long n)  /* proved with the length in the invariant */
{
#pragma cereal requires n >= 0 && n < 1000
    s->buf = mk(n);
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && $len(s->buf) >= n
        s->buf[i] = 0;
    }
}
int prev_iter(struct S *s, long n)      /* the read before the store sees the previous iteration's object: not proved */
{
    int r = 0;
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        r += s->buf[7];
        s->buf = mk(8);
    }
    return r;
}
int same_iter(struct S *s, long n)      /* proved */
{
    int r = 0;
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        s->buf = mk(8);
        r += s->buf[7];
    }
    return r;
}
int after_loop(struct S *s, long n)     /* not proved: the loop may not have run */
{
    for (long i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        s->buf = mk(8);
    }
    return s->buf[7];
}
void pin(struct S *s)       /* not proved: the old object had ten bytes, the new one eight */
{
#pragma cereal requires $len((char *)s->lp) == 10
#pragma cereal ensures $len((char *)s->lp) >= 10
    s->lp = alloc_eq(8);
}
struct N *nmk(long n)
{
#pragma cereal requires n >= 0
#pragma cereal ensures $len(return) >= n
    ;
}
void other(struct S *s);
int pointee(struct S *s) { s->nd = nmk(2); return s->nd[1].x; }     /* proved */
int local_holder(void) { struct S o; o.n = 0; o.buf = mk(5); return o.buf[4]; }    /* proved */
int narrower(struct S *s) { s->ip = (int *)mk(8); return s->ip[0]; }    /* not proved: eight chars carried as ints would be too many, the length stays unknown */
int then_call(struct S *s) { s->buf = mk(8); other(s); return s->buf[7]; }  /* proved under the assumption that a call does not re-point a field */
