/* A spec that does not lower makes the whole contract none: one unlowerable line, no requires or ensures counted.
 * A signature that does not lower (an __int128 parameter) keeps no contract at all. */
int bad_ens(int x)
{
#pragma cereal requires x > 0
#pragma cereal ensures (__int128)return > 0
    return x;
}

int bad_req(int x)
{
#pragma cereal requires (_Complex double)x != 0
#pragma cereal ensures return == x
    return x;
}

int wide_param(int x, __int128 y)
{
#pragma cereal requires x > 0
    return x;
}

int fine(int x)
{
#pragma cereal requires x > 0
    return x;
}
