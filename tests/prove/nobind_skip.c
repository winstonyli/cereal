/* A jump past a pointer local's declaration leaves it unset: in a body with a label no pointer local is bound to its
 * initialiser's allocation (`nobind`, src/c/prove_scan.c), so a read after the label is not proved from the initialiser. */
int skip(int *a, int k)
{
#pragma cereal requires $len(a) >= 4
    if (k)
        goto L;
    {
        int *p = a;
    L:
        return p[2];
    }
}

int skip_off(int *a, int k)
{
#pragma cereal requires $len(a) >= 4
    if (k)
        goto L;
    {
        int *p = a + 1;
    L:
        return p[2];
    }
}

/* no label: the local is bound and the read is proved */
int bound(int *a, int k)
{
#pragma cereal requires $len(a) >= 4
    int *p = a;
    if (k)
        return 0;
    return p[2];
}
