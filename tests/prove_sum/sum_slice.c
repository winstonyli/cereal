/* A slice-equality spec is usable in a body proof but not at a call site. */
void copy(char *dst, const char *src, unsigned n)
{
#pragma cereal requires n <= $len(dst) && n <= $len(src)
#pragma cereal ensures dst[0:n] == src[0:n]
    unsigned i;
    for (i = 0; i < n; i++)
        dst[i] = src[i];
}
