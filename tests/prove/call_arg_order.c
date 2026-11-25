/* An increment in one argument beside a read of the same local is refused (an assignment to a parameter); a clean call is fine. */
int h(int, int);
int arg_order(int i) { return h(i++, i); }
int ok_args(int i) { int j = i + 1; return h(i, j); }
