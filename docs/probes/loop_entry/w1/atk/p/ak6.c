int *mk(void);
int sl_bad(void)
{
    int *p = mk(), *q = mk(); if (!p || !q) return 0;
    q[0] = 5; p[0] = 0;
    return 10 / q[0];
}
