/* An address whose base the lowering spills to a register before the ?: (&d[c ? x : y].x): the lowering rebuilds the construct and
 * overwrites the original, so the window for the pointer register is made from the rebuilt node, only after resolve_ptrs has run
 * once.  The refusal of a register still without an allocation must wait for that (prove_scan.c, scan_nodes). */
struct S { int x; long y; short z; };
/* true twin: the store and the read name the same element */
int win_true(struct S *d, unsigned x, unsigned y)
{
#pragma cereal requires $len(d) >= 4 && x < 4 && y < 4
#pragma cereal ensures return == 1
    int *p = &d[(x > y) ? x : y].x;
    *p = (x > y ? 0 : 2);
    return (d[(x > y) ? x : y].x == (x > y ? 0 : 2)) && 1;
}
/* false twin: the read names the other element when x != y */
int win_false(struct S *d, unsigned x, unsigned y)
{
#pragma cereal requires $len(d) >= 4 && x < 4 && y < 4
#pragma cereal ensures return == 1
    int *p = &d[(x > y) ? x : y].x;
    *p = (x > y ? 0 : 2);
    return (d[(x > y) ? y : x].x == (x > y ? 0 : 2)) && 1;
}
/* element 0 is not the one written when x > y or y > 0 */
int win_viol(struct S *d, unsigned x, unsigned y)
{
#pragma cereal requires $len(d) >= 4 && x < 4 && y < 4
#pragma cereal ensures return == 1
    int *p = &d[(x > y) ? x : y].x;
    *p = (x > y ? 0 : 2);
    return (d[0].x == 0) && 1;
}
