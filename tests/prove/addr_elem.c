/* `&*e` is `e`: the address of an element through a pointer is a pointer into the allocation e names (taking an address reads nothing).
 * An integer-element path owes no goal at the call; a struct-element path owes b1 (the callee assumes the element exists). */
struct E { int x; };
struct V { int *data; struct E *ents; };
void use(int *q);
void use_e(struct E *e);
void passed_int(struct V *v, int i)
{
    use(&v->data[i]);
}
void passed_struct(struct V *v, int i)
{
    use_e(&v->ents[i]);
}
void passed_struct_in(struct V *v, int i)
{
#pragma cereal requires i >= 0 && i < $len(v->ents)
    use_e(&v->ents[i]);
}
int *returned(struct V *v, int i)
{
    return &v->data[i];
}
void local_array(void)
{
    int a[4];
    use(&a[2]);
}
int *local_returned(void)
{
    int a[4];
    return &a[1];
}
int pointer_local(struct V *v, int i)
{
    int *q = &v->data[i];
    return *q;
}
