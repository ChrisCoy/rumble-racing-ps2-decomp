/* @orig func_0017E510 0x0017E510 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void ai_path_update_state(void *obj, s32 delta_time); /* func_0017D810 */
extern void ai_vehicle_update_pose(void *obj); /* func_0017C120 */
extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal); /* func_00162670 */

/*
 * Structure representation for 16-byte aligned vector/matrix data
 */
typedef struct Vector4 {
    f32 x, y, z, w;
} Vector4;

typedef struct Matrix4x4 {
    Vector4 row[4];
} Matrix4x4;

/*
 * func_0017E510
 *
 * Updates object state, performing angle wrapping, matrix transforms / copies,
 * and callback invocation when a timer expires.
 */
void actor_traffic_update(u32 unused, u8 *obj, s32 delta_time)
{
    ai_path_update_state(obj, delta_time);

    if (((*(u32 *)(obj + 0x154) >> 30) & 3) == 1) {
        *(f32 *)(obj + 0x128) -= 4096.0f;
    }

    if ((*(u32 *)(obj + 0x154) & 0x800) != 0) {
        f32 rate = *(f32 *)(obj + 0x138);
        if (rate != 0.0f) {
            f32 angle = *(f32 *)(obj + 0x168) + (f32)delta_time * rate * 6.2831855f;
            *(f32 *)(obj + 0x168) = angle;
            if (angle > 3.1415927f) {
                *(f32 *)(obj + 0x168) = angle - 6.2831855f;
            }
            if (*(f32 *)(obj + 0x168) < -3.1415927f) {
                *(f32 *)(obj + 0x168) += 6.2831855f;
            }
        }
    }

    ai_vehicle_update_pose(obj);

    u8 *sub_obj = *(u8 **)(obj + 0xA8);
    if (sub_obj != NULL) {
        u8 *target = *(u8 **)(sub_obj + 0xC);
        Matrix4x4 *src_mat = (Matrix4x4 *)(obj + 0x10);
        Matrix4x4 *dst_mat = (Matrix4x4 *)(target + 0xA0);

        *dst_mat = *src_mat;

        f32 timer = *(f32 *)(obj + 0x1B4) - (f32)delta_time / 1200.0f;
        *(f32 *)(obj + 0x1B4) = timer;
        if (timer < 0.0f) {
            *(u32 *)(obj + 0x1B4) = 0;
            void (*cb)(void *) = *(void (**)(void *))(sub_obj + 4);
            cb(sub_obj);
            *(u8 **)(obj + 0xA8) = NULL;
        }
    } else {
        if ((*(u32 *)(obj + 0xD4) & 0x22) != 0x22) {
            track_query_ground((u16 **)(obj + 0xB4), (f32 *)(obj + 0x40), NULL);
            if (*(u32 *)(obj + 0xB4) == 0) {
                *(u32 *)(obj + 0xB4) = *(u32 *)(obj + 0x1B8);
            }
        }

        /*
         * COP2 / VU0 micro-operations:
         * Matrix * vector transform where:
         * rows at obj+0x10, 0x20, 0x30, 0x40 multiply and add vector at (*(obj+0x80) + 0x50),
         * result stored to obj+0x50.
         */
        Vector4 *m0 = (Vector4 *)(obj + 0x10);
        Vector4 *m1 = (Vector4 *)(obj + 0x20);
        Vector4 *m2 = (Vector4 *)(obj + 0x30);
        Vector4 *m3 = (Vector4 *)(obj + 0x40);
        Vector4 *v  = (Vector4 *)(*(u8 **)(obj + 0x80) + 0x50);
        Vector4 *out = (Vector4 *)(obj + 0x50);

        out->x = m0->x * v->x + m1->x * v->y + m2->x * v->z + m3->x * v->w;
        out->y = m0->y * v->x + m1->y * v->y + m2->y * v->z + m3->y * v->w;
        out->z = m0->z * v->x + m1->z * v->y + m2->z * v->z + m3->z * v->w;
        out->w = m0->w * v->x + m1->w * v->y + m2->w * v->z + m3->w * v->w;
    }

    if (*(u32 *)(obj + 0xB4) != 0) {
        *(u32 *)(obj + 0x1B8) = *(u32 *)(obj + 0xB4);
    }
}
