/* @orig func_001B5CD0 0x001B5CD0 */
#include "ps2types.h"

/*
 * func_001B5CD0:
 * Initializes a sound/audio buffer structure (D_001ED0E0 / -0x4610($gp)),
 * fills a 256-entry swizzled/tiled wave/lookup table buffer, allocates sound hardware buffers,
 * sets up voice/DMA parameters on stack, flushes cache, and sets playback volume/rates.
 */

extern void* D_001ED0E0;
extern u8 D_001F0260;

extern u32 heap_alloc(u32, u32, u32); /* func_00120E60 */
extern u32 camera_create(s32); /* func_001549B0 */
extern void camera_set_rotation(f32 rx, f32 ry, f32 rz, u8 *obj, s32 flag); /* func_00154A30 */
extern u32 gs_vram_alloc(void*, u32); /* func_0012A9F0 */
extern void sceGsSetDefLoadImage(void*, s16, s32, s32, s32, s32, s32, s32); /* func_00100DC8 */
extern void FlushCache(s32 mode); /* func_00109620 */
extern void sceGsExecLoadImage(void*, void*); /* func_001010F0 */
extern s32 sceGsSyncPath(s32 mode); /* func_00100AB0 */

void dyn_shadow_sys_init(s32 param_1)
{
    u8 stack_buf[96] __attribute__((aligned(16)));
    u8 *base;
    s32 i;
    u32 handle;

    base = (u8 *)D_001ED0E0;
    *(u8 *)(base + 0x508) = (u8)param_1;

    if (param_1 == 0) {
        *(u32 *)(base + 0x484) = heap_alloc(0x5DC00, 2, 0x10);
        *(u32 *)(base + 0x488) = 3000;
    } else {
        *(u32 *)(base + 0x484) = 0x70000000;
        *(u32 *)(base + 0x488) = 0x80;
    }

    *(u32 *)(base + 0x4B0) = 0x4B189680;
    *(u32 *)(base + 0x4B4) = 0x4B189680;
    *(u32 *)(base + 0x4B8) = 0x4B189680;
    *(u32 *)(base + 0x4BC) = 0x4B189680;

    *(u32 *)(base + 0x4C0) = 0xCB189680;
    *(u32 *)(base + 0x4C4) = 0xCB189680;
    *(u32 *)(base + 0x4C8) = 0xCB189680;
    *(u32 *)(base + 0x4CC) = 0xCB189680;

    *(f32 *)(base + 0x4D0) = 0.5f;
    *(u32 *)(base + 0x4D4) = 0;
    *(f32 *)(base + 0x4D8) = 0.5f;
    *(f32 *)(base + 0x4DC) = 0.5f;

    handle = camera_create(-1);
    *(u32 *)(base + 0x47C) = handle;
    camera_set_rotation(0.0f, 1.5707964f, 0.0f, (u8 *)handle, 0);

    /* Swizzled 256-entry table generation: 4 bytes per entry */
    for (i = 0; i < 256; i++) {
        s32 v1 = i & 0xF;
        s32 v0;
        s32 a1;

        if (i < 0 && v1 != 0) {
            v1 -= 0x10;
        }
        v0 = v1 >> 3;
        if (v1 < 0) {
            v0 = (v1 + 7) >> 3;
        }
        v1 = v0 << 4;

        v0 = i & 7;
        if (i < 0 && v0 != 0) {
            v0 -= 8;
        }
        a1 = v0 + v1;

        v1 = i & 0x1F;
        if (i < 0 && v1 != 0) {
            v1 -= 0x20;
        }
        v0 = v1 >> 4;
        if (v1 < 0) {
            v0 = (v1 + 0xF) >> 4;
        }
        v0 = v0 << 3;
        v1 = a1 + v0;

        v0 = i >> 5;
        if (i < 0) {
            v0 = (i + 0x1F) >> 5;
        }
        v0 = (v0 << 5) + v1;

        {
            u8 *dest = base + (v0 << 2);
            u8 val = ((i & -0xC0) == 0) ? 0x00 : 0x80;

            dest[0] = val;
            dest[1] = val;
            dest[2] = val;
            dest[3] = val;
        }
    }

    *(u32 *)(base + 0x478) = gs_vram_alloc(&D_001F0260, 4);

    sceGsSetDefLoadImage(stack_buf, *(s16 *)(base + 0x478), 1, 0, 0, 0, 0x10, 0x10);
    FlushCache(0);
    sceGsExecLoadImage(stack_buf, base);
    sceGsSyncPath(0);

    *(f32 *)(base + 0x4FC) = 1.0f;
    *(f32 *)(base + 0x50C) = 1.3f;
    *(s32 *)(base + 0x510) = 1;
}
