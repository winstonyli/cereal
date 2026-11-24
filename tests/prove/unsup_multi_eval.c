/* A refusal ends only its own statement: the call and the parameter assignment are both listed. */
int g(int);
int h(int x)
{
    int y = g(x);
    x = 3;
    return x + y;
}
