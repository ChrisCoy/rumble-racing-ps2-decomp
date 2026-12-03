/* @orig func_001D1260 0x001D1260 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void render_flush_dirty_state(void);
extern void gs_ot_add_copy(u32, s32);
extern void prim_draw(s32, void *, void *, s32, s32);

/*
 * External data / global variables
 */
extern f32 D_001EDBF8[];
extern f32 D_001EDBFC[];
extern f32 D_001EDC00[];
extern f32 *D_001F2044;
extern u8 *g_render_state;

/*
 * Helper structures for vertex / color / vector arrays on the stack
 */
struct Vec4f {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
};

/*
 * func_001D1260
 *
 * Calculates a 6-vertex fan or strip with colors and sine/cosine offset positions,
 * updates vehicle/effect animation state, and invokes rendering routines.
 */
void hud_tach_draw_rpm_arc(u8 *obj, f32 offsetX, f32 offsetY, f32 dt)
{
    struct Vec4f posArray[6];
    struct Vec4f colorArray[6];

    s32 curVal = *(s32 *)(obj + 0xb7c);
    s32 targetVal = *(s32 *)(obj + 0xc80);

    if (curVal < targetVal) {
        curVal = (s32)((f32)curVal + dt * 6000.0f);
        if (targetVal < curVal) {
            curVal = targetVal;
        }
        *(s32 *)(obj + 0xb7c) = curVal;
    }

    curVal = *(s32 *)(obj + 0xb7c);
    targetVal = *(s32 *)(obj + 0xc80);
    if (targetVal < curVal) {
        curVal = (s32)((f32)curVal - dt * 6000.0f);
        if (curVal < targetVal) {
            curVal = targetVal;
        }
        *(s32 *)(obj + 0xb7c) = curVal;
    }

    curVal = *(s32 *)(obj + 0xb7c);
    if (curVal < 0) {
        curVal = 0;
    } else if (curVal > 9000) {
        curVal = 9000;
    }

    u32 tableIdx = (u32)*(u8 *)(obj + 0xc46) << 8;
    f32 baseScale = *(f32 *)((u8 *)D_001EDC00 + tableIdx);
    f32 fOffsetX = *(f32 *)((u8 *)D_001EDBF8 + tableIdx);
    f32 fOffsetY = *(f32 *)((u8 *)D_001EDBFC + tableIdx);

    f32 scaleX = *(f32 *)(obj + 8) * baseScale;
    f32 scaleY = *(f32 *)(obj + 0xc) * baseScale;

    f32 posX = scaleX + fOffsetX + offsetX;
    f32 posY = scaleY + fOffsetY + offsetY;

    f32 t = (f32)curVal / 9000.0f;
    f32 invT = 1.0f - t;
    f32 angleBase = 0.06f + t * 1.4507965f;

    f32 *trigTable = D_001F2044;

    /* Vertex 0 */
    s32 idx0 = (s32)((angleBase - 0.010471975f) * 2607.5945f);
    f32 sin0 = -trigTable[(idx0 + 0x1000) & 0x3fff];
    f32 cos0 = -trigTable[idx0 & 0x3fff];

    posArray[0].x = posX + sin0 * 1.8f * scaleX;
    posArray[0].y = posY + cos0 * 1.8f * scaleY;
    posArray[0].z = 1.0f;
    posArray[0].w = 1.0f;

    colorArray[0].x = t;
    colorArray[0].y = t;
    colorArray[0].z = 0.3f * t;
    colorArray[0].w = 1.0f;

    /* Vertex 1 */
    s32 idx1 = (s32)((angleBase - 0.06283186f) * 2607.5945f);
    f32 sin1 = -trigTable[(idx1 + 0x1000) & 0x3fff];
    f32 cos1 = -trigTable[idx1 & 0x3fff];

    posArray[1].x = posX + sin1 * 1.4f * scaleX;
    posArray[1].y = posY + cos1 * 1.4f * scaleY;
    posArray[1].z = 1.0f;
    posArray[1].w = 1.0f;

    colorArray[1].x = t;
    colorArray[1].y = t;
    colorArray[1].z = 0.3f * t;
    colorArray[1].w = 0.0f;

    /* Vertex 2 */
    s32 idx2 = (s32)(angleBase * 2607.5945f);
    f32 sin2 = -trigTable[(idx2 + 0x1000) & 0x3fff];
    f32 cos2 = -trigTable[idx2 & 0x3fff];

    posArray[2].x = posX + sin2 * 1.8f * scaleX;
    posArray[2].y = posY + cos2 * 1.8f * scaleY;
    posArray[2].z = 1.0f;
    posArray[2].w = 1.0f;

    colorArray[2].x = 1.0f;
    colorArray[2].y = 1.0f;
    colorArray[2].z = 0.3f;
    colorArray[2].w = 1.0f;

    /* Vertex 3 */
    f32 sin3 = -trigTable[(idx2 + 0x1000) & 0x3fff];
    f32 cos3 = -trigTable[idx2 & 0x3fff];

    posArray[3].x = posX + sin3 * 1.4f * scaleX;
    posArray[3].y = posY + cos3 * 1.4f * scaleY;
    posArray[3].z = 1.0f;
    posArray[3].w = 1.0f;

    colorArray[3].x = 1.0f;
    colorArray[3].y = 1.0f;
    colorArray[3].z = 0.3f;
    colorArray[3].w = 1.0f;

    /* Vertex 4 */
    s32 idx4 = (s32)((angleBase + 0.010471975f) * 2607.5945f);
    f32 sin4 = -trigTable[(idx4 + 0x1000) & 0x3fff];
    f32 cos4 = -trigTable[idx4 & 0x3fff];

    posArray[4].x = posX + sin4 * 1.8f * scaleX;
    posArray[4].y = posY + cos4 * 1.8f * scaleY;
    posArray[4].z = 1.0f;
    posArray[4].w = 1.0f;

    colorArray[4].x = invT;
    colorArray[4].y = invT;
    colorArray[4].z = 0.3f * invT;
    colorArray[4].w = 1.0f;

    /* Vertex 5 */
    s32 idx5 = (s32)((angleBase + 0.06283186f) * 2607.5945f);
    f32 sin5 = -trigTable[(idx5 + 0x1000) & 0x3fff];
    f32 cos5 = -trigTable[idx5 & 0x3fff];

    posArray[5].x = posX + sin5 * 1.4f * scaleX;
    posArray[5].y = posY + cos5 * 1.4f * scaleY;
    posArray[5].z = 1.0f;
    posArray[5].w = 1.0f;

    colorArray[5].x = invT;
    colorArray[5].y = invT;
    colorArray[5].z = 0.3f * invT;
    colorArray[5].w = 0.0f;

    u8 *globalCtx = g_render_state;
    *(u64 *)(globalCtx + 0x590) = 0x48;
    *(u8 *)(globalCtx + 0x5a0) &= ~1;
    *(u64 *)(globalCtx + 0x600) |= 0x20000;

    render_flush_dirty_state();

    if (*(s32 *)(globalCtx + 0x608) != 0) {
        gs_ot_add_copy(*(u32 *)(globalCtx + 0x574), *(s32 *)((u8 *)(globalCtx) + 0x608));
        *(s32 *)(globalCtx + 0x610) += *(s32 *)(globalCtx + 0x608);

        s32 val614 = *(s32 *)(globalCtx + 0x614);
        s32 calculated = val614 * 160000;
        *(s32 *)(globalCtx + 0x574) = *(s32 *)(globalCtx + 0x570) + calculated + *(s32 *)(globalCtx + 0x610) * 16;
        *(s32 *)(globalCtx + 0x608) = 0;
    }

    prim_draw(4, posArray, colorArray, 0, 6);
}
