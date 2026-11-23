/* A signed right shift is arithmetic: a negative value stays negative (a logical shift would make it positive). */
int sar(int x)
{
#pragma cereal requires x < 0
#pragma cereal ensures return < 0
    return x >> 3;
}
