/* gcc oracle for tests/prove/variadic.c _bad functions: conforming callees that make the open goal fail */
#include <stdarg.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include "variadic.c"
static int mode, R;
static int *G;
static void act(const char *f, va_list ap)
{
    if (mode == 1 || mode == 3) {
        int *p = va_arg(ap, int *);
        int n = mode == 3 ? 4 : 1, i;
        for (i = 0; i < n; i++) p[i] = 0;
    } else if (mode == 2 || mode == 4) {
        int n = mode == 4 ? 4 : 1, i;
        for (i = 0; i < n; i++) G[i] = 0;
    }
}
int printf(const char *f, ...) { va_list ap; va_start(ap, f); act(f, ap); va_end(ap); return R; }
int vp(const char *f, ...) { va_list ap; va_start(ap, f); act(f, ap); va_end(ap); return R; }
int vq() { act(0, 0); return R; }   /* mode 2 only */
int g() { return R; }
int cv(int n, ...) { if (n < 0) { write(1, "requires violated\n", 18); _exit(4); } return n + 1; }
char *fmt(const char *f, ...) { return 0; }
void die(const char *f, ...) { _exit(3); }
int h2(int n) { return n; }
int h3(int n) { return n + 1; }
#define RUN(name, call) if (!strcmp(c, #name)) { call; _exit(0); }
int main(int argc, char **argv)
{
    const char *c = argv[1];
    int arr[8] = {1,2,3,4,5,6,7,8};
    struct S s = {{1,2,3,4}, 5};
    signal(SIGSEGV, SIG_DFL);
    if (!strcmp(c, "unpassed_bad")) { mode = 2; G = arr; unpassed_bad(arr, 1); _exit(0); }
    if (!strcmp(c, "passed_bad")) { mode = 1; passed_bad(arr, 1); _exit(0); }
    if (!strcmp(c, "ptr_param_bad")) { mode = 2; G = arr + 1; ptr_param_bad(arr); _exit(0); }
    if (!strcmp(c, "local_arr_bad")) { mode = 3; local_arr_bad(1); _exit(0); }
    if (!strcmp(c, "field_addr_bad")) { mode = 3; field_addr_bad(&s); _exit(0); }
    if (!strcmp(c, "struct_ptr_bad")) { mode = 1; struct_ptr_bad(&s); _exit(0); }
    if (!strcmp(c, "field_unpassed_bad")) { mode = 2; G = s.a; field_unpassed_bad(&s); _exit(0); }
    if (!strcmp(c, "pct_n_bad")) { mode = 1; pct_n_bad(&s); _exit(0); }
    if (!strcmp(c, "result_bad")) { result_bad(1); _exit(0); }
    if (!strcmp(c, "bool_result_bad")) { bool_result_bad(1); _exit(0); }
    if (!strcmp(c, "unproto_bad")) { unproto_bad(1); _exit(0); }
    if (!strcmp(c, "unproto0_bad")) { mode = 2; G = s.a + 3; unproto0_bad(&s); _exit(0); }
    if (!strcmp(c, "cv_req_bad")) { cv_req_bad(-1); _exit(0); }
    if (!strcmp(c, "cv_ens_bad")) { cv_ens_bad(5); _exit(0); }
    if (!strcmp(c, "ptr_result_bad")) { ptr_result_bad(1); _exit(0); }
    if (!strcmp(c, "ptr_result_store_bad")) { ptr_result_store_bad(1); _exit(0); }
    if (!strcmp(c, "loop_bad")) { mode = 2; G = s.a; loop_bad(&s, 3); _exit(0); }
    if (!strcmp(c, "die_bad")) { die_bad(0); _exit(0); }
    if (!strcmp(c, "h2_unseen_bad")) { h2_unseen_bad(7); _exit(0); }
    _exit(99);
}
