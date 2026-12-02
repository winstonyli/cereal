/* A callee that assigns its parameter: its ensures reads the entry value, and a caller binds that to the argument (k3). */
int callee(int n)
{
#pragma cereal requires n > 0 && n < 100
#pragma cereal ensures return == n + 1
    n++;
    return n;
}

int caller(int *a)
{
#pragma cereal requires $len(a) == 6
    return a[callee(4)];
}

int caller_bad(int *a)
{
#pragma cereal requires $len(a) == 5
    return a[callee(4)];
}
