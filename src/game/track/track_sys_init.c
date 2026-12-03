/* @orig func_001600E0 0x001600E0 */
#include "ps2types.h"

extern u32 D_001F1EB4; /* track world pointer */
extern u32 D_001F1EBC; /* track 'Trck' data pointer */
extern u32 D_001F1F10; /* track wall vertex table */
extern u32 D_001F1F00; /* track collision sub-table */
extern u32 D_001F1EB8; /* track environment animation phase */
extern u32 D_001F1CD4; /* track sky/env handle */
extern void track_alloc_render_items(void);
extern void track_set_lod_scale(f32 val);
extern void track_env_set_speed(f32 val);

/* Resets all track world pointers and environment animation state on mode init. */
void track_sys_init(void) {
    D_001F1EB4 = 0;
    D_001F1EBC = 0;
    D_001F1F10 = 0;
    D_001F1F00 = 0;
    D_001F1EB8 = 0;
    track_alloc_render_items();
    D_001F1CD4 = 0;
    track_set_lod_scale(0.0f);
    track_env_set_speed(0.0f);
}
