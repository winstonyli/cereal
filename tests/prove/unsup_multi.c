/* Every symbol outside the subset is listed, not only the first. */
int g;
int h(int *p, long *q, char **r, int x)
{
    int *l = &x;
    return g + *l + *q + (r != 0);
}
