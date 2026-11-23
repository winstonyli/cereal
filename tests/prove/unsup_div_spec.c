/* A division inside a spec owes a proof, and a spec owes nothing: refused. */
int f(int x)
{
#pragma cereal requires x / 2 > 0
    return x;
}
