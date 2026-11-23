/* A rotate: with a count in 1..31 both shift counts (n and 32 - n) are below the width. */
unsigned rotl(unsigned x, unsigned n)
{
#pragma cereal requires n >= 1 && n <= 31
#pragma cereal ensures return >= 0
    return (x << n) | (x >> (32 - n));
}
