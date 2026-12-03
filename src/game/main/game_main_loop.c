#include "ps2types.h"

extern volatile u8 D_001F21B3;  /* restart-race flag */
extern volatile u8 D_001F21BE;  /* 1 = frontend menu mode, 0 = race mode */
extern u8 *D_001F21C0;          /* persistent game-mode state */
extern volatile u8 D_001F21E4;
extern u64 D_001F29B0;          /* next stream/track filename */
extern u32 D_001EB070;

extern void frontend_run_screen(void *on_enter, void *on_exit, u32 on_frame, u32 arg); /* func_001D0100 */
extern char *res_build_data_path(void); /* func_00189530 */
extern void game_mode_init(char *stream_name, s32 is_frontend); /* func_00165260 */
extern void game_wait_load_and_enter_race(void); /* func_00165B50 */
extern void frontend_init_screens(void); /* func_00184A60 */
extern void game_run_frontend_mode(void); /* func_00167580 */
extern void game_mode_shutdown(s32 is_frontend);                /* func_00165780 */
extern void cam_director_reset(void);                           /* func_0015DF00 */
extern void game_run_race_mode(void); /* func_001670A0 */

/*
 * Top-level game loop: runs the intro/boot screen, then alternates between
 * frontend menu mode (D_001F21BE != 0) and race mode (D_001F21BE == 0,
 * repeating while D_001F21B3 != 0 for race restarts).
 */
void game_main_loop(void)
{
    frontend_run_screen((void *)0x00167730, (void *)0x00167860, 0x00167C20u, 0u);
    for (;;) {
        if (D_001F21BE != 0u) {
            game_mode_init(res_build_data_path(), 1);
            game_wait_load_and_enter_race();
            frontend_init_screens();
            game_run_frontend_mode();
            game_mode_shutdown(1);
            D_001F21BE = 0u;
        } else {
            do {
                game_mode_init(res_build_data_path(), 0);
                game_wait_load_and_enter_race();
                cam_director_reset();
                game_run_race_mode();
                game_mode_shutdown(0);
            } while (D_001F21B3 != 0u);
            *(u32 *)(D_001F21C0 + 0x2c) = 0u;
            D_001F29B0 = *(const u64 *)0x001E83E0u;
            D_001F21BE = 1u;
        }
        D_001EB070 = (u32)D_001F21E4;
    }
}
