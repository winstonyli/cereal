import os, sys
T = os.path.expanduser('~/g2r4/v/src/c/')
def sub(fn, old, new, count=1):
    s = open(T + fn).read()
    assert s.count(old) == count, (fn, old[:60], s.count(old))
    open(T + fn, 'w').write(s.replace(old, new))

# flag switch: env G4 holds letters a..e
sub('prove_int.h', 'extern const char *const opn[TO_COUNT];', 'extern const char *const opn[TO_COUNT];\nint g4(int c);')
sub('prove_state.c', '/* The integer array of allocation al at byte offset off', 'int g4(int c) { const char *e = getenv("G4"); return e && strchr(e, c) != NULL; }\n\n/* The integer array of allocation al at byte offset off')

# (a) pointer stores to a field / through a pointer: ignored (scan and evaluator)
sub('prove_scan.c', '''        c = store_cell(x, tg);
        if (c < 0 && op == TO_DEREF)''', '''        if (g4('a') && (op == TO_DEREF || op == TO_FIELD) && is_ptr(x->c, e->nodes.data[tg].ty))
            continue;
        c = store_cell(x, tg);
        if (c < 0 && op == TO_DEREF)''')
sub('prove_vc.c', '''    if (x->inspec)
        return unsup(x, "an assignment in a spec");
    if ((t->op == TO_REG''', '''    if (x->inspec)
        return unsup(x, "an assignment in a spec");
    if (g4('a') && (t->op == TO_FIELD || t->op == TO_DEREF) && is_ptr(x->c, t->ty) && (v.k == V_PTR || v.k == V_BV))
        return v;
    if ((t->op == TO_REG''')

# (b) T ** : a pointer pointee is an allocation of 8-byte elements with no integer array
sub('prove_scan.c', '''    if (!int_ty(x, pt, &w, &sg)) {
        note(x, "the pointer %s to a non-integer", nm);''', '''    if (g4('b') && is_ptr(x->c, pt)) {
        bool ok;
        a.elem_bytes = (uint32_t)type_size(&x->c->tt, pt, &ok);
        vec_push(&x->al, a);
        return;
    }
    if (!int_ty(x, pt, &w, &sg)) {
        note(x, "the pointer %s to a non-integer", nm);''')

# (c) a NULL / integer write to a pointer entry: the entry reads a fresh offset in its allocation
sub('prove_vc.c', '''        if (v.k != V_PTR)
            return unsup(x, "a pointer assigned a non-pointer (NULL or an integer)");
        if (v.al != x->sl.data[pi].al)
            return unsup(x, "a pointer that is assigned two allocations");''', '''        if ((g4('c') && v.k == V_BV) || (g4('d') && x->al.data[x->sl.data[pi].al].name[0] == '?' && (v.k == V_BV || v.k == V_PTR))) {
            v = mkv(V_PTR, ps_fresh(&x->ps, PS_BV, 64), 64, false);
            v.al = x->sl.data[pi].al;
        }
        if (v.k != V_PTR)
            return unsup(x, "a pointer assigned a non-pointer (NULL or an integer)");
        if (v.al != x->sl.data[pi].al)
            return unsup(x, "a pointer that is assigned two allocations");''')
sub('prove_run.c', '''            if (pi >= 0) {                  /* a pointer entry: the initialiser is a pointer into its allocation, at any offset */
                if (''', '''            if (pi >= 0) {                  /* a pointer entry: the initialiser is a pointer into its allocation, at any offset */
                if ((g4('c') && v.k == V_BV) || (g4('d') && x->al.data[x->sl.data[pi].al].name[0] == '?' && (v.k == V_BV || v.k == V_PTR))) {
                    v = mkv(V_PTR, ps_fresh(&x->ps, PS_BV, 64), 64, false);
                    v.al = x->sl.data[pi].al;
                }
                if (''')

# (d) an unbound pointer local: a fresh allocation (name starts with '?': it accepts any assignment) and an offset slot
sub('prove_scan.c', '''    U32Vec unbound = {0};           /* the pointer locals declared''', '''    U32Vec unty = {0};
    U32Vec unbound = {0};           /* the pointer locals declared''')
sub('prove_scan.c', '''            if (isdecl) {
                vec_push(&unbound, sym);
                continue;''', '''            if (isdecl) {
                vec_push(&unbound, sym);
                vec_push(&unty, (uint32_t)t->ty);
                continue;''')
sub('prove_scan.c', '''        if (alloc_of_sym(x, unbound.data[j]) < 0)
            note(x, "the pointer local %s", cident(c, csym(c, unbound.data[j])->name));''', '''        if (alloc_of_sym(x, unbound.data[j]) < 0) {
            if (g4('d') && j < unty.len) {
                size_t before = x->al.len;
                Slot sl;
                make_alloc(x, SYM_NONE, pointee(c, (TypeId)unty.data[j]), PAR_PARAM, 0, 0, "?opaque");
                if (x->al.len > before) {
                    sl.sym = unbound.data[j]; sl.w = 64; sl.sgn = false; sl.param = false; sl.reg = false; sl.ptr = true; sl.al = (int)before;
                    vec_push(&x->sl, sl);
                }
            } else
                note(x, "the pointer local %s", cident(c, csym(c, unbound.data[j])->name));
        }''')
sub('prove_scan.c', '''    vec_free(&unbound);
    vec_free(&stored);''', '''    vec_free(&unbound);
    vec_free(&unty);
    vec_free(&stored);''')

# (e) an assignment to a parameter or a pointer (the evaluator's message): ignored
sub('prove_vc.c', '''        if (i < 0)
            return unsup(x, "an assignment to a parameter or a pointer");''', '''        if (i < 0 && g4('e'))
            return v;
        if (i < 0)
            return unsup(x, "an assignment to a parameter or a pointer");''')
print("patched")
