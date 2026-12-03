/* @orig func_001468E0 0x001468E0 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void util_mem_copy(void *dst, u32 src, s32 size); /* func_00120330 */
extern void obf_node_set_texturing(u32 arg0, s32 arg1); /* func_0012CEB0 */
extern void fx_orbit_destroy(u8 *obj); /* func_001CD6D0 */

/*
 * Global data referenced via $gp offset 0x0a82
 */
extern u8 D_001F2172[];

/*
 * func_001468E0
 *
 * Handles subsystem/entity state cleanup and flag reset based on bits in flags parameter.
 * Manipulates state flags, clears references, iterates arrays, and invokes callbacks.
 */
void car_powerup_clear_effects(u8 *obj, u32 flags)
{
    u8 *sub = *(u8 **)(obj + 0xEC);

    if (flags & 0x400) {
        *(u32 *)(sub + 0x9F4) &= ~0x4;
    }

    if (flags & 0x2) {
        *(u32 *)(sub + 0x9F4) &= ~0x8;
        *(u32 *)(sub + 0x1C) &= ~0x10000;
    }

    if (flags & 0x4) {
        u8 *ptr914 = *(u8 **)(sub + 0x914);
        if (ptr914 != NULL) {
            *(u32 *)(ptr914 + 0xC) |= 0x20000000;
        }

        *(u32 *)(sub + 0x914) = 0;
        *(u32 *)(sub + 0x9F4) &= ~0x80;

        {
            /* 001469A8..001469BC: lw v1,0x14(sub); lw v1,(v1); lw s2,0x70(v1); lw s3,0x10(s2+i*4) */
            u8 *p14_0 = *(u8 **)(*(u8 **)(sub + 0x14));
            u8 *slotBase = *(u8 **)(p14_0 + 0x70);
            s32 i;
            for (i = 0; i < 4; i++) {
                u8 *item = *(u8 **)(slotBase + 0x10 + i * 4);
                if (item != NULL) {
                    s16 count = *(s16 *)(*(u8 **)(item + 0x10));
                    while (count > 0) {
                        u32 *arr = *(u32 **)(item + 0x18);
                        obf_node_set_texturing(arr[count - 1], 1);
                        count--;
                    }
                }
            }
        }

        {
            u8 *p14 = *(u8 **)(*(u8 **)(sub + 0x14));
            *(u32 *)(p14 + 0x78) &= ~0x8;
        }
    }

    if (flags & 0x80) {
        s32 i;
        for (i = 0; i < 4; i++) {
            u8 *elem = *(u8 **)(sub + 0x8F4 + i * 4);
            if (elem != NULL) {
                *(u32 *)(elem + 0x628) &= ~0x1;
                *(f32 *)(elem + 0x3C) = 0.5f; /* 0x3F000000 */
            }
        }
        *(u32 *)(sub + 0x9F4) &= ~0x10;
    }

    if (flags & 0x40) {
        *(u32 *)(sub + 0x9F4) &= ~0x20;
        *(u32 *)(sub + 0x9E0) = 0;

        {
            u8 *pA08 = *(u8 **)(sub + 0xA08);
            u8 idx = *(u8 *)(pA08 + 0x137);
            if (D_001F2172[idx * 8] == 0x1E || *(s32 *)(sub + 0x74) == 1) {
                s32 count = *(s32 *)(sub + 0x960);
                s32 i;
                for (i = 0; i < count; i++) {
                    u8 *entry = *(u8 **)(sub + 0x974 + i * 0x30);
                    if (entry != NULL) {
                        util_mem_copy(entry + 0x10, 0x1E1FA0, 0x80);
                    }
                }
            }
        }
    }

    if (flags & 0x1) {
        s32 count = *(s32 *)(sub + 0x960);
        s32 i;
        *(u32 *)(sub + 0x9F4) &= ~0x40;
        for (i = 0; i < count; i++) {
            u8 *entry = *(u8 **)(sub + 0x970 + i * 0x30);
            *(u32 *)(entry + 0x90) = 0;
        }
    }

    if (flags & 0x100) {
        *(u32 *)(sub + 0x9F4) &= ~0x2000;
        *(u32 *)(sub + 0x1C) &= ~0x10000;
        if (*(u8 **)(sub + 0xA34) != NULL) {
            fx_orbit_destroy(*(u8 **)(sub + 0xA34));
            *(u32 *)(sub + 0xA34) = 0;
        }
    }
}
