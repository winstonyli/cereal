/* An ensures reads a parameter's entry value (q1, k3): ens_entry proves only under that reading, ens_final_bad would prove under a
 * reading of the final value. */
int ens_entry(int *a, int n)
{
#pragma cereal requires n < 100
#pragma cereal ensures return == n
    n = n + 1;
    return n - 1;
}

int ens_final_bad(int *a, int n)
{
#pragma cereal requires n < 100
#pragma cereal ensures return == n
    n++;
    return n;
}
