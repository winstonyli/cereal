/* Flag set and clear on an unsigned char local: the compound assignments are | & ~ at the promoted width, stored back truncated.
   g | 4 has bit 2 set and clearing bit 0 keeps it, so g & 4 is 4: the index is inside 5 elements. */
int pick(int *a, unsigned char f)
{
#pragma cereal requires $len(a) >= 5
    unsigned char g = f;
    g |= 4;
    g &= ~1;
    return a[g & 4];
}
