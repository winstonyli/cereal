/* A divisor the contract says is nonzero owes nothing, and the quotient never exceeds the dividend. */
unsigned quot(unsigned n, unsigned d)
{
#pragma cereal requires d != 0
#pragma cereal ensures return <= n
    return n / d;
}
