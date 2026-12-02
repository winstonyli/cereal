/* An ensures naming `return` on a path that returns no value (a1): falling off the end of an int function.  The value is
 * indeterminate there (C11 6.9.1p12), so the ensures cannot be read; it refuses rather than crashing.  The neighbour that
 * returns on every path stays proved. */

/* fall: the path where n <= 0 falls off the end */
int fall(int n)
{
#pragma cereal ensures return == n + 1
    if (n > 0 && n < 100)
        return n + 1;
}

/* every: every path returns a value */
int every(int n)
{
#pragma cereal requires n > 0 && n < 100
#pragma cereal ensures return == n + 1
    return n + 1;
}
