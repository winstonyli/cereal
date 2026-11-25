/* Partial correctness: the callee's contract is trusted, also for the function being proved. */
#pragma cereal requires n > 0
int rec_req(int n);
int rec_req(int n)
{
    return rec_req(n);
}
#pragma cereal ensures return == 0
int rec_ens(int x);
int rec_ens(int x)
{
    return rec_ens(x);
}
#pragma cereal ensures return == 1
int is_even(int n);
int is_odd(int n)
{
#pragma cereal ensures return == 1
    return is_even(n);
}
