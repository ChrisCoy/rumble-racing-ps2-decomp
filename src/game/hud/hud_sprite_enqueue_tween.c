/* @orig func_001D6600 0x001D6600 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 hud_sprite_tween_count(void *obj); /* naked thunk (unprototyped) reads $a0 */
extern void hud_tween_ring_pop(void *ptr); /* func_001D5A50 */
extern void *hud_tween_ring_push(void *ptr); /* func_001D5A80 */
extern void *util_mem_copy(void *dst, const void *src, u32 size); /* func_00120330 */

/*
 * func_001D6600
 *
 * Checks state via func_001D7650; if 0x14, invokes func_001D5A50 on obj->sub_60.
 * Retrieves destination buffer pointer using func_001D5A80, copies 0xb0 bytes from
 * src to dst via func_00120330 (memcpy-like), clears fields at 0xd0 and 0xcc,
 * and performs scaled delta calculations (including VU0 / vector operations at offset 0xb0).
 */
void hud_sprite_enqueue_tween(u8 *obj, u8 *src) {
    u8 *dst;
    f32 inv_scale;

    if (hud_sprite_tween_count(obj) == 0x14) {
        hud_tween_ring_pop(obj + 0x60);
    }

    dst = (u8 *)hud_tween_ring_push(obj + 0x60);
    util_mem_copy(dst, src, 0xb0);

    *(u32 *)(dst + 0xd0) = 0;
    *(u32 *)(dst + 0xcc) = 0;

    inv_scale = 1.0f / *(f32 *)(src + 0x9c);

    *(f32 *)(dst + 0xc8) = (*(f32 *)(src + 0x98) - *(f32 *)(src + 0x94)) * inv_scale;
    *(f32 *)(dst + 0xc0) = (*(f32 *)(src + 0x88) - *(f32 *)(src + 0x80)) * inv_scale;
    *(f32 *)(dst + 0xc4) = (*(f32 *)(src + 0x8c) - *(f32 *)(src + 0x84)) * inv_scale;

    /*
     * VU0 vector operations:
     * Loads 16-byte vectors from src + 0x70 and src + 0x60, subtracts them,
     * scales by inv_scale (broadcasted), and stores the result into dst + 0xb0.
     */
    {
        const f32 *v70 = (const f32 *)(src + 0x70);
        const f32 *v60 = (const f32 *)(src + 0x60);
        f32 *vb0 = (f32 *)(dst + 0xb0);
        for (int k = 0; k < 4; k++) {
            vb0[k] = (v70[k] - v60[k]) * inv_scale;
        }
    }
}
