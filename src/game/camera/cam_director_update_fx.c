/* @orig func_0015D200 0x0015D200 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void cam_director_render_screen_fx(f32 param_1, f32 param_2, s32 param_3, s32 param_4); /* func_001BAB50 */

/*
 * External global variables (GP-relative offsets)
 * gp + 0x4d8 = 0x001F1BC8
 * gp + 0x51c = 0x001F1C0C
 * gp + 0x4f0 = 0x001F1BE0
 * gp + 0x57c = 0x001F1C6C
 * gp + 0x550 = 0x001F1C40
 * gp + 0x5b4 = 0x001F1CA4
 * gp - 0x236c = 0x001EF384
 */
extern s32 D_001F1BC8[];
extern s32 D_001F1C0C[];
extern uintptr_t D_001F1BE0[][12];
extern s32 D_001F1C6C[];
extern uintptr_t D_001F1C40[][12];
extern uintptr_t D_001F1CA4[];
extern u32 D_001EF384;

typedef struct VehicleObj {
    u8 pad0[0x14];
    f32 val14;          /* offset 0x14 */
    u8 pad18[4];
    f32 val1c;          /* offset 0x1c */
    u8 pad20[0x20];
    s32 index;          /* offset 0x40 */
} VehicleObj;

typedef struct EntityObj {
    u8 pad0[0x1c];
    u32 flags;          /* offset 0x1c */
    u8 pad20[0xa18];
    f32 factor;         /* offset 0xa38 */
} EntityObj;

/*
 * func_0015D200
 *
 * Updates and clamps floating-point values for a vehicle/entity based on flags
 * and triggers a callback if either value is non-zero.
 */
void cam_director_update_fx(s32 index)
{
    VehicleObj *veh;
    f32 val1;
    f32 val2;
    EntityObj *ent;

    if (D_001F1BC8[index] != 0) {
        s32 idx = D_001F1C0C[index * 12];
        veh = (VehicleObj *)D_001F1BE0[index][idx];
    } else {
        s32 idx = D_001F1C6C[index * 12];
        veh = (VehicleObj *)D_001F1C40[index][idx];
    }

    val1 = veh->val14;
    val2 = veh->val1c;

    ent = (EntityObj *)D_001F1CA4[veh->index * 5];
    if (ent != NULL && (ent->flags & 0x01000000) != 0) {
        f32 factor = ent->factor;

        if (factor > 0.0f) {
            val1 += factor * 0.16875f;
            val2 += factor * 0.009000001f;
        }

        if (val1 < 0.0f) {
            val1 = 0.0f;
        } else if (val1 > 0.4f) {
            val1 = 0.4f;
        }

        if (val2 < 0.0f) {
            val2 = 0.0f;
        } else if (val2 > 0.035f) {
            val2 = 0.035f;
        }
    }

    if (val1 != 0.0f || val2 != 0.0f) {
        cam_director_render_screen_fx(val1, val2, D_001EF384 & 1, 1);
    }
}
