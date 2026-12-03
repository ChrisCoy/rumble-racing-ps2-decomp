#include "ps2types.h"

extern void engine_init(void);     /* func_00121490 */
extern void game_main_loop(void);  /* func_00168090 */
extern void engine_shutdown(void); /* func_001215B0 */

/* Top-level C entry point (called from CRT0 _start): init, main loop, shutdown. */
s32 game_main(u32 argc, u32 argv)
{
    engine_init();
    game_main_loop();
    engine_shutdown();
    return 0;
}
