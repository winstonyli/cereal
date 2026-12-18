/* A parameter stored before a loop reaches the loop head with the stored value, not its entry variable (docs/PROVE_LOOP_ENTRY_PLAN.md;
 * the loop forgets only the cells its own body stores): n * 2 reaches the head here, so reusing the entry variable as the cell would
 * prove the bounds write.  The witness shows n as its entry value. */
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
