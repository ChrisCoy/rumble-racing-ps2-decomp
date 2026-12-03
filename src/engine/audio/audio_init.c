/* @orig func_001AB4A0 0x001AB4A0 */
#include "ps2types.h"

/*
 * func_001AB4A0
 *
 * Subsystem initialization routine. Checks an initialization flag (D_001F31BC),
 * initializes multiple audio/driver/system subsystems, clears state buffers,
 * loads resources, and sets the initialization flag to 1 upon success,
 * or calls cleanup (func_001AB5C0) if loading fails.
 */

extern s32 D_001F31BC;
extern u32 D_001F369C;
extern u8 D_001F36C0[];
extern u32 D_001F36D4;
extern u32 D_001F36D0;
extern u32 D_001F3618;
extern s32 D_001F31D4;
extern u32 D_001F36D8;
extern u8 D_001F36C4;
extern u8 D_001F36C6;
extern u8 D_001F36C9;
extern u8 D_001F36CB;
extern u32 D_001F31C0;
extern u8 D_001E8DD8[];
extern void audio_iop_sif_handler(void *item); /* func_001ABD80 */

extern void audio_cmd_buf_clear(s32 index); /* func_001AB440 */
extern void audio_engine_slots_reset(void); /* func_001ACB90 */
extern void *util_mem_set(void *dst, s32 val, u32 size); /* func_001209B0 */
extern void audio_set_output_mode(s32 arg0); /* func_001AC3C0 */
extern void audio_set_ch1_volume(s32 arg0); /* func_001AC4C0 */
extern void audio_set_ch2_volume(s32 arg0); /* func_001AC510 */
extern void audio_set_ch3_volume(s32 arg0); /* func_001AC570 */
extern void audio_set_ch4_volume(s32 arg0); /* func_001AC5C0 */
extern void audio_set_ch5_volume(s32 arg0); /* func_001AC620 */
extern void audio_3d_pool_init(void); /* func_001AD870 */
extern s32 iop_load_module(void *arg0); /* func_001A78D0 */
extern s32 audio_iop_init(s32 arg0, void *arg1); /* func_001B6100 */
extern void audio_submit_cmd_buffer(void); /* func_001ABA00 */
extern s32 audio_poll_iop_reply(void); /* func_001AB860 */
extern void audio_shutdown(void); /* func_001AB5C0 */

void audio_init(void) {
    if (D_001F31BC == 0) {
        audio_engine_slots_reset();

        *(u8 *)&D_001F369C = 0;
        util_mem_set(D_001F36C0, 0, 0x10);

        D_001F36D4 = 0;
        D_001F36D0 = 0;
        D_001F3618 = (u32)-1;

        audio_cmd_buf_clear(D_001F31D4);

        D_001F36D8 = 1;
        audio_set_output_mode(1);
        audio_set_ch1_volume(0x4B);
        audio_set_ch2_volume(0x38);
        audio_set_ch3_volume(0x40);
        audio_set_ch4_volume(0x4B);
        audio_set_ch5_volume(0x40);

        D_001F36C4 = 0;
        D_001F36C6 = 0;
        D_001F36C9 = 0;
        D_001F36CB = 0;
        D_001F36C0[0] = 0;

        D_001F31C0 = 0;
        audio_3d_pool_init();

        if (iop_load_module(D_001E8DD8) >= 0) {
            if (audio_iop_init(0x2800, (void *)audio_iop_sif_handler) >= 0) {
                audio_submit_cmd_buffer();
                do {
                } while (audio_poll_iop_reply() == 0);
                D_001F31BC = 1;
            }
        }

        if (D_001F31BC == 0) {
            audio_shutdown();
        }
    }
}
