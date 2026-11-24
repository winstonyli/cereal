/* Nine sequential branches are 512 paths; the states join after each, so the count stays small (it was refused above 256 paths). */
unsigned count(unsigned x)
{
#pragma cereal ensures return <= 9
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
