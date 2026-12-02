/* A parameter stored before a loop is havoced at the loop head (k3): reusing its entry variable as the cell would prove the bounds
 * write.  The witness shows n as its entry value (a havoced cell must not take the p<i>_ name). */
int before_loop_bad(int *a, int n)
{
#pragma cereal requires n <= $len(a)
    int i;
    n = n * 2;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && i <= n
        a[i] = 0;
    }
    return 0;
}
