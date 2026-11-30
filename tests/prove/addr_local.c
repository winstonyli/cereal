/* The address of a local array returned: refused (the compiler's own warning goes to stderr, so this lives apart from addr_elem.c, whose report is long
 * enough that where stdout is flushed would move the warning inside a line). */
int *local_returned(void)
{
    int a[4];
    return &a[1];
}
