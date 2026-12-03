/* @orig func_0016BA20 0x0016BA20 */
#include "ps2types.h"

extern f32 camera_depth_of_point(void *obj, void *vec); /* func_00155B10 */

/* LOD manager: *( *(gp-0x6648) + 4 ) */
typedef struct LodManager {
    void *view;                 /* 0x000 */
    u8 pad004[0xCCC - 0x4];
    s32 count;                  /* 0xCCC */
    u32 pad0CD0;                /* 0xCD0 */
    u8 *objects[300];           /* 0xCD4 */
    u8 pad[0x1184 - 0xCD4 - 300 * 4];
    f32 dist0;                  /* 0x1184 */
    f32 dist1;                  /* 0x1188 */
    f32 dist2;                  /* 0x118C */
    f32 fadeScale;              /* 0x1190 */
} LodManager;

/* Stack layout of the original (frame 0x40): f20 at sp+0 (word), s0 at 0x10, s1 at 0x20, ra at 0x30 (GCC saves it above
 * save[]). 00168580 later copies these never-initialised bytes to the draw packets (tree 00166480). */
register u64 r_s0 __asm__("$16");
register u64 r_s1 __asm__("$17");
register f32 r_f20 __asm__("$f20");

/*
 * func_0016BA20: pick the LOD level of a renderable object (from its distance to the view, when lodLevel < 0
 * and the object is LOD-enabled), store it at obj+0x88 and, if that LOD has geometry, queue the object in
 * the manager's draw list (max 300).
 */
void scene_queue_object(u8 *obj_arg, s32 lodLevel)
{
    volatile u64 save[6];

    *(volatile f32 *)&save[0] = r_f20;   /* swc1: the rest of the slot stays untouched */
    save[2] = r_s0;
    save[3] = 0;
    save[4] = r_s1;
    save[5] = 0;
    r_s1 = (u64)(s64)(s32)obj_arg;
    r_s0 = (u64)(s64)(s32)*(LodManager **)(GP32(-0x6648) + 4);
#define obj ((u8 *)(u32)r_s1)
#define mgr ((LodManager *)(u32)r_s0)

    if (mgr->count == 300)
        goto done;

    if ((*(u32 *)(obj + 0x78) & 4) == 0) {
        lodLevel = 0;
    } else if (lodLevel < 0) {
        f32 metric;
        r_f20 = *(f32 *)(obj + 0x80);
        metric = camera_depth_of_point(mgr->view, obj + 0x30);
        metric = r_f20 * metric;
        if (metric < mgr->dist1) {
            if (metric < mgr->dist0) {
                if (metric < 0.0f)
                    *(u32 *)(obj + 0x84) = 0;
                else
                    *(f32 *)(obj + 0x84) = metric * mgr->fadeScale;
                lodLevel = 0;
            } else {
                lodLevel = 1;
            }
        } else {
            lodLevel = (metric < mgr->dist2) ? 2 : 3;
        }
    }

    *(u8 *)(obj + 0x88) = (u8)lodLevel;
    if (*(s32 *)(*(u8 **)(obj + 0x70) + lodLevel * 4 + 0x10) != 0) {
        mgr->objects[mgr->count] = obj;
        mgr->count++;
    }

done:
    r_f20 = *(volatile f32 *)&save[0];
    r_s0 = save[2];
    r_s1 = save[4];
#undef obj
#undef mgr
}
