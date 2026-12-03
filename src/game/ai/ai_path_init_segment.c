/* @orig func_0017DAE0 0x0017DAE0 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern f32 math_atanf(f32 arg); /* func_001641D0 */
extern s16 ai_cnet_pick_next_node(u8 *param_1, s16 param_2); /* func_0017BEA0 */
extern s16 ai_cnet_find_nearest_node(s32 param_1, void *param_2); /* func_0017DA60 */

/*
 * Global look-up table or data
 */
extern f32 *D_00000954; /* gp+0x954 holds a pointer to the 16K sin table */

/*
 * func_0017DAE0
 *
 * Updates path-following/waypoint trajectory state, computes relative direction vectors,
 * distance, trigonometry/atan2 angles, and look-up sine/cosine tables.
 */
void ai_path_init_segment(u8 *pObj, u32 *pConfig, void *pTarget)
{
    u8 *pState;
    s32 *pWaypointList;
    s32 waypointBase;
    s16 currentWpIdx;
    s16 nextWpIdx;
    s32 curWpOffset;
    s32 nextWpOffset;
    u8 *pCfgData;
    f32 targetParam;
    f32 scale;
    f32 dx, dy, dz;
    f32 dist3d, invDist;
    f32 dist2d;
    f32 angleYaw, anglePitch;
    u32 lutIdx;

    pState = pObj + 0xF0;

    pWaypointList = *(s32 **)(pConfig[1] + 0x10);
    if (pWaypointList == NULL) {
        *(s32 *)pState = 0;
        return;
    }

    *(u32 *)(pObj + 0xD4) |= 0x80000000;

    waypointBase = *pWaypointList + 0x0C;
    pCfgData = (u8 *)pConfig[2] + 0x24;

    *(s32 *)pState = waypointBase;

    currentWpIdx = ai_cnet_find_nearest_node(waypointBase, pTarget);
    *(s16 *)(pState + 0x72) = currentWpIdx;
    *(s16 *)(pState + 0x70) = currentWpIdx;

    currentWpIdx = *(s16 *)(pState + 0x70);
    curWpOffset = waypointBase + ((s32)currentWpIdx << 5);

    *(s32 *)(pState + 0x24) = 0;
    *(s32 *)(pState + 0x44) = (s32)*(s16 *)(pCfgData + 0x1C);

    *(u32 *)(pState + 0x64) = *(u32 *)pCfgData | ((u32)*(u8 *)(pCfgData + 0x1E) << 24);

    targetParam = *(f32 *)((u8 *)pTarget + 4);
    *(f32 *)(pState + 0x38) = targetParam;

    if (targetParam > 0.0f && (*(u32 *)(pState + 0x64) & 8) != 0) {
        targetParam = 0.0f;
    }

    *(f32 *)(pObj + 0x44) = targetParam + *(f32 *)(curWpOffset + 8);
    *(s32 *)(pObj + 0xD8) = 0;

    scale = (*(f32 *)(pCfgData + 4) * 93.8666f * 0.0008f) / 1200.0f;
    *(f32 *)(pState + 0x50) = scale;
    *(f32 *)(pState + 0x4C) = scale;
    *(f32 *)(pState + 0x20) = scale;

    *(f32 *)(pState + 0x58) = (*(f32 *)(pCfgData + 0x0C) * 93.8666f * 0.0008f) / 1200.0f;
    *(f32 *)(pState + 0x5C) = (*(f32 *)(pCfgData + 0x10) * 93.8666f * 0.0008f) / 1200.0f;
    *(f32 *)(pState + 0x54) = *(f32 *)(pCfgData + 0x08);
    *(f32 *)(pState + 0x60) = *(f32 *)(pCfgData + 0x14);
    *(f32 *)(pState + 0x48) = *(f32 *)(pCfgData + 0x18) / 1200.0f;

    *(s32 *)(pState + 0x68) = 0;
    *(s32 *)(pState + 0x90) = 0;
    *(s32 *)(pState + 0x8C) = 0;

    nextWpIdx = ai_cnet_pick_next_node(pObj, *(s16 *)(pState + 0x70));
    *(s16 *)(pState + 0x6C) = nextWpIdx;
    *(s16 *)(pState + 0x6E) = -1;

    if (*(s16 *)(pState + 0x6C) < 0) {
        *(u32 *)(pState + 0x64) |= 0x20;
    }

    nextWpOffset = waypointBase + ((s32)*(s16 *)(pState + 0x6C) << 5);

    dx = *(f32 *)(nextWpOffset + 4) - *(f32 *)(curWpOffset + 4);
    dy = *(f32 *)(nextWpOffset + 8) - *(f32 *)(curWpOffset + 8);
    dz = *(f32 *)(nextWpOffset + 0xC) - *(f32 *)(curWpOffset + 0xC);

    *(f32 *)(pObj + 0x00) = dx;
    *(f32 *)(pObj + 0x04) = dy;
    *(f32 *)(pObj + 0x08) = dz;

    dist3d = __builtin_sqrtf((dx * dx + dy * dy) + dz * dz);
    *(f32 *)(pState + 0x28) = dist3d;
    if (dist3d > 1e-06f) {
        invDist = 1.0f / *(f32 *)(pState + 0x28);
        *(f32 *)(pObj + 0x00) = dx * invDist;
        *(f32 *)(pObj + 0x04) = dy * invDist;
        *(f32 *)(pObj + 0x08) = dz * invDist;
    }

    dz = *(f32 *)(pObj + 0x08);
    dx = *(f32 *)(pObj + 0x00);

    if (dz == 0.0f) {
        if (dx < 0.0f) {
            angleYaw = -1.5707964f;
        } else {
            angleYaw = 1.5707964f;
        }
    } else {
        f32 q = dx / dz;
        if (dz < 0.0f) {
            if (dx < 0.0f) {
                angleYaw = math_atanf(q) - 3.1415927f;
            } else {
                angleYaw = math_atanf(q) + 3.1415927f;
            }
        } else {
            angleYaw = math_atanf(q);
        }
    }

    *(f32 *)(pState + 0x7C) = angleYaw;
    *(f32 *)(pState + 0x78) = angleYaw;
    *(f32 *)(pState + 0x74) = angleYaw;

    lutIdx = (u32)(*(f32 *)(pState + 0x7C) * 2607.5945f);
    *(f32 *)(pState + 0xA0) = D_00000954[lutIdx & 0x3FFF];
    *(f32 *)(pState + 0xA8) = D_00000954[(lutIdx + 0x1000) & 0x3FFF];

    dist2d = __builtin_sqrtf(*(f32 *)(pObj + 0x08) * *(f32 *)(pObj + 0x08) + *(f32 *)(pObj + 0x00) * *(f32 *)(pObj + 0x00));
    dy = *(f32 *)(pObj + 0x04);

    if (dist2d == 0.0f) {
        if (dy < 0.0f) {
            anglePitch = 1.5707964f;
        } else {
            anglePitch = -1.5707964f;
        }
    } else {
        f32 q = dy / dist2d;
        if (dist2d < 0.0f) {
            if (dy < 0.0f) {
                anglePitch = -(math_atanf(q) - 3.1415927f);
            } else {
                anglePitch = -(math_atanf(q) + 3.1415927f);
            }
        } else {
            anglePitch = -math_atanf(q);
        }
    }

    *(f32 *)(pState + 0x88) = anglePitch;
    *(f32 *)(pState + 0x84) = anglePitch;
    *(f32 *)(pState + 0x80) = anglePitch;

    *(f32 *)(pState + 0xA4) = *(f32 *)(pObj + 0x04);
    *(s32 *)(pObj + 0x1B4) = 0;
}
