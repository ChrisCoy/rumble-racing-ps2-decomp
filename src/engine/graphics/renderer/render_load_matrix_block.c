/* @orig func_0012DDA0 0x0012DDA0 */
#include "ps2types.h"
#include "engine/graphics/render.h"

extern RenderState *g_render_state; /* D_001E9BA0 */

/**
 * render_load_matrix_block - copy a 12-vector block out of a caller's object into the renderer and mark it for upload.
 * The source is read at +0x4F0..+0x540 and +0x550..+0x5A0 (two groups of six vectors, interleaved: 4F0, 550, 500, 560, ...),
 * the destination is RenderState.matrix_block[0..11] (uploaded to VU1 address 0x0C by render_flush_dirty_state, which is what
 * RS_DIRTY_MATRIX_BLOCK asks for). 12 callers (160E40, 16E1B0, 1718F0, 1733A0, ...).
 * @orig func_0012DDA0
 */
void render_load_matrix_block(const u8 *src) {
    RenderState *rs = g_render_state;
    static const u16 src_offsets[12] = {
        0x4f0, 0x550, 0x500, 0x560,
        0x510, 0x570, 0x520, 0x580,
        0x530, 0x590, 0x540, 0x5a0
    };
    s32 i;
    for (i = 0; i < 12; i++) {
        const u32 *s = (const u32 *)(src + src_offsets[i]);
        u32 *d = (u32 *)((u8 *)rs + __builtin_offsetof(RenderState, matrix_block) + i * 0x10);
        d[0] = s[0];
        d[1] = s[1];
        d[2] = s[2];
        d[3] = s[3];
    }
    rs->dirty |= RS_DIRTY_MATRIX_BLOCK;
}
