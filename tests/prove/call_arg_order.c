/* A clean call is fine.  (arg_order, h(i++, i), was refused as an assignment to a parameter until k3; its unsequenced read is
 * PARKED.md "Unsequenced access in --prove".) */
int h(int, int);
int ok_args(int i) { int j = i + 1; return h(i, j); }
