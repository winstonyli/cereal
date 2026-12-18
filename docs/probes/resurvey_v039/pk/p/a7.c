/* row 369 nullness retest; row 357 / 358 */
struct S { int *buf; };
int rt(struct S *s, int *a) {
#pragma cereal requires $len(s) >= 1 && $len(a) >= 1
    if (!s->buf) return 0;
    if (!s->buf) return a[100];
    return 1; }
