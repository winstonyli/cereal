/* A quantified slice invariant over fixed arrays with a call result read before the loop: the width's arrays are one array of arrays, and the slice quantifies over the
 * 64-bit unit index of a constant slot.  (A 128-bit index made the invariant-preserved query `unknown` after about a minute.) */
#pragma cereal ensures $len(return) >= 4
char *mk(void);
char *copy(char *dst, const char *src, unsigned long n)
{
#pragma cereal requires n <= $len(dst) && n <= $len(src)
#pragma cereal ensures dst[0:n] == src[0:n]
    unsigned long i;
    char *r = mk();
    char z = r[0];
    for (i = 0; i < n; i++) {
#pragma cereal invariant i <= n && dst[0:i] == src[0:i]
        dst[i] = src[i];
    }
    return dst + (z & 0);
}
