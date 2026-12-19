char gc();
char vc(const char *f, ...);
int s01_char_sign_ok(void) { char c = gc(); return 10 / ((c >> 7) ^ 1); }
int s02_vchar_sign_ok(void) { char c = vc("x"); return 10 / ((c >> 7) ^ 1); }
