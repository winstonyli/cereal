/* A shift in a spec is outside the supported fragment (PARKED.md): reported, never guessed. */
unsigned dbl(unsigned n)
{
#pragma cereal ensures return == (n << 1)
    return n << 1;
}
