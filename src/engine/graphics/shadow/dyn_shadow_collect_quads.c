/* @orig func_001B4EA0 0x001B4EA0 */
#include "ps2types.h"

/*
 * func_001B4EA0:
 * Collects the collision polygons (quads) of the grid cells around a query position
 * into the context's output buffer, clipping each quad against a box with VU0
 * (vclip), and grows an AABB over the accepted vertices. When anything was collected,
 * computes the AABB centre / radius and hands it to func_001B5F40.
 *
 * VU0 notes: the hand-written VU0 macro-mode part is kept as the original instruction
 * words (C cannot express vclip / the clip-flag register, and the original stores the
 * untouched .y/.w lanes of vf24..vf27 and the stale .y clip bits, which only exist in VU0
 * registers). Registers are pinned so the words are the original encodings.
 *   setup : lqc2 vf9 <- ctx+0x4b0 (AABB min), vf10 <- ctx+0x4c0 (AABB max),
 *           vf11 <- ctx+0x4d0 (x: offset, y: scale, w: clip limit), vf12 <- query pos
 *   quad  : lq/qmtc2 vertices -> vf20..23; vf24..27.xz = vf11.x + (vf12 - v) * vf11.y;
 *           vf28..31.xz = vf24..27 - vf11.w; vclipw.xyz x4; cfc2 clip flags
 *   accept: vmini vf9 / vmax vf10 with each vertex; store raw vertex + vf24..27
 *   end   : sqc2 vf9 -> ctx+0x490, vf10 -> ctx+0x4a0
 */

extern void dyn_shadow_reset_count(void); /* func_001B4670 */
/* order as in work/001624A0/candidate.c; returns the number of cells written */
extern s32 track_grid_query_cells(void **out_buf, f32 radius, s32 maxCount, f32 *pos); /* func_001624A0 */
extern s32 shadow_cull_sphere(f32 param_1, void *param_2, f32 *param_3, f32 *param_4, f32 *param_5, u8 *param_6); /* func_001B5F40 */

extern u16 *D_00000810;     /* polygon table: 16-byte records */
extern u8 *D_00000820;      /* vertex table: 16-byte vectors  */
extern u8 *D_FFFFB9F0;      /* collision query context        */

struct Poly {
    u16 v[4];       /* 0x0: vertex indices */
    u8 pad8[3];
    u8 type;        /* 0xb */
    u8 padC[2];
    u16 flags;      /* 0xe: bit15 = visited */
};

s32 dyn_shadow_collect_quads(f32 param_1, f32 param_2, void *param_3, f32 *param_4)
{
    u8 *ctx = D_FFFFB9F0;
    void **cells;
    s32 count;
    s32 i, j;
    u8 *dst;

    dyn_shadow_reset_count();

    cells = (void **)(ctx + 0x400);
    count = track_grid_query_cells(cells, param_1, 0x14, param_4);
    if (count == 0) {
        return 0;
    }

    *(f32 *)(ctx + 0x4d4) = 0.5f / param_1;

    f32 vf9[4], vf10[4], vf11[4], vf12[4];
    /* Preserve incoming stale .y/.w lanes of $vf24..$vf27 (original vsub.xz/vmaddy.xz never writes .y/.w,
     * yet sqc2 vf24..vf27 stores all 16 bytes to dst+0x40..0x7F). All actual math & vclipw below is pure C. */
    f32 uv_stale[4][4] __attribute__((aligned(16)));
    {
        s32 k;
        __asm__ volatile(
            "sqc2 $vf24, 0x00(%0)\n\t"
            "sqc2 $vf25, 0x10(%0)\n\t"
            "sqc2 $vf26, 0x20(%0)\n\t"
            "sqc2 $vf27, 0x30(%0)\n\t"
            : : "r"(uv_stale) : "memory");
        for (k = 0; k < 4; k++) {
            vf9[k]  = ((f32 *)(ctx + 0x4b0))[k];
            vf10[k] = ((f32 *)(ctx + 0x4c0))[k];
            vf11[k] = ((f32 *)(ctx + 0x4d0))[k];
            vf12[k] = param_4[k];
        }
    }

    dst = *(u8 **)(ctx + 0x484);

    for (i = 0; i < count; i++) {
        u8 *subList = (u8 *)cells[i];

        for (j = 0; j < (s32)subList[0]; j++) {
            u16 polyId = *(u16 *)((u8 *)cells[i] + 2 + j * 2);
            struct Poly *poly = (struct Poly *)((u8 *)D_00000810 + ((u32)polyId << 4));
            u8 *verts = D_00000820;
            u32 clip = 0;
            f32 vpos[4][4];
            f32 uv[4][4];
            s32 k, lane;

            if (poly->flags & 0x8000) {
                continue;
            }
            poly->flags |= 0x8000;

            if (poly->type == 7) {
                continue;
            }

            {
                f32 vy = *(f32 *)(verts + ((u32)poly->v[0] << 4) + 4);
                if (!(vy <= param_4[1] + 1.0f)) {
                    continue;
                }
                if (vy < param_2 - 1.3f) {
                    continue;
                }
            }

            {
                union { f32 f; u32 u; } uw;
                s32 w_int;
                uw.f = vf11[3];
                w_int = (s32)((uw.u & 0x7F800000U) ? (uw.u & 0x7FFFFFFFU) : 0x007FFFFFU);
                for (k = 0; k < 4; k++) {
                    const f32 *vp = (const f32 *)(verts + ((u32)poly->v[k] << 4));
                    f32 ux, uz, cx, cz;
                    union { f32 f; u32 u; } bx, bz;
                    u32 fl = 0;
                    for (lane = 0; lane < 4; lane++) vpos[k][lane] = vp[lane];
                    ux = vf11[0] + (vf12[0] - vp[0]) * vf11[1];
                    uz = vf11[2] + (vf12[2] - vp[2]) * vf11[1];
                    uv[k][0] = ux; uv[k][1] = uv_stale[k][1]; uv[k][2] = uz; uv[k][3] = uv_stale[k][3];
                    cx = ux - vf11[3];
                    cz = uz - vf11[3];
                    bx.f = cx; bz.f = cz;
                    if ((s32)bx.u > w_int) fl |= 1U;
                    if ((s32)(bx.u ^ 0x80000000U) > w_int) fl |= 2U;
                    if ((s32)bz.u > w_int) fl |= 16U;
                    if ((s32)(bz.u ^ 0x80000000U) > w_int) fl |= 32U;
                    clip = ((clip << 6) | fl) & 0xFFFFFFU;
                }
            }

            /* all four vertices outside the same plane -> reject */
            if ((clip & 0x820820) == 0x820820) continue;   /* -z */
            if ((clip & 0x410410) == 0x410410) continue;   /* +z */
            if ((clip & 0x082082) == 0x082082) continue;   /* -x */
            if ((clip & 0x041041) == 0x041041) continue;   /* +x */

            for (k = 0; k < 4; k++) {
                f32 *d_pos = (f32 *)(dst + k * 0x10);
                f32 *d_uv  = (f32 *)(dst + 0x40 + k * 0x10);
                for (lane = 0; lane < 4; lane++) {
                    f32 v = vpos[k][lane];
                    if (v < vf9[lane]) vf9[lane] = v;
                    if (v > vf10[lane]) vf10[lane] = v;
                    d_pos[lane] = v;
                    d_uv[lane] = uv[k][lane];
                }
            }
            *(s32 *)(dst + 0x4c) = (s32)poly->v[3] - (s32)poly->v[2];
            *(u32 *)(dst + 0x5c) = clip;

            *(s32 *)(ctx + 0x48c) += 1;
            if (*(s32 *)(ctx + 0x48c) == *(s32 *)(ctx + 0x488)) {
                goto clear_flags;
            }
            dst += 0x80;
        }
    }

clear_flags:
    /* Clear the visited bit of every polygon in the cells */
    for (i = 0; i < count; i++) {
        for (j = 0; j < (s32)((u8 *)cells[i])[0]; j++) {
            u16 polyId = *(u16 *)((u8 *)cells[i] + 2 + j * 2);
            struct Poly *poly = (struct Poly *)((u8 *)D_00000810 + ((u32)polyId << 4));
            poly->flags &= 0x7fff;
        }
    }

    if (*(s32 *)(ctx + 0x48c) == 0) {
        return 0;
    }

    {
        f32 *bmin = (f32 *)(ctx + 0x490);
        f32 *bmax = (f32 *)(ctx + 0x4a0);
        f32 *center = (f32 *)(ctx + 0x4e0);
        f32 dx, dy, dz, radius;
        s32 k;

        for (k = 0; k < 4; k++) {
            bmin[k] = vf9[k];
            bmax[k] = vf10[k];
        }

        center[0] = 0.5f * (bmin[0] + bmax[0]);
        center[1] = 0.5f * (bmin[1] + bmax[1]);
        center[2] = 0.5f * (bmin[2] + bmax[2]);
        *(u32 *)(ctx + 0x4ec) = 0x3f800000; /* 1.0f */

        dx = bmin[0] - center[0];
        dy = bmin[1] - center[1];
        dz = bmin[2] - center[2];
        radius = sqrtf((dx * dx + dy * dy) + dz * dz);
        *(f32 *)(ctx + 0x4f0) = radius;

        return shadow_cull_sphere(radius, param_3, param_4, center, (f32 *)(ctx + 0x4f8), ctx + 0x4f4);
    }
}
