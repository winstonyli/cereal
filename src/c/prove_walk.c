/* prove_walk.c - walks and printing over the prover's term DAG (prove_walk.h; the terms are prove_smt.h's). */
#include "prove_walk.h"

#include <stdio.h>
#include <string.h>

bool ps_has(const Ps *ps, PsT t, int op)
{
    const PsNode *n = ps_at(ps, t);
    if (n->op == op) return true;
    return (n->a && ps_has(ps, n->a, op)) || (n->b && ps_has(ps, n->b, op)) || (n->c && ps_has(ps, n->c, op));
}

/* ---- printing ---- */

static const char *const op_name[] = {
    [PS_BVADD] = "bvadd", [PS_BVMUL] = "bvmul", [PS_BVAND] = "bvand", [PS_BVOR] = "bvor", [PS_BVXOR] = "bvxor", [PS_BVSHL] = "bvshl", [PS_BVLSHR] = "bvlshr", [PS_BVASHR] = "bvashr", [PS_BVULT] = "bvult", [PS_BVULE] = "bvule",
    [PS_BVSUB] = "bvsub", [PS_BVSLT] = "bvslt", [PS_BVSLE] = "bvsle",
    [PS_BVUDIV] = "bvudiv", [PS_BVSDIV] = "bvsdiv", [PS_BVUREM] = "bvurem", [PS_BVSREM] = "bvsrem",
    [PS_IADD] = "+", [PS_IMUL] = "*", [PS_ISUB] = "-", [PS_ILT] = "<", [PS_ILE] = "<=",
    [PS_EQ] = "=", [PS_AND] = "and", [PS_OR] = "or", [PS_NOT] = "not", [PS_IMP] = "=>",
    [PS_SEL] = "select", [PS_STORE] = "store", [PS_ITE] = "ite"
};

void ps_put_sort(StrBuf *sb, int sort, unsigned w)
{
    switch (sort) {
    case PS_BOOL: sb_puts(sb, "Bool"); break;
    case PS_INT: sb_puts(sb, "Int"); break;
    case PS_BV: sb_printf(sb, "(_ BitVec %u)", w); break;
    default: sb_printf(sb, "(Array (_ BitVec 64) (_ BitVec %u))", w); break;
    }
}

void ps_print(const Ps *ps, PsT t, StrBuf *sb)
{
    const PsNode *n = ps_at(ps, t);
    char fb[24];
    switch (n->op) {
    case PS_TRUE: sb_puts(sb, "true"); return;
    case PS_FALSE: sb_puts(sb, "false"); return;
    case PS_BVC: sb_printf(sb, "(_ bv%llu %u)", (unsigned long long)n->k, (unsigned)n->w); return;
    case PS_INTC: sb_printf(sb, "%llu", (unsigned long long)n->k); return;
    case PS_P64: sb_puts(sb, "18446744073709551616"); return;
    case PS_VAR: sb_puts(sb, ps_name(ps, n->k, fb)); return;
    case PS_FORALL:
        sb_puts(sb, "(forall ((");
        sb_puts(sb, ps_name(ps, ps_at(ps, n->a)->k, fb));
        sb_putc(sb, ' ');
        ps_put_sort(sb, ps_at(ps, n->a)->sort, ps_at(ps, n->a)->w);
        sb_puts(sb, ")) ");
        ps_print(ps, n->b, sb);
        sb_putc(sb, ')');
        return;
    case PS_B2I:                    /* not SMT-LIB: only the Int tier reads it (ps_valid answers `unknown`) */
        sb_puts(sb, n->k & PS_SIGNED ? "(b2i_s " : "(b2i_u ");
        ps_print(ps, n->a, sb);
        sb_putc(sb, ')');
        return;
    case PS_RESIZE: {
        unsigned from = ps_at(ps, n->a)->w, to = (unsigned)(n->k & 0xff);
        if (to == from) { ps_print(ps, n->a, sb); return; }
        if (to < from) sb_printf(sb, "((_ extract %u 0) ", to - 1);
        else sb_printf(sb, "((_ %s %u) ", n->k & PS_SIGNED ? "sign_extend" : "zero_extend", to - from);
        ps_print(ps, n->a, sb);
        sb_putc(sb, ')');
        return;
    }
    default: break;
    }
    sb_putc(sb, '(');
    sb_puts(sb, op_name[n->op]);
    sb_putc(sb, ' ');
    ps_print(ps, n->a, sb);
    if (n->b) { sb_putc(sb, ' '); ps_print(ps, n->b, sb); }
    if (n->c) { sb_putc(sb, ' '); ps_print(ps, n->c, sb); }
    sb_putc(sb, ')');
}

