/* A jump out of a statement expression whose value is used (r2 stage 3, w1): the path ends at the jump, so the siblings lowered
 * after it would owe no goal and their stores would be missing at the target, though C may run them first.  --prove refuses every
 * such jump, and every label inside such a value (GCC forbids a jump into one; a goto that stays inside is refused with it). */
int ret_bounds(int *b, int n)
{
#pragma cereal requires $len(b) == 1
    return ({ return 0; 0; }) + b[n];
}
int ret_cond(int n) { return ({ if (n == 0) return 0; 1; }) + 10 / n; }
int ret_init(int n) { int y = ({ if (n) return 1; 2; }); return y; }   /* no sibling, refused all the same */
int ret_value(int n) { return ({ if (n) return 1; 2; }); }
int ret_inner(int n) { return ({ int t = ({ if (n == 0) return 0; 1; }); t; }) + 10 / n; }
int brk(int n) { int r = 0; for (;;) { r = ({ if (n == 0) break; 1; }) + 10 / n; break; } return r; }
int cnt(int n) { int r = 0; while (r < 1) { r++; r = ({ if (n == 0) continue; 1; }) + 10 / n; } return r; }
int gt_target(int *b, int n)
{
#pragma cereal requires $len(b) == 1
    int x = 0;
    ({ goto out; 0; }) + (x = n);
out:
    return b[x];
}
int gt_inside(int n) { return ({ int t = 0; if (n) goto in; t = 1; in: t = t; t; }) + n; }
int comma_left(int n) { return (({ if (n == 0) return 0; 1; }), 10 / n); }   /* sequenced, refused all the same */

/* accepted: the jump stays inside the value, or leaves a statement expression with no value around it */
int in_loop(int *b, int n)
{
#pragma cereal requires $len(b) == 1
    return ({ int t = 0; while (n > 0) { if (n == 3) break; n--; } t; }) + b[0];
}
int stmt(int n) { ({ if (n == 0) return 0; 1; }); return 10 / n; }
int void_arm(int c, int n) { c ? ({ if (n == 0) return 0; (void)0; }) : (void)0; return n; }
