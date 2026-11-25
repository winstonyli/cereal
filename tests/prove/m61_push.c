/* The shape of hash.h m61_push (unconstrained arguments: both contracts owed and not proved) and m61_concat (constrained: all proved). */
typedef unsigned long long u64;
#pragma cereal requires a < 0x1FFFFFFFFFFFFFFF && b < 0x1FFFFFFFFFFFFFFF
#pragma cereal ensures return < 0x1FFFFFFFFFFFFFFF
u64 add(u64 a, u64 b);
#pragma cereal requires a < 0x1FFFFFFFFFFFFFFF && b < 0x1FFFFFFFFFFFFFFF
#pragma cereal ensures return < 0x1FFFFFFFFFFFFFFF
u64 mul(u64 a, u64 b);
u64 push(u64 h, u64 v) { return add(mul(h, 7), v); }
u64 concat(u64 ha, u64 hb)
{
#pragma cereal requires ha < 0x1FFFFFFFFFFFFFFF && hb < 0x1FFFFFFFFFFFFFFF
#pragma cereal ensures return < 0x1FFFFFFFFFFFFFFF
    return add(mul(ha, 7), hb);
}
