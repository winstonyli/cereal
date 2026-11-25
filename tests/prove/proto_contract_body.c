/* A contract on a prototype binds the definition below it, whose parameters are named differently: the body is proved against the
   prototype's requires and ensures. clamp_sum satisfies them; neg_sum breaks the ensures (its sum can be negative) and wide reads
   past the three elements the prototype gives it. */
#pragma cereal requires $len(p) >= 3
#pragma cereal ensures return >= 0
int clamp_sum(int *p, int n);

int clamp_sum(int *a, int m)
{
    int s = a[0] + a[1] + a[2];
    return s < 0 ? 0 : s + m * 0;
}

#pragma cereal requires $len(p) >= 3
#pragma cereal ensures return >= 0
int neg_sum(int *p);

int neg_sum(int *q)
{
    return q[0] + q[2];
}

#pragma cereal requires $len(p) >= 3
int wide(int *p);

int wide(int *q)
{
    return q[4];
}
