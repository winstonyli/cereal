/* An unsigned left shift is modular: with the top bit set, x << 1 drops it and ends below x (spec arithmetic is exact, so
   x + x would not do as the reference). */
unsigned dbl(unsigned x)
{
#pragma cereal requires x >= 2147483648
#pragma cereal ensures return < x
    return x << 1;
}
