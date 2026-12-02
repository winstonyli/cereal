/* KNOWN false proof (k3, PARKED.md "Unsequenced access in --prove"): n-- and the read of n are unsequenced (C11 6.5p2, undefined),
 * and the evaluator takes them left to right (index 1); the other order indexes 2, past the end.  The prover prints proved; this pin
 * flips when x1's non-interference goals land. */
int unseq_bad(int *a, int n)
{
#pragma cereal requires n == 1 && $len(a) == 2
    return a[n-- + n];
}
