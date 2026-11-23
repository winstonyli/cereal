/* Shifts are outside the supported fragment (PARKED.md). */
unsigned dbl(unsigned n)
{
#pragma cereal ensures return >= 0
    return n << 1;
}
