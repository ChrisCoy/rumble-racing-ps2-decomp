#include "ps2types.h"

extern void *D_001F21C0;
extern void *D_001F21CC;
extern void *D_001F21C8;
extern void *D_001F21C4;

extern void heap_sys_free(void *ptr);         /* func_001202D0 */
extern void gs_display_shutdown(void);        /* func_00122750 */
extern void memcard_shutdown(void); /* func_001C3010 */
extern void pad_shutdown(void);               /* func_00122960 */
extern void audio_shutdown(void);             /* func_001AB5C0 */
extern void iop_sif_exit(void);               /* func_001A78C0 */
extern void heap_release_arena(void);         /* func_00120C30 */
extern void math_free_trig_tables(void);      /* func_00164170 */

/* Shuts down all core engine subsystems initialized by engine_init(). */
void engine_shutdown(void)
{
    heap_sys_free(D_001F21C0);
    heap_sys_free(D_001F21CC);
    heap_sys_free(D_001F21C8);
    heap_sys_free(D_001F21C4);

    gs_display_shutdown();
    memcard_shutdown();
    pad_shutdown();
    audio_shutdown();
    iop_sif_exit();
    heap_release_arena();
    math_free_trig_tables();
}
