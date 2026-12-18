struct J { char *p; int n; };
int cur(struct J *jp, char *a) {
#pragma cereal requires $len(jp) >= 1 && $len(jp->p) >= 3
    jp->p++;
    return *jp->p; }
