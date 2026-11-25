/* A _Bool pointer parameter still loads (int_ty widths: _Bool is 8 bits). */
int get(_Bool *b)
{
#pragma cereal requires $len(b) >= 1
#pragma cereal ensures return < 256
    return b[0];
}
