/* The same joins: all nine bits can be set, so the bound 9 is not strict. */
unsigned count(unsigned x)
{
#pragma cereal ensures return < 9
    unsigned c = 0;
    if (x & 1) c++;
    if (x & 2) c++;
    if (x & 4) c++;
    if (x & 8) c++;
    if (x & 16) c++;
    if (x & 32) c++;
    if (x & 64) c++;
    if (x & 128) c++;
    if (x & 256) c++;
    return c;
}
