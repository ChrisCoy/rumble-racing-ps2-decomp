#include "ps2types.h"

/* Ribbon trail manager descriptor (-0x3E08($gp)): [0]=pool, [3]=alloc_count */
extern u32 *D_001ED8E8;

#define FX_RIBBON_BUF_STRIDE  0x57E50
#define FX_RIBBON_ENTRY_SIZE  0x2D0

/*
 * fx_ribbon_alloc (@orig func_001BE440)
 *
 * Allocates a ribbon trail slot in both double buffers, copying the 48-byte
 * descriptor (RGBA + local offset + duration params), precomputing 0..255
 * integer RGBA channels at +0x30, and resetting the ring-buffer state.
 * Returns the allocated slot index.
 */
s32 fx_ribbon_alloc(const f32 *desc)
{
    s32 i;
    u8 *dst;
    u32 *mgr = D_001ED8E8;
    u8 *pool = (u8 *)mgr[0];
    s32 index = (s32)mgr[3];

    for (i = 0; i < 2; i++) {
        dst = pool + (i * FX_RIBBON_BUF_STRIDE) + (index * FX_RIBBON_ENTRY_SIZE);

        /* Copy 48-byte ribbon descriptor via 3 MMI quadword copies (lq/sq). */
        ps2_copy_qword((u32)(uintptr_t)dst + 0x00, (u32)(uintptr_t)desc + 0x00);
        ps2_copy_qword((u32)(uintptr_t)dst + 0x10, (u32)(uintptr_t)desc + 0x10);
        ps2_copy_qword((u32)(uintptr_t)dst + 0x20, (u32)(uintptr_t)desc + 0x20);

        /* Pre-scaled 0..255 RGBA components */
        *(s32 *)(dst + 0x30) = (s32)(desc[0] * 255.0f);
        *(s32 *)(dst + 0x34) = (s32)(desc[1] * 255.0f);
        *(s32 *)(dst + 0x38) = (s32)(desc[2] * 255.0f);
        *(s32 *)(dst + 0x3C) = (s32)(desc[3] * 255.0f);

        /* Reset circular point ring: tail=0, head=1, count=0, last_frame=0, total_dt=0 */
        *(u8 *)(dst + 0x2C4) = 0;
        *(u8 *)(dst + 0x2C5) = 1;
        *(u8 *)(dst + 0x2C6) = 0;
        *(u32 *)(dst + 0x2C8) = 0;
        *(u32 *)(dst + 0x2CC) = 0;
    }

    mgr[3] = index + 1;
    return index;
}
