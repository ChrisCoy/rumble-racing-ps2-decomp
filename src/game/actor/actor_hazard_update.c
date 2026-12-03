/* @orig func_00181B90 0x00181B90 */
#include "ps2types.h"

extern s32 D_001F2134;
extern s32 D_001F2270;
extern void *D_001F2280[];

extern s16 actor_hazard_pick_next_node(void *nodeList, s16 index); /* func_00181980 */
extern void audio_cmd_set_listener_pos(void *pos, s32 flag); /* func_001AC2B0 */

void actor_hazard_update(void *obj_t1, s32 delta_a3) {
    u8 *obj = (u8 *)obj_t1;
    s32 i;
    f32 nodeDist0, nodeDist1;
    f32 speed, factor0, combinedSpeed;
    u8 *node0;
    u8 *node1;

    if (D_001F2134 > 6000) {
        *(s16 *)(obj + 0xc4) = -1;
    }

    if (*(s32 *)(obj + 0x100) >= 0) {
        *(s32 *)(obj + 0x100) -= delta_a3;
    }

    for (i = 0; i < D_001F2270; i++) {
        u8 *target = (u8 *)D_001F2280[i];
        if (target != NULL && target == *(u8 **)(obj + 0xf0)) {
            f32 dx = *(f32 *)(obj + 0x40) - *(f32 *)(target + 0x40);
            f32 dz = *(f32 *)(obj + 0x48) - *(f32 *)(target + 0x48);
            f32 dist = ps2_sqrtf(dx * dx + dz * dz);
            f32 ratio = ((dist / 0.0625f) * 10.0f) / 500.0f;
            f32 clampedRatio;
            f32 refVal, baseVal;
            u8 *targetEc = *(u8 **)(target + 0xec);

            if (ratio < 0.0f) {
                clampedRatio = 0.0f;
            } else if (ratio <= 10.0f) {
                clampedRatio = ratio;
            } else {
                clampedRatio = 10.0f;
            }

            baseVal = *(f32 *)(*(u8 **)(targetEc + 0x7c) + 0x30);
            if (baseVal <= 15.769588f) {
                if (baseVal < 3.754664f) {
                    refVal = 3.754664f;
                } else {
                    refVal = baseVal;
                }
            } else {
                refVal = 15.769588f;
            }

            *(f32 *)(targetEc + 0x9e4) = (*(f32 *)(obj + 0xf8) + clampedRatio) * 93.8666f * 0.0008f + 0.056319956f;

            if (*(f32 *)(targetEc + 0x9e4) <= refVal) {
                *(f32 *)(targetEc + 0x9e8) = (*(f32 *)(targetEc + 0x9e4) - 3.754664f) / (refVal - 3.754664f);
            } else {
                *(f32 *)(targetEc + 0x9e8) = (*(f32 *)(targetEc + 0x9e4) - refVal) / (15.769588f - refVal) + 1.0f;
            }

            if (dist > 312.5f) {
                *(s32 *)(obj + 0x100) = -1;
            }
        }
    }

    node0 = *(u8 **)(obj + 0xf4) + (*(s16 *)(obj + 0xfc) << 5);
    {
        f32 dz = *(f32 *)(obj + 0x48) - *(f32 *)(node0 + 0xc);
        f32 dx = *(f32 *)(obj + 0x40) - *(f32 *)(node0 + 4);
        nodeDist0 = ps2_sqrtf(dx * dx + dz * dz);
    }

    node1 = *(u8 **)(obj + 0xf4) + (*(s16 *)(obj + 0xfe) << 5);
    {
        f32 dz = *(f32 *)(obj + 0x48) - *(f32 *)(node1 + 0xc);
        f32 dx = *(f32 *)(obj + 0x40) - *(f32 *)(node1 + 4);
        nodeDist1 = ps2_sqrtf(dx * dx + dz * dz);
    }

    {
        u8 *f0Obj = *(u8 **)(obj + 0xf0);
        speed = (*(f32 *)(f0Obj + 0x114) + 8.0f) * 93.8666f * 0.0008f;
        if ((*(u32 *)(f0Obj + 0x120) & 0x40) != 0) {
            speed += 1.351679f;
        }
        speed *= 0.00083333335f;
    }

    factor0 = speed;
    if (nodeDist0 > 0.0f || nodeDist1 > 0.0f) {
        u8 b0 = *(u8 *)(node0 + 0x1a);
        if (b0 != 0) {
            f32 mod0 = (1.0f - (f32)b0 * 0.01f) + 0.05f;
            if (mod0 < 1.0f) {
                factor0 = speed * mod0;
            }
        }

        u8 b1 = *(u8 *)(node1 + 0x1a);
        if (b1 != 0) {
            f32 mod1 = (1.0f - (f32)b1 * 0.01f) + 0.05f;
            if (mod1 < 1.0f) {
                speed = speed * mod1;
            }
        }

        combinedSpeed = (nodeDist1 * factor0 + nodeDist0 * speed) / (nodeDist0 + nodeDist1);
        if (combinedSpeed < factor0) {
            speed = factor0;
        } else if (combinedSpeed <= speed) {
            speed = combinedSpeed;
        }
    }

    if (nodeDist1 < nodeDist0) {
        *(s16 *)(obj + 0xfc) = *(s16 *)(obj + 0xfe);
        *(s16 *)(obj + 0xfe) = actor_hazard_pick_next_node(*(void **)(obj + 0xf4), *(s16 *)(obj + 0xfe));
    }

    {
        u8 *targetNode = *(u8 **)(obj + 0xf4) + (*(s16 *)(obj + 0xfe) << 5) + 4;
        u8 *objPos = obj + 0x40;
        const f32 *vt = (const f32 *)targetNode;
        const f32 *vp = (const f32 *)objPos;
        f32 *vo = (f32 *)obj;
        f32 d[3];
        for (int k = 0; k < 3; k++) d[k] = vt[k] - vp[k];
        f32 len2 = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        f32 inv = (len2 > 0.0f) ? ps2_rsqrt_div_rz(1.0f, len2) : 0.0f;
        for (int k = 0; k < 3; k++) vo[k] = d[k] * inv;
    }

    {
        f32 step = (f32)delta_a3 * speed;
        *(f32 *)(obj + 0x40) += *(f32 *)(obj + 0x00) * step;
        *(f32 *)(obj + 0x44) += *(f32 *)(obj + 0x04) * step;
        *(f32 *)(obj + 0x48) += *(f32 *)(obj + 0x08) * step;
    }

    {
        u8 *ec = *(u8 **)(obj + 0xec);
        if (ec != NULL) {
            *(u128 *)(ec + 0x90) = *(u128 *)(obj + 0x40);
        }
    }

    if (*(s32 *)(obj + 0x100) < 0) {
        *(s16 *)(obj + 0xc4) = -1;
    }

    audio_cmd_set_listener_pos(obj + 0x40, *(s32 *)(obj + 0x100) >= 0);
}
