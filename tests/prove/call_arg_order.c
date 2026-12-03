/* A clean call is fine.  arg_order: i++ and the read of i are unsequenced arguments (C11 6.5p2), so it owes an unsequenced
 * access goal that fails (x1 T1; it was refused as an assignment to a parameter until k3). */
int h(int, int);
int ok_args(int i) { int j = i + 1; return h(i, j); }
int arg_order(int i) { return h(i++, i); }
