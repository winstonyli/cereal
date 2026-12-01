void take(int **pp);
int addr1(int *a)
{
#pragma cereal requires $len(a) >= 4
    int *p = a;
    take(&p);
    return p[3];
}
int spec_local(int *a, int n)
{
#pragma cereal requires $len(a) >= 4 && n > 0
    int *p = a;
    int i;
    for (i = 0; i < n; i++) {
#pragma cereal invariant i >= 0 && $len(p) >= 4
        n = n - 1;
    }
    return p[3];
}
int *mk(void);
int pin2(int n)
{
    int s = 0;
    for (int i = 0; i < n; i++) {
        int *p = mk();
        for (int j = 0; j < n; j++) s += p[j];
    }
    return s;
}
int pin3(int n)
{
    int s = 0;
    int *p = mk();
    for (int i = 0; i < n; i++) s += p[i];
    return s;
}
