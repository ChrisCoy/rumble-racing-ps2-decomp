/* @orig func_001CEE10 0x001CEE10 */
#include "ps2types.h"

/*
 * Structure representation for the state initialized at -0x3bf0($gp).
 * The original code reloads the pointer repeatedly (or volatile access)
 * and sets bounding / clipping / scaling values:
 *   0x140 - 0x14c: 10000000.0f (0x4b189680)
 *   0x150 - 0x15c: -10000000.0f (0xcb189680)
 *   0x160:         0.5f (0x3f000000)
 *   0x164:         0.0f (0)
 *   0x168 - 0x16c: 0.5f (0x3f000000)
 *   0x170:         0x70000000
 *   0x178:         0
 */

struct State_001CEE10 {
    u8 pad_000[0x140];
    f32 max_bounds[4];      /* 0x140 .. 0x14c */
    f32 min_bounds[4];      /* 0x150 .. 0x15c */
    f32 scale_x;            /* 0x160 */
    f32 offset_y;           /* 0x164 */
    f32 scale_z;            /* 0x168 */
    f32 scale_w;            /* 0x16c */
    u32 flags;              /* 0x170 */
    u32 pad_174;            /* 0x174 */
    u32 status;             /* 0x178 */
};

extern struct State_001CEE10 *volatile D_FFFFC410;

/*
 * func_001CEE10:
 * Initializes clipping limits, viewport/projection bounds, and flags.
 */
void shadow_sys_init(void)
{
    D_FFFFC410->flags = 0x70000000;

    D_FFFFC410->max_bounds[0] = 10000000.0f;
    D_FFFFC410->max_bounds[1] = 10000000.0f;
    D_FFFFC410->max_bounds[2] = 10000000.0f;
    D_FFFFC410->max_bounds[3] = 10000000.0f;

    D_FFFFC410->min_bounds[0] = -10000000.0f;
    D_FFFFC410->min_bounds[1] = -10000000.0f;
    D_FFFFC410->min_bounds[2] = -10000000.0f;
    D_FFFFC410->min_bounds[3] = -10000000.0f;

    D_FFFFC410->scale_x = 0.5f;
    D_FFFFC410->offset_y = 0.0f;
    D_FFFFC410->scale_z = 0.5f;
    D_FFFFC410->scale_w = 0.5f;

    D_FFFFC410->status = 0;
}
