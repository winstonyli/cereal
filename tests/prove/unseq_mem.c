/* KNOWN FALSE PROOFS (a2, 2026-12-02): an object modified and read unsequenced (C11 6.5p2: undefined behaviour).  The
 * evaluator reads operands left to right, so a proof holds for one of the orders C allows.  Each "proved" bounds read
 * below is wrong; the fix is the non-interference goal (PARKED.md "unsequenced access"), and this golden flips when it
 * lands.  `sequenced` is the honest neighbour: the same store in its own statement. */

/* mem3: a[0] is read and stored unsequenced; with the store first, the index is 2 */
int mem3(int *a, int *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) == 2
    a[0] = 0;
    return b[a[0] + (a[0] = 1)];
}

/* mem4: a[j] and a[0] are the same cell when j == 0 */
int mem4(int *a, int *b, int j)
{
#pragma cereal requires $len(a) >= 1 && j >= 0 && j < $len(a) && $len(b) == 2
    a[j] = 0;
    return b[a[j] + (a[0] = 1)];
}

/* loc: a local, decremented and read unsequenced; left to right the index is 1 + 0, but with the right operand read
 * first it is 1 + 1 */
int loc(int *a, int m)
{
#pragma cereal requires m == 1 && $len(a) == 2
    int i = m;
    return a[i-- + i];
}

/* sequenced: the store is its own statement, so the index is 1 and the proof is real */
int sequenced(int *a, int *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) == 2
    a[0] = 0;
    a[0] = 1;
    return b[a[0]];
}
