/* A floating initializer is evaluated for the goals of its integer operands, and its value dropped (r1 review #3): each of these
 * owes its bounds, divisor, shift or unsequenced-access goal. */
int fl_bounds(void)
{
    int b[4] = {1, 2, 3, 4};
    double d = b[10];
    return 0;
}
int fl_div(int n) { double d = 10 / n; return 0; }
int fl_shift(int n) { double d = 1.5 + (1 << n); return 0; }
int fl_comma(int n) { double d = (10 / n, 2.5); return 0; }
int fl_unseq(int i) { double d = i++ + (double)i; return 0; }
struct fs { double d; int i; };
int fl_elem(int n) { struct fs s = { 10 / n, 1 }; return s.i; }
int fl_ok(int n)
{
#pragma cereal requires n != 0
    double d = 10 / n;
    return 0;
}

/* the same for an unbound pointer local (the value is dropped; reading the local refuses) */
int pt_div(int *p, int n) { int *q = p + 10 / n; return 0; }
int pt_idx(int n) { int b[4] = {0}; int *q = b + b[n]; return 0; }

/* owe nothing, and still translate */
int pt_addr(int n) { int b[4] = {0}; int *q = &b[1]; char *t = "ab"; return n; }
int fl_const(int n) { double d = 1.5 * 2; float f = 2.5f + n; return n; }

/* refused: a floating read through memory would owe a goal the subset cannot state */
int fl_mem(int n) { struct fs s = { 1.5, 2 }; double d = s.d; return 0; }
