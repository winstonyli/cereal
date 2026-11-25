/* A call owes the callee's requires; the callee's ensures hold after it. */
#pragma cereal requires n > 0
#pragma cereal ensures return > n
int up(int n);
int ok(int n)
{
#pragma cereal requires n > 5
#pragma cereal ensures return > 5
    return up(n);
}
int bad(int n)
{
    return up(n);
}
int one_line(int n)
{
#pragma cereal requires n > 0
    int a = up(n), b = up(-n);
    return a + b;
}
int in_loop(int n)
{
#pragma cereal requires n > 0
    int s = 0, i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0
        s = up(i);
    }
    return s;
}
