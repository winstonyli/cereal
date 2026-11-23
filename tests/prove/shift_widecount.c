/* A 64-bit count of 2^32 is out of range for a 32-bit shift though its low 32 bits are 0: judged at its own width. */
unsigned shl(unsigned x, unsigned long long n)
{
#pragma cereal requires n == 4294967296
    return x << n;
}
