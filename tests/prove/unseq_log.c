/* Unsequenced accesses (C11 6.5p2, docs/PROVE_UNSEQ_PLAN.md T1): an object written and read, or written twice, with no
 * sequence point between owes `unsequenced access`.  The first group owes a goal that fails; the second owes none (a
 * read-modify-write of one cell is sequenced, 6.5.16p3; reads alone never conflict); cmp_tmp is refused as before. */

int st_post(int *a, int i)
{
#pragma cereal requires i >= 0 && i < $len(a)
    a[i++] = i;
    return 0;
}

int lv_read(int *a)
{
#pragma cereal requires $len(a) >= 2
    a[a[0]] = (a[0] = 1);
    return 0;
}

int ld_own(int *a, int *b)
{
#pragma cereal requires $len(a) >= 1 && $len(b) >= 1
    return b[a[(a[0] = 0)]];
}

int post_self(int n)
{
    n = n++;
    return n;
}

int set_self(int n)
{
    n = (n = 1);
    return n;
}

int cmp_self(int n)
{
    n += n++;
    return n;
}

int ptr_post(int *a)
{
#pragma cereal requires $len(a) >= 2
    int *p = a;
    return *p++ + *p;
}

int ptr_set(int *a)
{
#pragma cereal requires $len(a) >= 2
    int *p = a;
    return p[0] + (p = a + 1)[0];
}

/* none owed */
int own_write(int *a)
{
#pragma cereal requires $len(a) >= 2
    a[(a[0] = 1)] = 2;
    return 0;
}

int apart(int *a, int *b)
{
#pragma cereal requires $len(a) >= 2 && $len(b) >= 1
    return b[a[1] + (a[0] = 1)];
}

int self_rmw(int *a, int i, int n)
{
#pragma cereal requires i >= 0 && i < $len(a)
    a[i] = a[i] + 1;
    n = n + 1;
    return n;
}

int sum_reads(int *a)
{
#pragma cereal requires $len(a) >= 1
    return a[0] + a[0] + a[0];
}

/* refused: the compound assignment's lowering temporary */
int cmp_tmp(int *a, int i)
{
#pragma cereal requires i >= 0 && i < $len(a)
    a[i++] += i;
    return 0;
}
