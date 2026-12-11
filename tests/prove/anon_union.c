/* U (docs/PROVE_POINTEE_C1_PLAN.md): a member that shares its bytes with another member is refused: two members of an anonymous
 * union would be two models of the same memory.  Each refused function proved something false, or would under pointer stores. */
struct U { union { char *p; long l; }; int n; };
int ptr_long(struct U *s) { s->l = 1; s->p = 0; return 10 / (int)s->l; }
struct V { union { char *p; char a[8]; }; };
int ptr_array(struct V *s) { return s->p[20] + s->a[20]; }
struct I { union { int a; unsigned b; }; };
int int_pair(struct I *s) { s->a = 1; s->b = 0; return 10 / s->a; }
struct B { struct { union { char *p; long l; }; int z; }; };
int in_anon_struct(struct B *s) { s->l = 1; s->p = 0; return 10 / (int)s->l; }
struct M { union { struct { int x; int y; } s; long l; }; };
int struct_scalar(struct M *s) { return s->s.y; }

/* what still translates: no other member lies over these bytes */
struct N { struct { int a; int b; } in; int c[4]; };
int nested_named(struct N *s) { return s->in.b + s->c[1]; }
struct D { struct { int a; int b; }; struct { int c; int d; }; };
int anon_structs(struct D *s) { s->b = 1; s->c = 0; return 10 / s->b; }
struct Z { int a; int : 0; int b; };
int padding(struct Z *s) { s->a = 1; s->b = 0; return 10 / s->a; }
struct O { union { long only; }; int k; };
int one_member(struct O *s) { s->only = 1; s->k = 0; return 10 / (int)s->only; }
