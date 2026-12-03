/* @orig func_00167580 0x00167580 */
#include "ps2types.h"

/*
 * Structure referenced via DAT_001ed950 (-0x3da0($gp)).
 * Contains DMA/render control flags, addresses, and buffers.
 */
struct RenderContext {
    u32 unk_00;
    u32 unk_04;
    u32 unk_08;
    u8 pad_0c[4];
    u8 unk_10;
    u8 pad_11[3];
    u32 unk_14;
    u32 unk_18;
    u8 unk_1c;
    u8 dma_pending; /* 0x1d */
};

extern u64 D_001F20A8;
extern u64 D_001F20A0;
extern u8 D_001F21E4;
extern struct RenderContext *D_001ED950;

extern void gs_wait_vsync(void);
extern u64 timer_elapsed(u32);
extern void gs_ot_select_layer(u32);
extern void gs_ot_set_sort_type(u32);
extern void race_wait_frame_budget(void);
extern void gfx_begin_frame(void);
extern void gfx_begin_viewport_pass(void);
extern void race_update_timing_and_pause(void);
extern void frontend_update_frame(void);
extern void audio_update(void);
extern void RR_GsSyncPathZero(void);
extern void gs_swap_buffers(void);

#define HW_DMAC_STAT (*(volatile u32 *)0x1000E010)

/*
 * Main display / game loop processing stage 4.
 * Initializes sound/graphics subsystems, loops while game state is 4
 * waiting for DMA channel completion and executing per-frame updates,
 * then cleans up on exit.
 */
void game_run_frontend_mode(void)
{
    struct RenderContext *ctx;

    gs_wait_vsync();
    D_001F20A8 = timer_elapsed(0);
    D_001F20A0 = timer_elapsed(1);
    gs_ot_select_layer(0);
    gs_ot_set_sort_type(1);
    gs_ot_select_layer(1);
    gs_ot_set_sort_type(4);
    race_wait_frame_budget();

    while (D_001F21E4 == 4) {
        gfx_begin_frame();
        gfx_begin_viewport_pass();

        ctx = D_001ED950;
        ctx->unk_10 = 0;
        ctx->unk_1c = 1;
        ctx->unk_14 = 0;
        ctx->unk_18 = 0;

        if (ctx->dma_pending != 0) {
            while ((HW_DMAC_STAT & 0x100) == 0) {
            }
            ctx->dma_pending = 0;
        }

        ctx->unk_00 = 0;
        ctx->unk_04 = 0x70000000;
        ctx->unk_08 = ctx->unk_04;

        race_update_timing_and_pause();
        frontend_update_frame();
        audio_update();

        ctx = D_001ED950;
        if (ctx->dma_pending != 0) {
            while ((HW_DMAC_STAT & 0x100) == 0) {
            }
            ctx->dma_pending = 0;
        }
    }

    gfx_begin_frame();
    RR_GsSyncPathZero();
    gs_swap_buffers();
}
