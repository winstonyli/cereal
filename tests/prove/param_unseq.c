/* n-- and the read of n are unsequenced (C11 6.5p2, undefined): the `unsequenced access` goal fails (x1 T1).  The evaluator takes
 * them left to right (index 1), so the bounds read still proves for that order; the other order indexes 2, past the end.  Before T1
 * the prover printed proved alone (k3). */
int unseq_bad(int *a, int n)
{
#pragma cereal requires n == 1 && $len(a) == 2
    return a[n-- + n];
}
