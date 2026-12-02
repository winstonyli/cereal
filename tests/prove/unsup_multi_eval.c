/* A refusal ends only its own statement: a later pointer-parameter assignment is refused on its own. */
int g(int);
int h(int x, int *p)
{
    int y = g(x);
    p = 0;
    return x + y;
}
