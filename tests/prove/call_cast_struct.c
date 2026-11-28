/* A pointer argument whose static pointee is a struct must point to an object of that struct: the callee assumes one element of it. */
struct M { int a; int b; };
struct Big { long x[16]; };
struct E { struct M m; int n; };
void use_big(struct Big *q);
void use_m(struct M *q);
void use_v(void *q);
void use_c(char *q);
void whole_to_big(struct E *p) { use_big((struct Big *)p); }
void field_to_big(struct E *p) { use_big((struct Big *)&p->m); }
void int_array_to_m(int *a) { use_m((struct M *)a); }
void same_struct(struct E *p) { use_m(&p->m); }
void same_whole(struct M *q) { use_m(q); }
void to_void(struct E *p) { use_v(p); }
void to_char(struct E *p) { use_c((char *)&p->m); }
void field_to_void(struct E *p) { use_v(&p->m); }
struct EA { struct M arr[3]; };
struct Flex { int n; struct M f[]; };
void use_marr(struct M (*q)[16]);
void use_ipa(int (*q)[16]);
void decayed_array_field(struct EA *p) { use_m(p->arr); }
void flexible_field(struct Flex *f) { use_m(f->f); }
void pointer_to_array(struct M *p) { use_marr((struct M (*)[16])p); }
void int_to_array(int *p) { use_ipa((int (*)[16])p); }
