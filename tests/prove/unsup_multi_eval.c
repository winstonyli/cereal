/* A refusal ends only its own statement: a later parameter assignment is refused on its own. */
int g(int);
int h(int x)
{
    int y = g(x);
    x = 3;
    return x + y;
}
