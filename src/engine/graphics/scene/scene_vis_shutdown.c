/* @orig func_0016F190 0x0016F190 */
#include "ps2types.h"

typedef struct SceneVisSlot {
    u8  _pad_00[0x7f0];
    s32 state; /* 0x7f0: -1 = inactive */
} SceneVisSlot;

typedef struct SceneVisRenderState {
    u8  _pad_00[0x580];
    s32 active_count; /* 0x580: active visibility slot counter */
} SceneVisRenderState;

typedef struct SceneVisCtx {
    u8            _pad_00[0x7d8];
    SceneVisSlot *slots[13]; /* 0x7d8..0x808: 13 allocated visibility slots */
} SceneVisCtx;

extern SceneVisRenderState *g_render_state;

/* Releases all 13 visibility slots owned by ctx and decrements the global active count. */
void scene_vis_shutdown(SceneVisCtx *ctx) {
    s32 i;
    SceneVisSlot **slot_ptr = &ctx->slots[0];

    for (i = 0; i < 2; i++) {
        slot_ptr[0]->state = -1;
        g_render_state->active_count--;

        slot_ptr[1]->state = -1;
        g_render_state->active_count--;

        slot_ptr[2]->state = -1;
        g_render_state->active_count--;

        slot_ptr[3]->state = -1;
        g_render_state->active_count--;

        slot_ptr[4]->state = -1;
        g_render_state->active_count--;

        slot_ptr[5]->state = -1;
        g_render_state->active_count--;

        slot_ptr += 6;
    }

    ctx->slots[12]->state = -1;
    g_render_state->active_count--;
}
