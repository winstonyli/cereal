/* The address of a member is a window wherever it appears, a call argument included; what stays refused is the address of a pointer field and a
 * pointer used as an integer or as a `?:` arm beside a null. */
struct M { int a; };
struct E { struct M m; struct E *next; };
void use_m(struct M *q);
void use_i(long q);
void has_contract(struct M *q);
#pragma cereal requires $len(q) >= 1
void has_contract(struct M *q);
struct M *returned(struct E *p) { return &p->m; }
int compared(struct E *p) { return &p->m == 0; }
void stored(struct E *p) { struct M *q = &p->m; use_m(q); }
void as_int(struct E *p) { use_i((long)&p->m); }
int negated(struct E *p) { return !&p->m; }
void nested(struct E *p, int c) { use_m(c ? &p->m : 0); }
void pointer_field(struct E *p) { use_m((struct M *)&p->next); }
void to_contract(struct E *p) { has_contract(&p->m); }
