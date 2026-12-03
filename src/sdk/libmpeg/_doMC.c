/* @orig func_00102D48 0x00102D48 */
#include "ps2types.h"

/*
 * func_00102D48 (_doMC)
 *
 * Updates/calculates motion blur / color matrix buffers or memory card state.
 * Performs iterative callbacks for registered objects, optionally invokes
 * func_00107F20 on certain flags, and dispatches to vector/MMI processing
 * loops (func_00103C48 / func_00103BE8) based on state flags.
 */

struct SubEntry {
    u8 pad0[0x1c];
};

typedef void (*McFn)(void *);

struct MCStruct {
    /* 0x000 */ u8 pad0[4];
    /* 0x004 */ void *src;              /* source block buffer */
    /* 0x008 */ u8 pad08[0x20];
    /* 0x028 */ McFn fn1[4];            /* per-entry routines, written by _getRef0 (+0x28 + 4*i) */
    /* 0x038 */ McFn fn2[4];            /* (+0x38 + 4*i) */
    /* 0x048 */ struct SubEntry sub[4];
    /* 0x0b8 */ u8 padB8[0x70];
    /* 0x128 */ void *dstBuf;
    /* 0x12c */ s32 count;
    /* 0x130 */ s32 flag130;
    /* 0x134 */ s32 pad134;
    /* 0x138 */ s32 enabled;
    /* 0x13c */ s32 flag13c;
};
_Static_assert(sizeof(struct MCStruct) == 0x140, "MCStruct size");

extern struct MCStruct D_001DBBF8[];
extern void *D_001DB5E0;
extern u8 D_001E5F38[];

extern void _Error(void *arg0);
extern void _copyRefImage(void *dst, void *src);
extern void _copyAddRefImage(void *dst, void *src1, void *src2);

void _doMC(s32 idx) {
    struct MCStruct *mc = &D_001DBBF8[idx];

    if (mc->enabled != 0 && mc->count > 0) {
        s32 i;
        for (i = 0; i < mc->count; i++) {
            mc->fn1[i](&mc->sub[i]);
            mc->fn2[i]((u8 *)&mc->sub[i] + 0x70);
        }
    }

    if (mc->flag130 != 0 && mc->flag13c != 0) {
        _Error(D_001E5F38);
    }

    if (mc->flag130 != 0) {
        _copyRefImage(mc->dstBuf, mc->src);
        return;
    }

    if (mc->flag13c != 0) {
        _copyRefImage(mc->dstBuf, D_001DB5E0);
        return;
    }

    _copyAddRefImage(mc->dstBuf, D_001DB5E0, mc->src);
}
