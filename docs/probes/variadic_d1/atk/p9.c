#pragma cereal ensures return == c
int kr6(int c);
int kr6(c)
char c;
{
    return c;
}
int fa_bad(void) { return 10 / (kr6(300) - 44); }
int fb_noproto_bad(void) { return 10 / (kr6(300) - 300); }
void die2(const char *f, ...) __attribute__((noreturn));
void die3(const char *f, ...) __attribute__((__noreturn__));
void die4(const char *f, ...) [[noreturn]];
int n1_ok(int x) { if (x == 0) die2("x"); return 10 / x; }
int n2_ok(int x) { if (x == 0) die3("x"); return 10 / x; }
void die5(const char *f, ...);
int n3_bad(int x) { if (x == 0) die5("x"); return 10 / x; }
