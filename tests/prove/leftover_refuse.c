/* Shapes the calls-and-fields plan left out (docs/PROVE_CALLS_FIELDS_PLAN.md T10; each has a PARKED.md row): an assigned pointer parameter, the address of an integer
 * local or parameter, and a load through a pointer in a spec. */
void put(int *q);
int param_inc(const char *s, int n) { int k = 0; while (n > 0 && *s) { s++; n--; k++; } return k; }
int param_add(char *p) { p += 1; return 0; }
int addr_local(void) { int x = 1; put(&x); return x; }
int addr_param(int y) { put(&y); return y; }
int spec_load(int *p)
{
#pragma cereal requires $len(p) >= 1 && p[0] > 0
    return p[0];
}
int spec_ens_load(int *p)
{
#pragma cereal requires $len(p) >= 1
#pragma cereal ensures *p == 1
    *p = 1;
    return 0;
}
