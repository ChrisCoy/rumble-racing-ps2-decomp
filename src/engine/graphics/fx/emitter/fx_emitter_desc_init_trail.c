/* @orig func_0012FD80 0x0012FD80 */
#include "ps2types.h"

/*
 * func_0012FD80 initializes and populates a 0x84-byte (or larger) structure
 * describing an entity, projectile, or particle effect, computing initial
 * spatial/trajectory parameters from the inputs, and calls func_001300D0.
 */

extern u8 D_00000ACE;
extern void fx_emitter_load_preset(void *obj, u32 arg1);

void fx_emitter_desc_init_trail(void *obj, const f32 *params, u32 a2, u32 a3, u32 t0, f32 f12, f32 f13)
{
    u32 *p = (u32 *)obj;
    f32 p1;

    p[0] = 0;
    p[1] = 0;

    if (D_00000ACE != 0) {
        p[2] = 0x00080000;
    } else {
        p[2] = 0x00080400;
    }

    p[3] = 0x1E;
    p[4] = 0x3C87FCB9;
    p[5] = 0xFFFFFFFF;

    p1 = params[1];
    ((f32 *)p)[10] = p1 / 2.0f;
    ((f32 *)p)[11] = p1;
    p[12] = 0;
    ((f32 *)p)[13] = 0.0625f + (((f32 *)p)[11] * ((f32 *)p)[4]);
    p[14] = 0;
    p[15] = 0x3D490FDB;

    ((f32 *)p)[7] = f12;
    ((f32 *)p)[8] = f13;
    p[9] = 0;
    p[16] = 0;

    p[28] = a2;
    p[29] = a3;
    p[30] = t0;
    p[31] = 0;

    p[6] = 1;
    p[32] = 0;

    fx_emitter_load_preset(obj, *((u32 *)params + 2));

    p[20] = 0x3F200000;
}
