/* @orig func_001CD740 0x001CD740 */
#include "ps2types.h"

extern void fx_particle_update_system(f32 param_2, void *param_1); /* func_00172A30 */

struct SubItem {
    void *obj;        /* 0x00 (+0x20 in Manager) */
    f32 angle_y;      /* 0x04 (+0x24) */
    f32 angle_x;      /* 0x08 (+0x28) */
    f32 vel_y;        /* 0x0c (+0x2c) */
    f32 vel_x;        /* 0x10 (+0x30) */
    f32 height;       /* 0x14 (+0x34) */
    f32 height_vel;   /* 0x18 (+0x38) */
    u8 pad_1c[0x4];
};

struct Manager {
    u8 pad_00[0x4];
    u32 flags;        /* 0x04 */
    u8 pad_08[0x4];
    f32 scale_x;      /* 0x0c */
    f32 scale_y;      /* 0x10 */
    f32 scale_z;      /* 0x14 */
    f32 min_height;   /* 0x18 */
    f32 max_height;   /* 0x1c */
    struct SubItem items[3]; /* 0x20 */
    s32 count;        /* 0x80 */
};

_Static_assert(sizeof(struct SubItem) == 0x20, "SubItem size");
_Static_assert(__builtin_offsetof(struct Manager, items) == 0x20, "items");
_Static_assert(__builtin_offsetof(struct Manager, count) == 0x80, "count");

struct ObjState {
    u8 pad_00[0x90];
    f32 dir_x;        /* 0x90 */
    f32 dir_y;        /* 0x94 */
    f32 dir_z;        /* 0x98 */
    f32 w;            /* 0x9c */
};

void fx_orbit_update(f32 param_1, struct Manager *mgr) {
    s32 i;
    f32 *lut = (f32 *)GP32(0x954);

    for (i = 0; i < mgr->count; i++) {
        struct SubItem *item = &mgr->items[i];
        struct ObjState *obj = (struct ObjState *)item->obj;

        if (obj == NULL) {
            continue;
        }

        item->angle_y += item->vel_y;
        item->angle_x += item->vel_x;
        item->height += item->height_vel;

        if (item->height_vel > 0.0f) {
            if (item->height > mgr->max_height) {
                item->height_vel = -item->height_vel;
            }
        } else if (item->height_vel < 0.0f) {
            if (item->height < mgr->min_height) {
                item->height_vel = -item->height_vel;
            }
        }

        if (item->angle_x == 0.0f) {
            obj->dir_x = 0.0f;
            obj->dir_y = 1.0f;
            obj->dir_z = 0.0f;
        } else {
            s32 idx_x = (s32)(2607.5945f * item->angle_x);
            f32 sin_x = lut[idx_x & 0x3FFF];
            f32 cos_x = lut[(idx_x + 0x1000) & 0x3FFF];

            if (item->angle_y == 0.0f) {
                obj->dir_x = 0.0f;
                obj->dir_y = cos_x;
                obj->dir_z = sin_x;
            } else {
                s32 idx_y = (s32)(2607.5945f * item->angle_y);
                f32 sin_y = lut[idx_y & 0x3FFF];
                f32 cos_y = lut[(idx_y + 0x1000) & 0x3FFF];

                obj->dir_y = cos_x;
                obj->dir_x = sin_x * sin_y;
                obj->dir_z = sin_x * cos_y;
            }
        }
        obj->w = 0.0f;

        if ((mgr->flags & 2) == 0) {
            if (obj->dir_y < 0.0f) {
                obj->dir_y = -obj->dir_y;
            }
        }

        obj->dir_x *= mgr->scale_x;
        obj->dir_y *= mgr->scale_y;
        obj->dir_z = obj->dir_z * mgr->scale_z + item->height;
        obj->w = 1.0f;

        fx_particle_update_system(param_1, item->obj);
    }
}
