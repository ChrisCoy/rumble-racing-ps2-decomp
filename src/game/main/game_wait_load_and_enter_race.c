/* @orig func_00165B50 0x00165B50 */
#include "ps2types.h"

extern void gs_wait_vsync(void); /* func_00122810 */
extern void pad_poll_all(void); /* func_00123090 */
extern s32 stream_slot_is_ready(void); /* func_00123510 */
extern s32 stream_get_load_progress(void); /* func_00123DC0 */
extern void res_dispatch_chunks(void); /* func_00124A00 */
extern void gs_ot_reset_frame(void); /* func_0012C160 */
extern void gs_ot_kick(void); /* func_0012C370 */
extern void RR_GsSyncPathZero(void); /* func_0012C460 */
extern void render_reset_cursor(void); /* func_0012DF20 */
extern void fx_track_emitters_init_all(void); /* func_0012F4C0 */
extern void fx_bind_default_tex_bank(void); /* func_00134C10 */
extern s32 race_voice_step_queue(void); /* func_00164C20 */
extern void prim_reset_buffer(void); /* func_0016FD40 */
extern void frontend_draw_load_progress(s32 a0); /* func_00183200 */
extern void audio_set_pause(s32 a0); /* func_001ABF60 */
extern s32 audio_iop_is_idle(void); /* func_001B67F0 */
extern void gfx_plate_bind_base_tex(void); /* func_001CC120 */
extern void gfx_screen_fade_loop(s32 a0, s32 a1); /* func_001CC950 */
extern void gfx_enter_race_display(void); /* func_001CCE90 */

/* Main loop waiting for scene/state transition before finalizing audio and render subsystems. */
void game_wait_load_and_enter_race(void) {
    gs_wait_vsync();
    while ((GP8(0xaf4) == 2 && race_voice_step_queue() != 0) ||
           GP8(0xaf4) != 4 ||
           audio_iop_is_idle() == 0) {
        RR_GsSyncPathZero();
        gs_ot_reset_frame();
        render_reset_cursor();
        prim_reset_buffer();
        pad_poll_all();
        res_dispatch_chunks();
        frontend_draw_load_progress(stream_get_load_progress());
        gs_wait_vsync();
        gs_ot_kick();
    }
    while (stream_slot_is_ready() == 0) {
        pad_poll_all();
    }
    gfx_screen_fade_loop(0, 1);
    gfx_enter_race_display();
    audio_set_pause(1);
    *(u32 *)(GP32(0xad0) + 0x30) = 1;
    GP32(0xbc8) = 0;
    GP32(0xbd0) = 0;
    fx_bind_default_tex_bank();
    fx_track_emitters_init_all();
    gfx_plate_bind_base_tex();
}
