/* prove_smt_test.c - the self-test of the prover's term DAG and solver queries (`cereal selftest prove`; see prove_smt.h). */
#include "prove_smt.h"
#include "prove_memo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef PM_POSIX
#include <dirent.h>
#include <unistd.h>

/* The memo files in dir (the name of the last in one, when given); with no one, removes them. */
static int memo_files(const char *dir, char *one, size_t n)
{
    DIR *d = opendir(dir);
    struct dirent *e;
    int k = 0;
    if (!d) return -1;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        k++;
        if (one) snprintf(one, n, "%s", e->d_name);
        else {
            StrBuf p = {0};
            sb_printf(&p, "%s/%s", dir, e->d_name);
            unlink(sb_cstr(&p));
            sb_free(&p);
        }
    }
    closedir(d);
    return k;
}
#endif

static void expect(int *failures, const char *what, int got, int want)
{
    if (got != want) { fprintf(stderr, "prove selftest: %s: got %d, want %d\n", what, got, want); (*failures)++; }
}

static PsT bv(Ps *ps, const char *nm) { return ps_var(ps, nm, PS_BV, 64); }
static PsT ult(Ps *ps, PsT a, PsT b) { return ps_op(ps, PS_BVULT, a, b); }
static PsT ule(Ps *ps, PsT a, PsT b) { return ps_op(ps, PS_BVULE, a, b); }

int prove_selftest(void)
{
    int failures = 0;
    Ps ps = {0};
    char err[200];
    StrBuf sb = {0};
    PsSolver *s = ps_open("z3 -in -smt2", err, sizeof err);
    PsT n, szD, i, j, r, c, k, d, src, zero, h[6], x, one, lim;
    if (!s) { fprintf(stderr, "prove selftest: %s\n", err); return 1; }
    n = bv(&ps, "n"); szD = bv(&ps, "szD"); i = bv(&ps, "i"); j = bv(&ps, "j");
    r = bv(&ps, "r"); c = bv(&ps, "c"); x = bv(&ps, "x");
    d = ps_var(&ps, "D", PS_ARR, 8); src = ps_var(&ps, "S", PS_ARR, 8);
    zero = ps_bvc(&ps, 64, 0); one = ps_bvc(&ps, 64, 1); lim = ps_bvc(&ps, 64, 2147483648u);

    /* substitution */
    ps_print(&ps, ps_subst(&ps, ps_op(&ps, PS_BVADD, x, i), x, ps_bvc(&ps, 64, 3)), &sb);
    if (strcmp(sb_cstr(&sb), "(bvadd (_ bv3 64) i)")) { fprintf(stderr, "prove selftest: subst: %s\n", sb_cstr(&sb)); failures++; }
    sb_free(&sb);

    /* value ranges: a narrow variable's width, signed or unsigned; a product of two int-ranged values fits, a third factor
     * or a 64-bit leaf does not */
    {
        PsT r32 = ps_var(&ps, "r32", PS_BV, 32), c32 = ps_var(&ps, "c32", PS_BV, 32), p;
        int64_t lo, hi;
        p = ps_op(&ps, PS_BVMUL, ps_resize(&ps, r32, 64, true), ps_resize(&ps, c32, 64, true));
        if (!ps_range(&ps, p, &lo, &hi) || lo != -2147483647LL * 2147483648LL || hi != 2147483648LL * 2147483648LL)
            { fprintf(stderr, "prove selftest: range of r*c: %d [%lld, %lld]\n", 0, (long long)lo, (long long)hi); failures++; }
        if (!ps_range(&ps, ps_op(&ps, PS_BVADD, p, one), &lo, &hi) || hi != 2147483648LL * 2147483648LL + 1)
            { fprintf(stderr, "prove selftest: range of r*c+1\n"); failures++; }
        if (ps_range(&ps, ps_op(&ps, PS_BVMUL, p, ps_resize(&ps, c32, 64, true)), &lo, &hi))
            { fprintf(stderr, "prove selftest: r*c*c fits\n"); failures++; }
        if (ps_range(&ps, n, &lo, &hi))
            { fprintf(stderr, "prove selftest: a 64-bit leaf has a range\n"); failures++; }
        if (!ps_range(&ps, ps_resize(&ps, r32, 64, false), &lo, &hi) || lo != 0 || hi != 4294967295LL)
            { fprintf(stderr, "prove selftest: range of zext\n"); failures++; }
        if (!ps_range(&ps, ps_op(&ps, PS_BVSUB, ps_resize(&ps, r32, 64, true), ps_resize(&ps, c32, 64, true)), &lo, &hi) ||
            lo != -4294967295LL || hi != 4294967295LL)
            { fprintf(stderr, "prove selftest: range of a difference\n"); failures++; }
        if (ps_range(&ps, ps_bvc(&ps, 64, UINT64_C(1) << 63), &lo, &hi))
            { fprintf(stderr, "prove selftest: a 64-bit constant above INT64_MAX has a range\n"); failures++; }
        if (!ps_range(&ps, ps_resize(&ps, ps_bvc(&ps, 8, 0x80), 64, true), &lo, &hi) || lo != -128 || hi != -128)
            { fprintf(stderr, "prove selftest: range of a negative narrow constant\n"); failures++; }
    }

    /* the copy loop's write bound, and it with the size fact dropped */
    h[0] = ule(&ps, n, szD); h[1] = ult(&ps, i, n);
    expect(&failures, "copy bound", ps_valid(s, &ps, h, 2, ult(&ps, i, szD), 0), PS_VALID);
    expect(&failures, "copy bound without n <= szD", ps_valid(s, &ps, h + 1, 1, ult(&ps, i, szD), 0), PS_INVALID);

    /* fresh variables: printed by index, distinct, and declared and imaged (f<k>.i) like named ones in both tiers */
    {
        PsT f1 = ps_fresh(&ps, PS_BV, 64), f2 = ps_fresh(&ps, PS_BV, 64);
        char want[64];
        snprintf(want, sizeof want, "(bvadd f%u f%u)", (unsigned)ps_at(&ps, f1)->k, (unsigned)ps_at(&ps, f2)->k);
        ps_print(&ps, ps_op(&ps, PS_BVADD, f1, f2), &sb);
        if (ps_at(&ps, f1)->k == ps_at(&ps, f2)->k || strcmp(sb_cstr(&sb), want))
            { fprintf(stderr, "prove selftest: fresh: %s, want %s\n", sb_cstr(&sb), want); failures++; }
        sb_free(&sb);
        h[0] = ule(&ps, n, szD); h[1] = ult(&ps, f1, n);
        expect(&failures, "fresh copy bound", ps_valid(s, &ps, h, 2, ult(&ps, f1, szD), 0), PS_VALID);
        expect(&failures, "fresh copy bound by Int", ps_valid_int(s, &ps, h, 2, ult(&ps, f1, szD), 0), PS_VALID);
        expect(&failures, "fresh variables are distinct", ps_valid(s, &ps, h, 2, ult(&ps, f2, szD), 0), PS_INVALID);
    }

    /* names have no length limit: two that differ only past 40 characters are two variables, each with its own Int image */
    {
        const char *pre = "long_name_long_name_long_name_long_name_";
        char a1[64], a2[64];
        snprintf(a1, sizeof a1, "%sa", pre); snprintf(a2, sizeof a2, "%sb", pre);
        PsT l1 = ps_var(&ps, a1, PS_BV, 64), l2 = ps_var(&ps, a2, PS_BV, 64);
        if (ps_at(&ps, l1)->k == ps_at(&ps, l2)->k || ps_at(&ps, ps_var(&ps, a1, PS_BV, 64))->k != ps_at(&ps, l1)->k)
            { fprintf(stderr, "prove selftest: long names: %s and %s\n", a1, a2); failures++; }
        h[0] = ule(&ps, n, szD); h[1] = ult(&ps, l1, n);
        expect(&failures, "long name bound by Int", ps_valid_int(s, &ps, h, 2, ult(&ps, l1, szD), 0), PS_VALID);
        expect(&failures, "long names are distinct", ps_valid(s, &ps, h, 2, ult(&ps, l2, szD), 0), PS_INVALID);
    }

    /* the hang guard: a query past the wait (factoring a 62-bit product of two primes) is PS_TIMEOUT, and the next query on
     * the same solver gets a new pipe and its own answer */
    {
        PsSolver *t = ps_open("z3 -in -smt2", err, sizeof err);
        PsT a = ps_resize(&ps, ps_var(&ps, "fa", PS_BV, 32), 64, false), b = ps_resize(&ps, ps_var(&ps, "fb", PS_BV, 32), 64, false);
        PsT hf[3] = { ult(&ps, one, a), ult(&ps, one, b), ule(&ps, a, b) };
        PsT prod = ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVMUL, a, b), ps_bvc(&ps, 64, UINT64_C(2147483647) * UINT64_C(2147483629)));
        if (!t) { fprintf(stderr, "prove selftest: %s\n", err); failures++; }
        else {
            ps_wait(t, 300);
            expect(&failures, "factoring times out", ps_valid(t, &ps, hf, 3, ps_op(&ps, PS_NOT, prod, 0), 0), PS_TIMEOUT);
            ps_wait(t, 60000);          /* the restart's probe, on a loaded machine, takes more than 300 ms */
            h[0] = ule(&ps, n, szD); h[1] = ult(&ps, i, n);
            expect(&failures, "copy bound after a timeout", ps_valid(t, &ps, h, 2, ult(&ps, i, szD), 0), PS_VALID);
            ps_close(t);
        }
    }

#ifdef PM_POSIX
    /* the failure memo (prove_memo.h): an `unknown`, and a `sat` with its model, are kept and answered again without the
     * solver; a proof is not kept; an entry counts only when its whole text matches the query */
    {
        char tmpl[] = "/tmp/cereal-memo-XXXXXX", ent[256], *dir = mkdtemp(tmpl);
        PsSolver *t = ps_open("z3 -in -smt2", err, sizeof err);
        PsT a = ps_resize(&ps, ps_var(&ps, "ma", PS_BV, 32), 64, false), b = ps_resize(&ps, ps_var(&ps, "mb", PS_BV, 32), 64, false);
        PsT hf[3] = { ult(&ps, one, a), ult(&ps, one, b), ule(&ps, a, b) };
        PsT prod = ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVMUL, a, b), ps_bvc(&ps, 64, UINT64_C(2147483647) * UINT64_C(2147483629)));
        PsT nf = ps_op(&ps, PS_NOT, prod, 0);
        if (!dir || !t) { fprintf(stderr, "prove selftest: memo: %s\n", dir ? err : "mkdtemp"); failures++; }
        else {
            ps_memo(t, dir);
            h[0] = ule(&ps, n, szD); h[1] = ult(&ps, i, n);
            expect(&failures, "memo: a proof", ps_valid(t, &ps, h, 2, ult(&ps, i, szD), 0), PS_VALID);
            expect(&failures, "memo: a proof is not kept", memo_files(dir, ent, sizeof ent), 0);
            /* the run's tier: a proof is kept in memory for the process, never on disk, and an `unsat` read from disk is not
             * believed (only this process's own z3 may claim a proof) */
            {
                StrBuf kd = {0};
                char *vm, *vd, *pd;
                FILE *f;
                pm_put(dir, "memo selftest: run tier", "unsat");
                vm = pm_get(dir, "memo selftest: run tier");
                expect(&failures, "memo: a proof is kept for the run", vm && !strcmp(vm, "unsat"), 1);
                expect(&failures, "memo: ... and not on disk", memo_files(dir, ent, sizeof ent), 0);
                sb_puts(&kd, "memo selftest: unsat on disk");
                pd = pm_path(dir, sb_cstr(&kd));
                if ((f = fopen(pd, "wb")) != NULL) { fputs(sb_cstr(&kd), f); fputc(0, f); fputs("unsat", f); fclose(f); }
                vd = pm_get(dir, sb_cstr(&kd));
                expect(&failures, "memo: an unsat on disk is a miss", vd == NULL, 1);
                remove(pd);
                free(vm); free(vd); free(pd); sb_free(&kd);
            }
            /* a counterexample: kept with its model, and a hit replays the kept model (a marker here, so not the solver's) */
            expect(&failures, "memo: a counterexample", ps_valid(t, &ps, h, 2, ult(&ps, n, i), 0), PS_INVALID);
            expect(&failures, "memo: the counterexample is kept", memo_files(dir, ent, sizeof ent), 1);
            {
                StrBuf path = {0};
                char *e, *v;
                size_t len;
                sb_printf(&path, "%s/%s", dir, ent);
                e = read_file(sb_cstr(&path), &len);
                v = e ? pm_get(dir, e) : NULL;
                expect(&failures, "memo: the kept model is the solver's", v && !strncmp(v, "sat\n", 4) && ps_model(t) && !strcmp(v + 4, ps_model(t)), 1);
                if (e) pm_put(dir, e, "sat\n(marker)");
                expect(&failures, "memo: a kept counterexample", ps_valid(t, &ps, h, 2, ult(&ps, n, i), 0), PS_INVALID);
                expect(&failures, "memo: its model is the kept one", ps_model(t) && !strcmp(ps_model(t), "(marker)"), 1);
                free(e); free(v); sb_free(&path);
            }
            memo_files(dir, NULL, 0);
            expect(&failures, "memo: factoring at a small rlimit", ps_valid(t, &ps, hf, 3, nf, 1000), PS_UNKNOWN);
            expect(&failures, "memo: the unknown is kept", memo_files(dir, ent, sizeof ent), 1);
            {
                static const char lo[] = "(set-option :rlimit 1000)";
                StrBuf path = {0}, k2 = {0}, k3 = {0};
                char *key, *at, *p3;
                size_t len;
                sb_printf(&path, "%s/%s", dir, ent);
                key = read_file(sb_cstr(&path), &len);
                if (key && (at = strstr(key, lo)) != NULL) {
                    /* the same query at a budget it cannot finish within the wait: answered from the memo, so not a timeout */
                    sb_printf(&k2, "%.*s(set-option :rlimit 4000000000)%s", (int)(at - key), key, at + strlen(lo));
                    char *v2, *v3;
                    pm_put(dir, sb_cstr(&k2), "unknown");
                    ps_wait(t, 300);
                    expect(&failures, "memo: a kept unknown skips the solver", ps_valid(t, &ps, hf, 3, nf, 4000000000UL), PS_UNKNOWN);
                    v2 = pm_get(dir, sb_cstr(&k2));
                    expect(&failures, "memo: kept", v2 && !strcmp(v2, "unknown"), 1);
                    /* planted at k3's place (k2 with its last byte changed, the same length): only k3, a NUL, then the value
                     * is k3's entry; k2's entry there, or k3 with no NUL after it, is a miss */
                    sb_printf(&k3, "%s", sb_cstr(&k2));
                    k3.data[k3.len - 1] ^= 1;
                    p3 = pm_path(dir, sb_cstr(&k3));
                    {
                        static const struct { const char *name; int which, sep, hit; } pl[] = {
                            {"memo: its own entry is a hit", 3, 0, 1},
                            {"memo: a text mismatch is a miss", 2, 0, 0},
                            {"memo: no NUL after the key is a miss", 3, 'X', 0},
                        };
                        size_t m;
                        for (m = 0; m < sizeof pl / sizeof *pl; m++) {
                            FILE *f = fopen(p3, "wb");
                            if (f) { fputs(sb_cstr(pl[m].which == 3 ? &k3 : &k2), f); fputc(pl[m].sep, f); fputs("unknown", f); fclose(f); }
                            v3 = pm_get(dir, sb_cstr(&k3));
                            expect(&failures, pl[m].name, v3 != NULL && !strcmp(v3, "unknown"), pl[m].hit);
                            free(v3);
                        }
                    }
                    remove(p3);
                    free(v2); free(p3);
                } else { fprintf(stderr, "prove selftest: memo: entry %s has no %s\n", sb_cstr(&path), lo); failures++; }
                free(key); sb_free(&path); sb_free(&k2); sb_free(&k3);
            }
            memo_files(dir, NULL, 0);           /* empties it */
            rmdir(dir);
        }
        ps_close(t);
    }
#endif

    /* the nested loop's write bound: nonlinear as bit-vectors, instant through the Int tier (S7) */
    h[0] = ule(&ps, r, lim); h[1] = ule(&ps, c, lim); h[2] = ult(&ps, i, r); h[3] = ult(&ps, j, c);
    h[4] = ule(&ps, ps_op(&ps, PS_BVMUL, r, c), szD);
    k = ult(&ps, ps_op(&ps, PS_BVADD, ps_op(&ps, PS_BVMUL, i, c), j), szD);
    expect(&failures, "fill2 bound by Int", ps_valid_int(s, &ps, h, 5, k, 10000000), PS_VALID);
    expect(&failures, "fill2 bound without r*c <= szD", ps_valid_int(s, &ps, h, 4, k, 10000000), PS_INVALID);
    expect(&failures, "fill2 bound without r <= 2^31", ps_valid_int(s, &ps, h + 1, 4, k, 10000000), PS_UNKNOWN);   /* the no-wrap proof fails */

    /* narrow images (NARROW_INT_PLAN T2): int-wide indices, spec products, views and the faithful set */
    {
        PsT i3 = ps_var(&ps, "i3", PS_BV, 32), j3 = ps_var(&ps, "j3", PS_BV, 32), r3 = ps_var(&ps, "r3", PS_BV, 32),
            c3 = ps_var(&ps, "c3", PS_BV, 32), a8 = ps_var(&ps, "a8", PS_BV, 8), u3 = ps_var(&ps, "u3", PS_BV, 32),
            v3 = ps_var(&ps, "v3", PS_BV, 32), x3 = ps_var(&ps, "x3", PS_BV, 32), y3 = ps_var(&ps, "y3", PS_BV, 32),
            z3 = ps_var(&ps, "z3", PS_BV, 32), z32 = ps_bvc(&ps, 32, 0), p, idx, g, hh[8];
#define SX(t) ps_resize(&ps, (t), 64, true)
        /* the nested loop over int: 0 <= i < r, 0 <= j < c, r * c <= szD (spec product, 64-bit) */
        hh[0] = ps_op(&ps, PS_BVSLE, z32, i3); hh[1] = ps_op(&ps, PS_BVSLT, i3, r3);
        hh[2] = ps_op(&ps, PS_BVSLE, z32, j3); hh[3] = ps_op(&ps, PS_BVSLT, j3, c3);
        hh[4] = ule(&ps, ps_op(&ps, PS_BVMUL, SX(r3), SX(c3)), szD);
        p = ps_op(&ps, PS_BVADD, ps_op(&ps, PS_BVMUL, SX(i3), SX(c3)), SX(j3));
        expect(&failures, "int fill2, spec arithmetic", ps_valid_int(s, &ps, hh, 5, ult(&ps, p, szD), 10000000), PS_VALID);
        expect(&failures, "int fill2 without r*c <= szD", ps_valid_int(s, &ps, hh, 4, ult(&ps, p, szD), 10000000), PS_INVALID);
        /* the same with int arithmetic in the code: the 32-bit product and sum must not wrap, which needs szD <= INT_MAX */
        hh[5] = ule(&ps, szD, ps_bvc(&ps, 64, 2147483647u));
        idx = ps_op(&ps, PS_BVADD, ps_op(&ps, PS_BVMUL, i3, c3), j3);
        g = ult(&ps, ps_op(&ps, PS_BVADD, zero, SX(idx)), szD);
        expect(&failures, "int fill2, 32-bit index", ps_valid_int(s, &ps, hh, 6, g, 10000000), PS_VALID);
        hh[4] = hh[5];
        expect(&failures, "int fill2 index without r*c <= szD", ps_valid_int(s, &ps, hh, 5, g, 10000000), PS_UNKNOWN);
        hh[4] = ule(&ps, ps_op(&ps, PS_BVMUL, SX(r3), SX(c3)), szD);
        expect(&failures, "int fill2 index without szD <= INT_MAX", ps_valid_int(s, &ps, hh, 5, g, 10000000), PS_UNKNOWN);
        /* views: a signed byte is below 128 signed, not unsigned */
        expect(&failures, "sext a8 <s 128", ps_valid_int(s, &ps, NULL, 0,
               ps_op(&ps, PS_BVSLT, ps_resize(&ps, a8, 32, true), ps_bvc(&ps, 32, 128)), 10000000), PS_VALID);
        expect(&failures, "sext a8 <u 128", ps_valid_int(s, &ps, NULL, 0,
               ult(&ps, ps_resize(&ps, a8, 32, true), ps_bvc(&ps, 32, 128)), 10000000), PS_INVALID);
        /* a sum in the unsigned view read signed */
        hh[0] = ult(&ps, u3, ps_bvc(&ps, 32, 1u << 30)); hh[1] = ult(&ps, v3, ps_bvc(&ps, 32, 1u << 30));
        expect(&failures, "sext of an unsigned sum", ps_valid_int(s, &ps, hh, 2,
               ps_op(&ps, PS_BVSLT, SX(ps_op(&ps, PS_BVADD, u3, v3)), ps_bvc(&ps, 64, 1u << 31)), 10000000), PS_VALID);
        /* the index shape the access goals have: 0 + sext idx below a length */
        hh[0] = ps_op(&ps, PS_BVSLE, z32, i3); hh[1] = ps_op(&ps, PS_BVSLT, i3, r3); hh[2] = ule(&ps, SX(r3), szD);
        expect(&failures, "0 + sext i <u len", ps_valid_int(s, &ps, hh, 3, ult(&ps, ps_op(&ps, PS_BVADD, zero, SX(i3)), szD), 10000000), PS_VALID);
        /* an unsigned difference: n - i <= n holds when i <= n */
        expect(&failures, "n - i <=u n with i <=u n", ps_valid_int(s, &ps, (hh[0] = ule(&ps, i, n), hh), 1,
               ule(&ps, ps_op(&ps, PS_BVSUB, n, i), n), 10000000), PS_VALID);
        /* a hypothesis whose own no-wrap proof would need it: x + y <= z with x = y = INT_MAX and z = 0 holds in
         * bit-vectors (the sum wraps negative) and is false over Int; assuming it would prove anything */
        hh[0] = ps_op(&ps, PS_BVSLE, ps_bvc(&ps, 32, 0x7fffffffu), x3); hh[1] = ps_op(&ps, PS_BVSLE, ps_bvc(&ps, 32, 0x7fffffffu), y3);
        hh[2] = ps_op(&ps, PS_BVSLE, z3, z32); hh[3] = ps_op(&ps, PS_BVSLE, ps_op(&ps, PS_BVADD, x3, y3), z3);
        expect(&failures, "circular no-wrap", ps_valid_int(s, &ps, hh, 4, ult(&ps, x3, x3), 10000000), PS_INVALID);
        /* the policy: a proof from the Int tier is taken, its other answers are not.  Here the Int tier drops the wrapping
         * hypothesis and cannot prove the goal; bit-vectors prove it from that hypothesis. */
        g = ps_op(&ps, PS_BVSLE, ps_op(&ps, PS_BVADD, x3, y3), z32);
        expect(&failures, "bit-vector proof kept", ps_prove(s, &ps, hh, 4, g, 10000000), PS_VALID);
        expect(&failures, "Int tier alone has no proof there", ps_valid_int(s, &ps, hh, 4, g, 10000000), PS_UNKNOWN);
        /* and the Int tier's `sat` is ignored: the goal x3 <u x3 is false in bit-vectors too, so INVALID stands */
        expect(&failures, "bit-vector answer kept", ps_prove(s, &ps, hh, 4, ult(&ps, x3, x3), 10000000), PS_INVALID);
        /* over a product the Int tier goes first: this goal has no bit-vector answer in the budget */
        hh[0] = ps_op(&ps, PS_BVSLE, z32, i3); hh[1] = ps_op(&ps, PS_BVSLT, i3, r3);
        hh[2] = ps_op(&ps, PS_BVSLE, z32, j3); hh[3] = ps_op(&ps, PS_BVSLT, j3, c3);
        hh[4] = ule(&ps, ps_op(&ps, PS_BVMUL, SX(r3), SX(c3)), szD);
        expect(&failures, "product goal through ps_prove", ps_prove(s, &ps, hh, 5,
               ult(&ps, ps_op(&ps, PS_BVADD, ps_op(&ps, PS_BVMUL, SX(i3), SX(c3)), SX(j3)), szD), 10000000), PS_VALID);
        /* review gaps (T2-T3 review, 2026-11-22): views, constants, the skip rule, goal shapes, the fixpoint order */
        {
            PsT m3 = ps_var(&ps, "m3", PS_BV, 32), q3 = ps_var(&ps, "q3", PS_BV, 32), ci, c64 = ps_bvc(&ps, 64, UINT64_C(1) << 63),
                bnd[5];
            /* a name the tier makes (q3.i) already taken by a bit-vector: the tier does not apply */
            (void)ps_var(&ps, "q3.i", PS_BV, 32);
            expect(&failures, "name clash with an image", ps_valid_int(s, &ps, NULL, 0, ule(&ps, q3, q3), 10000000), PS_UNKNOWN);
            /* a negative constant in the signed view: -2 < m3 < 0 means m3 = -1 */
            hh[0] = ps_op(&ps, PS_BVSLT, ps_bvc(&ps, 32, 0xfffffffeu), m3); hh[1] = ps_op(&ps, PS_BVSLT, m3, z32);
            expect(&failures, "m3 == -1", ps_valid_int(s, &ps, hh, 2, ps_op(&ps, PS_EQ, m3, ps_bvc(&ps, 32, 0xffffffffu)), 10000000), PS_VALID);
            expect(&failures, "m3 == 1 is not", ps_valid_int(s, &ps, hh, 2, ps_op(&ps, PS_EQ, m3, ps_bvc(&ps, 32, 1)), 10000000), PS_INVALID);
            expect(&failures, "m3 + 1 == 0", ps_valid_int(s, &ps, hh, 2, ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVADD, m3, ps_bvc(&ps, 32, 1)), z32), 10000000), PS_VALID);
            /* a 64-bit constant above INT64_MAX: signed it is the most negative, and 2^64 - 1 + 1 wraps */
            expect(&failures, "2^63 <s 0", ps_valid_int(s, &ps, NULL, 0, ps_op(&ps, PS_BVSLT, c64, zero), 10000000), PS_VALID);
            expect(&failures, "max + 1 wraps", ps_valid_int(s, &ps, NULL, 0,
                   ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVADD, ps_bvc(&ps, 64, UINT64_MAX), one), zero), 10000000), PS_UNKNOWN);
            /* the skip rule: a signed 64-bit product of three sign-extended ints can wrap, so its range is owed */
            hh[0] = ps_op(&ps, PS_BVSLE, z32, i3); hh[1] = ps_op(&ps, PS_BVSLE, z32, j3); hh[2] = ps_op(&ps, PS_BVSLE, z32, r3);
            ci = ps_op(&ps, PS_BVMUL, ps_op(&ps, PS_BVMUL, SX(i3), SX(j3)), SX(r3));
            expect(&failures, "triple product is not exact", ps_valid_int(s, &ps, hh, 3, ps_op(&ps, PS_BVSLE, zero, ci), 10000000), PS_UNKNOWN);
            /* subtraction: signed, with both operands non-negative, stays in range; unsigned, it can go below zero */
            hh[0] = ps_op(&ps, PS_BVSLE, z32, i3); hh[1] = ps_op(&ps, PS_BVSLE, i3, r3);
            expect(&failures, "0 <=s r - i", ps_valid_int(s, &ps, hh, 2, ps_op(&ps, PS_BVSLE, z32, ps_op(&ps, PS_BVSUB, r3, i3)), 10000000), PS_VALID);
            expect(&failures, "u - v <=u u unconditionally", ps_valid_int(s, &ps, NULL, 0, ule(&ps, ps_op(&ps, PS_BVSUB, u3, v3), u3), 10000000), PS_UNKNOWN);
            /* zero-extension of a leaf first read signed: x3 <s 0 means zext x3 >= 2^31 */
            hh[0] = ps_op(&ps, PS_BVSLT, x3, z32);
            expect(&failures, "zext of a negative", ps_valid_int(s, &ps, hh, 1,
                   ule(&ps, ps_bvc(&ps, 64, 0x80000000u), ps_resize(&ps, x3, 64, false)), 10000000), PS_VALID);
            /* nested implications and a conjunct that holds only under its own antecedent */
            hh[0] = ps_op(&ps, PS_BVSLT, i3, r3); hh[1] = ps_op(&ps, PS_BVSLE, z32, i3);
            g = ult(&ps, SX(i3), SX(r3));
            expect(&failures, "nested implications", ps_valid_int(s, &ps, NULL, 0,
                   ps_op(&ps, PS_IMP, hh[0], ps_op(&ps, PS_IMP, hh[1], g)), 10000000), PS_VALID);
            expect(&failures, "an antecedent does not leak to its sibling", ps_valid_int(s, &ps, NULL, 0,
                   ps_op(&ps, PS_AND, ps_op(&ps, PS_IMP, hh[1], ps_op(&ps, PS_BVSLE, zero, SX(i3))),
                         ps_op(&ps, PS_BVSLE, zero, SX(i3))), 10000000), PS_INVALID);
            /* the fixpoint in reverse order: the sum's hypothesis is listed before the bounds that make it faithful */
            bnd[0] = ps_op(&ps, PS_BVSLE, ps_op(&ps, PS_BVADD, x3, y3), z32);
            bnd[1] = ps_op(&ps, PS_BVSLE, x3, ps_bvc(&ps, 32, 1000)); bnd[2] = ps_op(&ps, PS_BVSLE, y3, ps_bvc(&ps, 32, 1000));
            bnd[3] = ps_op(&ps, PS_BVSLE, ps_bvc(&ps, 32, 0xfffffc18u), x3); bnd[4] = ps_op(&ps, PS_BVSLE, ps_bvc(&ps, 32, 0xfffffc18u), y3);
            expect(&failures, "fixpoint, hypothesis first", ps_valid_int(s, &ps, bnd, 5,
                   ps_op(&ps, PS_BVSLT, ps_op(&ps, PS_BVADD, x3, y3), ps_bvc(&ps, 32, 1)), 10000000), PS_VALID);
            /* what joins the set because of an antecedent leaves with it: the sum's hypothesis is faithful only under the
             * bounds, so the sibling conjunct, proved without them, must not see it */
            {
                PsT bb = ps_op(&ps, PS_AND, ps_op(&ps, PS_AND, bnd[1], bnd[2]), ps_op(&ps, PS_AND, bnd[3], bnd[4]));
                PsT sum1 = ps_op(&ps, PS_BVSLT, ps_op(&ps, PS_BVADD, x3, y3), ps_bvc(&ps, 32, 1));
                expect(&failures, "a joined hypothesis leaves with its antecedent", ps_valid_int(s, &ps, bnd, 1,
                       ps_op(&ps, PS_AND, ps_op(&ps, PS_IMP, bb, sum1), sum1), 10000000), PS_UNKNOWN);
                expect(&failures, "and joins again under the next antecedent", ps_valid_int(s, &ps, bnd, 1,
                       ps_op(&ps, PS_AND, ps_op(&ps, PS_IMP, bb, sum1), ps_op(&ps, PS_IMP, bb, sum1)), 10000000), PS_VALID);
                /* a proof of the sum's no-wrap made under the bounds is not a proof without them: x + y <= 0 with y >= 0
                 * gives x <= 0 over Int only */
                PsT hs[2], xz = ps_op(&ps, PS_BVSLE, x3, z32);
                hs[0] = bnd[0]; hs[1] = ps_op(&ps, PS_BVSLE, z32, y3);
                expect(&failures, "a proof from the antecedent's set leaves with it", ps_valid_int(s, &ps, hs, 2,
                       ps_op(&ps, PS_AND, ps_op(&ps, PS_IMP, bb, xz), ps_op(&ps, PS_IMP, ps_op(&ps, PS_BVSLE, z3, z3), xz)), 10000000), PS_INVALID);
                expect(&failures, "x <= 0 under the bounds", ps_valid_int(s, &ps, hs, 2, ps_op(&ps, PS_IMP, bb, xz), 10000000), PS_VALID);
                /* what joined under the outer antecedent survives an inner implication's pop */
                expect(&failures, "outer join survives the inner pop", ps_valid_int(s, &ps, hs, 2,
                       ps_op(&ps, PS_IMP, bb, ps_op(&ps, PS_AND, ps_op(&ps, PS_IMP, ps_op(&ps, PS_BVSLE, z3, z3), xz), xz)), 10000000), PS_VALID);
                expect(&failures, "and joins under it", ps_valid_int(s, &ps, bnd, 1, ps_op(&ps, PS_IMP, bb, sum1), 10000000), PS_VALID);
            }
            /* the retry: no multiply, so bit-vectors go first, and at a budget (z3's deterministic rlimit, measured 2026-11-22:
             * `unknown` for bit-vectors from 100 to 10000, proved from 30000; the Int tier proves from 3000) they give no
             * answer while the Int tier proves it, and ps_prove takes the proof */
            hh[0] = ps_op(&ps, PS_BVSLE, z32, i3); hh[1] = ps_op(&ps, PS_BVSLT, i3, r3); hh[2] = ule(&ps, SX(r3), szD);
            g = ult(&ps, ps_op(&ps, PS_BVADD, zero, SX(i3)), szD);
            expect(&failures, "retry: bit-vectors alone say unknown", ps_valid(s, &ps, hh, 3, g, 6000), PS_UNKNOWN);
            expect(&failures, "retry: unknown becomes valid", ps_prove(s, &ps, hh, 3, g, 6000), PS_VALID);
            /* truncation: the tier does not apply */
            expect(&failures, "truncation", ps_valid_int(s, &ps, NULL, 0, ult(&ps, ps_resize(&ps, x, 32, false), ps_bvc(&ps, 32, 5)), 10000000), PS_UNKNOWN);
        }
#undef SX
    }

    /* wrap: x < x + 1 is false at the top, and the Int tier must not say otherwise */
    k = ult(&ps, x, ps_op(&ps, PS_BVADD, x, one));
    expect(&failures, "x < x + 1 in bit-vectors", ps_valid(s, &ps, NULL, 0, k, 0), PS_INVALID);
    expect(&failures, "x < x + 1 by Int", ps_valid_int(s, &ps, NULL, 0, k, 10000000), PS_UNKNOWN);

    /* arrays and a quantifier: copied below i, so equal at 0 if 0 < i */
    {
        PsT kv = ps_var(&ps, "kq", PS_BV, 64);
        PsT eq = ps_op(&ps, PS_EQ, ps_op(&ps, PS_SEL, d, kv), ps_op(&ps, PS_SEL, src, kv));
        PsT all = ps_forall(&ps, kv, ps_op(&ps, PS_IMP, ult(&ps, kv, i), eq));
        PsT g0 = ps_op(&ps, PS_EQ, ps_op(&ps, PS_SEL, d, zero), ps_op(&ps, PS_SEL, src, zero));
        h[0] = all; h[1] = ult(&ps, zero, i);
        expect(&failures, "forall instance", ps_valid(s, &ps, h, 2, g0, 0), PS_VALID);
        expect(&failures, "forall without 0 < i", ps_valid(s, &ps, h, 1, g0, 0), PS_INVALID);
        expect(&failures, "store then select", ps_valid(s, &ps, NULL, 0,
               ps_op(&ps, PS_EQ, ps_op(&ps, PS_SEL, ps_store(&ps, d, zero, ps_bvc(&ps, 8, 7)), zero), ps_bvc(&ps, 8, 7)), 0), PS_VALID);
        /* the instantiation tier: a quantifier to prove is proved at a fresh constant (a smaller bound follows, a
         * larger one does not, and one more copied element does), by the fallback when the tier says nothing */
        {
            PsT jb = ps_var(&ps, "jq", PS_BV, 64);
            PsT gj = ps_forall(&ps, kv, ps_op(&ps, PS_IMP, ult(&ps, kv, jb), eq));
            PsT step = ps_op(&ps, PS_EQ, ps_op(&ps, PS_SEL, ps_store(&ps, d, i, ps_op(&ps, PS_SEL, src, i)), kv), ps_op(&ps, PS_SEL, src, kv));
            PsT gi1 = ps_forall(&ps, kv, ps_op(&ps, PS_IMP, ult(&ps, kv, ps_op(&ps, PS_BVADD, i, one)), step));
            h[0] = all; h[1] = ps_op(&ps, PS_BVULE, jb, i);
            expect(&failures, "forall goal, smaller bound", ps_valid(s, &ps, h, 2, gj, 0), PS_VALID);
            expect(&failures, "forall goal, larger bound", ps_valid(s, &ps, h, 1, gj, 0), PS_INVALID);
            expect(&failures, "forall goal, one more copied", ps_valid(s, &ps, h, 1, gi1, 0), PS_VALID);
            expect(&failures, "forall goal, two more", ps_valid(s, &ps, h, 1,
                   ps_forall(&ps, kv, ps_op(&ps, PS_IMP, ult(&ps, kv, ps_op(&ps, PS_BVADD, i, ps_bvc(&ps, 64, 2))), step)), 0), PS_INVALID);
        }
    }
    /* narrow widths, subtraction, signed order and resize (docs/PROVE_OBLIGATIONS_DESIGN.md section 3) */
    {
        PsT u = ps_var(&ps, "u32", PS_BV, 32), v = ps_var(&ps, "v32", PS_BV, 32), b8 = ps_var(&ps, "b8", PS_BV, 8);
        PsT z32 = ps_bvc(&ps, 32, 0), max32 = ps_bvc(&ps, 32, 0xffffffffu), one32 = ps_bvc(&ps, 32, 1), c80 = ps_bvc(&ps, 8, 0x80);
        PsT sx = ps_resize(&ps, c80, 32, true), zx = ps_resize(&ps, c80, 32, false);
        PsT a16 = ps_var(&ps, "A16", PS_ARR, 16), a32 = ps_var(&ps, "A32", PS_ARR, 32);
        PsT st;
        /* a 32-bit add wraps; with the top value excluded it does not */
        k = ult(&ps, u, ps_op(&ps, PS_BVADD, u, one32));
        expect(&failures, "32-bit u < u + 1", ps_valid(s, &ps, NULL, 0, k, 0), PS_INVALID);
        h[0] = ps_op(&ps, PS_NOT, ps_op(&ps, PS_EQ, u, max32), 0);
        expect(&failures, "32-bit u < u + 1 below the top", ps_valid(s, &ps, h, 1, k, 0), PS_VALID);
        expect(&failures, "(u - v) + v == u", ps_valid(s, &ps, NULL, 0,
               ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVADD, ps_op(&ps, PS_BVSUB, u, v), v), u), 0), PS_VALID);
        /* ite: min(u, v) <=u u; with the arms swapped it is max, which is not (the printer or evaluator swapping arms is the mutant) */
        expect(&failures, "ite(u <u v, u, v) <=u u", ps_valid(s, &ps, NULL, 0, ule(&ps, ps_ite(&ps, ult(&ps, u, v), u, v), u), 0), PS_VALID);
        expect(&failures, "ite(u <u v, v, u) <=u u", ps_valid(s, &ps, NULL, 0, ule(&ps, ps_ite(&ps, ult(&ps, u, v), v, u), u), 0), PS_INVALID);
        /* shifts: left is doubling, the logical right never grows, the arithmetic right keeps the sign, and a count of w is 0 or the sign */
        expect(&failures, "u << 1 == u + u", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVSHL, u, one32), ps_op(&ps, PS_BVADD, u, u)), 0), PS_VALID);
        expect(&failures, "u >>l 1 <=u u", ps_valid(s, &ps, NULL, 0, ule(&ps, ps_op(&ps, PS_BVLSHR, u, one32), u), 0), PS_VALID);
        expect(&failures, "u >>l 1 == u >>a 1", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVLSHR, u, one32), ps_op(&ps, PS_BVASHR, u, one32)), 0), PS_INVALID);
        h[0] = ps_op(&ps, PS_BVSLT, u, z32);
        expect(&failures, "u <s 0 means u >>a 31 == -1", ps_valid(s, &ps, h, 1, ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVASHR, u, ps_bvc(&ps, 32, 31)), max32), 0), PS_VALID);
        expect(&failures, "u << 32 == 0", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVSHL, u, ps_bvc(&ps, 32, 32)), z32), 0), PS_VALID);
        /* division (kept to constant divisors: z3 does not settle a 32-bit variable one in a minute): a power of two divides as a shift and
         * its remainder is a mask, signed ones truncate toward zero (the remainder takes the dividend's sign), and a zero divisor is the solver's (all ones; the dividend), which the code owes against */
        expect(&failures, "u %u 8 == u & 7", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ,
               ps_op(&ps, PS_BVUREM, u, ps_bvc(&ps, 32, 8)), ps_op(&ps, PS_BVAND, u, ps_bvc(&ps, 32, 7))), 0), PS_VALID);
        expect(&failures, "u %s 8 <=s 0 is not valid", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_BVSLE,
               ps_op(&ps, PS_BVSREM, u, ps_bvc(&ps, 32, 8)), z32), 0), PS_INVALID);
        expect(&failures, "u /u 4 == u >>l 2", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ,
               ps_op(&ps, PS_BVUDIV, u, ps_bvc(&ps, 32, 4)), ps_op(&ps, PS_BVLSHR, u, ps_bvc(&ps, 32, 2))), 0), PS_VALID);
        expect(&failures, "u /s 2 == u /u 2 is not valid", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ,
               ps_op(&ps, PS_BVSDIV, u, ps_bvc(&ps, 32, 2)), ps_op(&ps, PS_BVUDIV, u, ps_bvc(&ps, 32, 2))), 0), PS_INVALID);
        expect(&failures, "-7 %s 2 == -1", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ,
               ps_op(&ps, PS_BVSREM, ps_bvc(&ps, 32, 0xfffffff9u), ps_bvc(&ps, 32, 2)), max32), 0), PS_VALID);
        expect(&failures, "u /u 0 == all ones", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVUDIV, u, z32), max32), 0), PS_VALID);
        /* signed order is not unsigned order (a signed compare read as unsigned is the mutant) */
        expect(&failures, "u <s 0 is satisfiable", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_NOT, ps_op(&ps, PS_BVSLT, u, z32), 0), 0), PS_INVALID);
        expect(&failures, "u <u 0 is never", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_NOT, ult(&ps, u, z32), 0), 0), PS_VALID);
        h[0] = ps_op(&ps, PS_BVSLT, u, z32);
        expect(&failures, "u <s 0 means u >u 2^31 - 1", ps_valid(s, &ps, h, 1, ult(&ps, ps_bvc(&ps, 32, 0x7fffffff), u), 0), PS_VALID);
        expect(&failures, "u <=s u", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_BVSLE, u, u), 0), PS_VALID);
        /* sign-extension: 0x80 as 8 bits is -128, and zero-extension must differ from it */
        expect(&failures, "sext 0x80 == 0xffffff80", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ, sx, ps_bvc(&ps, 32, 0xffffff80u)), 0), PS_VALID);
        expect(&failures, "zext 0x80 == 0x80", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ, zx, ps_bvc(&ps, 32, 0x80)), 0), PS_VALID);
        expect(&failures, "zext 0x80 == sext 0x80", ps_valid(s, &ps, NULL, 0, ps_op(&ps, PS_EQ, zx, sx), 0), PS_INVALID);
        expect(&failures, "trunc 0x1ff to 8 == 0xff", ps_valid(s, &ps, NULL, 0,
               ps_op(&ps, PS_EQ, ps_resize(&ps, ps_bvc(&ps, 32, 0x1ff), 8, false), ps_bvc(&ps, 8, 0xff)), 0), PS_VALID);
        expect(&failures, "sext keeps the sign",  ps_valid(s, &ps, NULL, 0,
               ps_op(&ps, PS_EQ, ps_op(&ps, PS_BVSLT, ps_resize(&ps, b8, 32, true), z32), ps_op(&ps, PS_BVSLT, b8, ps_bvc(&ps, 8, 0))), 0), PS_VALID);
        /* arrays with 16- and 32-bit elements */
        st = ps_store(&ps, a32, zero, ps_bvc(&ps, 32, 7));
        expect(&failures, "32-bit store then select", ps_valid(s, &ps, NULL, 0,
               ps_op(&ps, PS_EQ, ps_op(&ps, PS_SEL, st, zero), ps_bvc(&ps, 32, 7)), 0), PS_VALID);
        expect(&failures, "16-bit select is not 8-bit", ps_valid(s, &ps, NULL, 0,
               ps_op(&ps, PS_EQ, ps_op(&ps, PS_SEL, a16, zero), ps_bvc(&ps, 16, 7)), 0), PS_INVALID);
        /* an unsigned difference can wrap without i <=u n: the obligation fails and the tier says nothing */
        expect(&failures, "bvsub without i <=u n", ps_valid_int(s, &ps, NULL, 0, ule(&ps, ps_op(&ps, PS_BVSUB, n, i), n), 10000000), PS_UNKNOWN);
    }

    /* a spec's exact arithmetic (PS_B2I): Int terms over bit-vector readings, proved by the Int tier alone */
    {
        PsT ru = ps_b2i(&ps, r, false), cu = ps_b2i(&ps, c, false), du = ps_b2i(&ps, szD, false);
        PsT hb[3], goal, m1 = ps_bvc(&ps, 64, UINT64_MAX), two64 = ps_op(&ps, PS_IADD, ps_intc(&ps, UINT64_C(1) << 63), ps_intc(&ps, UINT64_C(1) << 63));    /* 2^64 */
        hb[0] = ps_op(&ps, PS_ILE, ps_op(&ps, PS_IMUL, ru, cu), du);                      /* r * c <= len, over Int: no wrap */
        hb[1] = ult(&ps, i, r);
        hb[2] = ult(&ps, j, c);
        goal = ps_op(&ps, PS_ILT, ps_op(&ps, PS_IADD, ps_op(&ps, PS_IMUL, ps_b2i(&ps, i, false), cu), ps_b2i(&ps, j, false)), du);
        expect(&failures, "i*c + j < len from r*c <= len (Int tier)", ps_valid_int(s, &ps, hb, 3, goal, 10000000), PS_VALID);
        expect(&failures, "the same through ps_prove", ps_prove(s, &ps, hb, 3, goal, 10000000), PS_VALID);
        expect(&failures, "the same without r*c <= len", ps_valid_int(s, &ps, hb + 1, 2, goal, 10000000), PS_INVALID);
        expect(&failures, "bit-vectors have no Int terms", ps_valid(s, &ps, hb, 3, goal, 10000000), PS_UNKNOWN);
        /* a leaf's signed and unsigned readings differ: all ones is -1 or 2^64 - 1 */
        expect(&failures, "signed all-ones + 1 == 0", ps_valid_int(s, &ps, NULL, 0,
               ps_op(&ps, PS_EQ, ps_op(&ps, PS_IADD, ps_b2i(&ps, m1, true), ps_intc(&ps, 1)), ps_intc(&ps, 0)), 10000000), PS_VALID);
        expect(&failures, "unsigned all-ones + 1 == 0", ps_valid_int(s, &ps, NULL, 0,
               ps_op(&ps, PS_EQ, ps_op(&ps, PS_IADD, ps_b2i(&ps, m1, false), ps_intc(&ps, 1)), ps_intc(&ps, 0)), 10000000), PS_INVALID);
        /* the arithmetic does not wrap: a 64-bit square can pass 2^64 */
        expect(&failures, "r*r < 2^64 is not valid", ps_valid_int(s, &ps, NULL, 0, ps_op(&ps, PS_ILT, ps_op(&ps, PS_IMUL, ru, ru), two64), 10000000), PS_INVALID);
        expect(&failures, "r*r < 2^64 from r < 2^32", ps_valid_int(s, &ps, (PsT[]){ult(&ps, r, ps_bvc(&ps, 64, UINT64_C(1) << 32))}, 1,
               ps_op(&ps, PS_ILT, ps_op(&ps, PS_IMUL, ru, ru), two64), 10000000), PS_VALID);
    }

    /* a write chain through one array shares: each store's value reads the array it writes into, so 40 links are 2^40 nodes as
     * a tree.  The walks and the printer take the DAG: the text is linear, no walk lags, and the solver proves the chain's value. */
    {
        PsT m0 = ps_var(&ps, "M0", PS_ARR, 8), m = m0, g;
        int link;
        for (link = 0; link < 40; link++)
            m = ps_store(&ps, m, i, ps_op(&ps, PS_BVADD, ps_op(&ps, PS_SEL, m, i), ps_bvc(&ps, 8, 1)));
        ps_print(&ps, m, &sb);
        if (sb.len > 20000) { fprintf(stderr, "prove selftest: a 40-link chain prints %zu bytes\n", sb.len); failures++; }
        sb_free(&sb);
        expect(&failures, "no quantifier in the chain", ps_has(&ps, m, PS_FORALL), 0);
        g = ps_op(&ps, PS_EQ, ps_op(&ps, PS_SEL, m, i), ps_op(&ps, PS_BVADD, ps_op(&ps, PS_SEL, m0, i), ps_bvc(&ps, 8, 40)));
        expect(&failures, "40 increments of one cell", ps_valid(s, &ps, NULL, 0, g, 0), PS_VALID);
        g = ps_op(&ps, PS_EQ, ps_op(&ps, PS_SEL, m, i), ps_op(&ps, PS_BVADD, ps_op(&ps, PS_SEL, m0, i), ps_bvc(&ps, 8, 41)));
        expect(&failures, "not 41", ps_valid(s, &ps, NULL, 0, g, 0), PS_INVALID);
    }
    ps_close(s);
    ps_free(&ps);
    return failures != 0;
}
