/* @orig func_00144920 0x00144920 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void fx_emitter_desc_init_tire(void *a0, u32 a1, void *a2, void *a3, void *t0, f32 f12, f32 f13);
extern void phys_get_box_corner(void *a0, u32 a1, void *a2);
extern u32 fx_obj_spawn(void *a0);
extern void fx_emitter_desc_init_trail(void *obj, const f32 *params, u32 a2, u32 a3, u32 t0, f32 f12, f32 f13);

#define SIN_TAB   ((const f32 *)GP32(0x954))
#define TYPE_TAB  ((const u8 *)(ps2_gp + 0xA82))       /* 8-byte records */

/*
 * func_00144920: builds two effect emitters for an object (parameter block at sp+0x40, filled by
 * func_0012FC90 / func_0012FD80, spawned with func_00134230) and stores them plus a direction vector
 * (from the sine table at *(gp+0x954)) and a position (func_001532A0 writes it at block+0x60) into out.
 */
void car_fx_spawn_body_pair(u8 *obj, f32 *ang, u32 *out)
{
    u8 blk[0x110] __attribute__((aligned(16)));      /* sp+0x40 .. sp+0x150 */
    const f32 *sin_tab;
    for (s32 zi = 0; zi < (s32)sizeof(blk); zi++) blk[zi] = 0;

    fx_emitter_desc_init_tire(blk, *(void **)(obj + 0x9D0), (s32)(*(u8 **)(obj + 0x14) + 0x140),
                  (s32)(*(u8 **)(obj + 0xC) + 0x60), (s32)(*(u8 **)(obj + 0xC) + 0x80), ang[1], ang[2]);
    *(u32 *)(blk + 0x7C) = *(u32 *)(*(u8 **)(obj + 0x10) + 0xC);
    phys_get_box_corner(*(u8 **)(obj + 0x14) + 0x140, *(s32 *)ang, blk + 0x60);

    if (TYPE_TAB[(*(u8 **)(obj + 0xA08))[0x137] * 8] == 0x1F) {
        *(f32 *)(blk + 0xA0) = 2.0f * **(f32 **)(obj + 0x9D0);
    } else {
        *(f32 *)(blk + 0xA0) = 4.0f * **(f32 **)(obj + 0x9D0);
    }
    out[0] = (u32)fx_obj_spawn(blk);

    fx_emitter_desc_init_trail(blk, *(const f32 **)(obj + 0x9D0), (u32)(*(u8 **)(obj + 0x14) + 0x140), 0, 0, ang[1], ang[2]);
    *(u32 *)(blk + 0x7C) = *(u32 *)(*(u8 **)(obj + 0x10) + 0xC);
    out[1] = (u32)fx_obj_spawn(blk);
    out[2] = 0;

    if (ang[2] == 0.0f) {
        ((f32 *)out)[9] = 1.0f;
        out[10] = 0;
        out[8] = 0;
    } else {
        s32 iz = (s32)(2607.5945f * ang[2]);
        f32 sz, cz;
        sin_tab = SIN_TAB;
        sz = sin_tab[iz & 0x3FFF];
        cz = sin_tab[(iz + 0x1000) & 0x3FFF];
        if (ang[1] == 0.0f) {
            out[8] = 0;
            ((f32 *)out)[9] = cz;
            ((f32 *)out)[10] = sz;
        } else {
            s32 iy = (s32)(2607.5945f * ang[1]);
            f32 sy = sin_tab[iy & 0x3FFF];
            f32 cy = sin_tab[(iy + 0x1000) & 0x3FFF];
            ((f32 *)out)[9] = cz;
            ((f32 *)out)[8] = sz * sy;
            ((f32 *)out)[10] = sz * cy;
        }
    }
    out[11] = 0;
    out[4] = ((u32 *)(blk + 0x60))[0];
    out[5] = ((u32 *)(blk + 0x60))[1];
    out[6] = ((u32 *)(blk + 0x60))[2];
    out[7] = ((u32 *)(blk + 0x60))[3];
    out[3] = *(u32 *)ang;
}
