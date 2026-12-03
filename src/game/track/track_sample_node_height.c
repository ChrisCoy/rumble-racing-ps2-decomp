/* @orig func_00162AC0 0x00162AC0 */
#include "ps2types.h"

/*
 * Callee and global declarations
 */
extern f32 track_query_ground(u32 a0, void *a1, s32 a2);

struct UnknownSub {
    u8 pad0[0x24];
    f32 val24;
    u8 pad28[0xc];
    f32 val34;
};

struct UnknownRoot {
    u8 pad0[0xc];
    struct UnknownSub *sub;
};

extern struct UnknownRoot *D_000007CC;

/*
 * Evaluates or samples a parameter/property based on mode (param_3 / $s0).
 * Temporarily overrides a field at offset 4 of obj, calls func_00162670,
 * and restores the original value before returning.
 */
f32 track_sample_node_height(u32 a0, f32 *obj, s32 mode)
{
    f32 orig_val;
    f32 res;
    f32 res2;

    if (mode == 3) {
        return 0.0f;
    }

    orig_val = obj[1];
    obj[1] = D_000007CC->sub->val24;

    res = track_query_ground(a0, obj, 0);

    if (res == -65536.0f) {
        obj[1] = orig_val;
        res = D_000007CC->sub->val24;
    } else {
        if (mode == -1 || (u32)(mode - 1) < 2) {
            obj[1] = D_000007CC->sub->val34;
            res2 = track_query_ground(a0, obj, 0);
            if (mode == 1) {
                res = (res + res2) / 2.0f;
            } else {
                res = res2;
            }
        }
        obj[1] = orig_val;
    }

    return res;
}
