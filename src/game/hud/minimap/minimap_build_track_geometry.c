/* @orig func_001CA070 0x001CA070 */
#include "ps2types.h"

extern f32 acosf(f32); /* func_00116130 */
extern void *heap_alloc(u32, u32, u32); /* func_00120E60 */
extern void heap_free(void *); /* func_00121230 */
extern u32 spr_vif_flush(void); /* func_001C0530 */
extern void minimap_find_active_track(void); /* func_001C9250 */

extern u32 D_001ED910[];

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

typedef struct Color4b {
    u8 r, g, b, a;
} Color4b;

typedef struct Node {
    u32 unk0;       /* 0x00 */
    f32 pos[3];     /* 0x04 */
    f32 width;      /* 0x10 */
    s16 next;       /* 0x14 */
    u16 pad16;      /* 0x16 */
    u16 flags;      /* 0x18 */
    u8 pad1a[6];    /* 0x1A */
} Node;

_Static_assert(sizeof(Node) == 0x20, "Node size");
_Static_assert(__builtin_offsetof(Node, width) == 0x10, "width");
_Static_assert(__builtin_offsetof(Node, next) == 0x14, "next");
_Static_assert(__builtin_offsetof(Node, flags) == 0x18, "flags");

static inline f32 u2f(u32 u) {
    union { u32 i; f32 f; } v = { u };
    return v.f;
}

static inline void vu0_sub_norm_xyz(f32 *dst, const f32 *b) {
    f32 x = dst[0] - b[0];
    f32 y = dst[1] - b[1];
    f32 z = dst[2] - b[2];
    f32 lsq = (x * x + y * y) + z * z;
    f32 inv = ps2_rsqrtf_rz(lsq);
    dst[0] = x * inv;
    dst[1] = y * inv;
    dst[2] = z * inv;
}

void minimap_build_track_geometry(void) {
    u8 *trackData;
    u8 *vif;
    Node *base;
    Node *curr;
    f32 minX, minY, minZ;
    f32 maxX, maxY, maxZ;
    s32 count;
    s32 totalVerts;
    f32 extentX, extentY, extentZ, maxExtent;
    f32 invExtentX, invExtentY, invExtentZ, invMaxExtent;
    Vec4 *leftVerts;
    Vec4 *rightVerts;
    Color4b *leftColors;
    Color4b *rightColors;
    s32 i;
    u32 dmaPacketLeft[8] __attribute__((aligned(16)));
    u32 dmaPacketRight[8] __attribute__((aligned(16)));
    u32 savedVif20;
    u32 savedVif24;
    u32 remainingVif;
    f32 k6e5 = u2f(0x387BA882);

    minimap_find_active_track();

    vif = (u8 *)GP32(-0x3DA0);
    trackData = (u8 *)GP32(-0x3D00);

    base = *(Node **)trackData;
    if (base == NULL) {
        return;
    }

    curr = base;
    minX = maxX = curr->pos[0];
    minY = maxY = curr->pos[1];
    minZ = maxZ = curr->pos[2];

    count = 1;
    totalVerts = 2;

    while (1) {
        if (curr->pos[0] < minX) minX = curr->pos[0];
        if (curr->pos[1] < minY) minY = curr->pos[1];
        if (curr->pos[2] < minZ) minZ = curr->pos[2];

        if (curr->pos[0] > maxX) maxX = curr->pos[0];
        if (curr->pos[1] > maxY) maxY = curr->pos[1];
        if (curr->pos[2] > maxZ) maxZ = curr->pos[2];

        totalVerts += 2;
        if (curr->next == 0) break;
        curr = base + curr->next;
        count++;
    }

    trackData = (u8 *)GP32(-0x3D00);
    *(f32 *)(trackData + 0x660) = minX;
    *(f32 *)(trackData + 0x664) = minY;
    *(f32 *)(trackData + 0x668) = minZ;

    *(f32 *)(trackData + 0x670) = maxX;
    *(f32 *)(trackData + 0x674) = maxY;
    *(f32 *)(trackData + 0x678) = maxZ;

    extentX = maxX - minX;
    extentY = maxY - minY;
    extentZ = maxZ - minZ;

    *(f32 *)(trackData + 0x680) = extentX;
    *(f32 *)(trackData + 0x684) = extentY;
    *(f32 *)(trackData + 0x688) = extentZ;

    maxExtent = extentX;
    if (extentY > maxExtent) maxExtent = extentY;
    if (extentZ > maxExtent) maxExtent = extentZ;
    *(f32 *)(trackData + 0x6A0) = maxExtent;

    invExtentX = 1.0f / extentX;
    invExtentY = 1.0f / extentY;
    invExtentZ = 1.0f / extentZ;
    invMaxExtent = 1.0f / maxExtent;

    *(f32 *)(trackData + 0x690) = invExtentX;
    *(f32 *)(trackData + 0x694) = invExtentY;
    *(f32 *)(trackData + 0x698) = invExtentZ;
    *(f32 *)(trackData + 0x6A4) = invMaxExtent;

    leftVerts = (Vec4 *)heap_alloc((u32)(totalVerts * 40), 1, 0x10);
    rightVerts = leftVerts + totalVerts;
    leftColors = (Color4b *)(rightVerts + totalVerts);
    rightColors = leftColors + totalVerts;

    {
        Node *n0 = base;
        Node *n1 = base + base->next;
        Vec4 *dstL = leftVerts;
        Vec4 *dstR = rightVerts;
        Color4b *dstCL = leftColors;
        Color4b *dstCR = rightColors;
        f32 *lut = (f32 *)GP32(0x954);

        for (i = 0; i < count; i++) {
            Node *n2 = base + n1->next;
            f32 v_mid[4] __attribute__((aligned(16)));
            f32 v_d0[4] __attribute__((aligned(16)));
            f32 v_d1[4] __attribute__((aligned(16)));
            f32 dot, ang, s, c, width, m6, scale;
            f32 offX, offZ;

            v_mid[0] = n1->pos[0]; v_mid[1] = 0.0f; v_mid[2] = n1->pos[2]; v_mid[3] = 0.0f;
            v_d0[0] = n0->pos[0];  v_d0[1] = 0.0f;  v_d0[2] = n0->pos[2];  v_d0[3] = 0.0f;
            vu0_sub_norm_xyz(v_d0, v_mid);

            v_d1[0] = n2->pos[0];  v_d1[1] = 0.0f;  v_d1[2] = n2->pos[2];  v_d1[3] = 0.0f;
            vu0_sub_norm_xyz(v_d1, v_mid);

            dot = (v_d0[0] * v_d1[0] + v_d0[1] * v_d1[1]) + v_d0[2] * v_d1[2];
            ang = acosf(dot);
            {
                s32 idx = (s32)(2607.5945f * (0.5f * ang));
                s = lut[idx & 0x3FFF];
                c = lut[(idx + 0x1000) & 0x3FFF];
            }

            offX = v_d0[0] * c + v_d0[2] * s;
            offZ = (-v_d0[0]) * s + v_d0[2] * c;

            width = (n1->width <= 4.0f) ? 4.0f : n1->width;

            trackData = (u8 *)GP32(-0x3D00);
            maxExtent = *(f32 *)(trackData + 0x6A0);
            invMaxExtent = *(f32 *)(trackData + 0x6A4);
            m6 = k6e5 * maxExtent;
            scale = (0.25f * width) * m6;

            dstL->x = (1.0f - 2.0f * m6) * (invMaxExtent * (n1->pos[0] - *(f32 *)(trackData + 0x660)) + m6);
            {
                f32 minZ2 = *(f32 *)(trackData + 0x668);
                f32 maxZ2 = *(f32 *)(trackData + 0x678);
                f32 zterm = (n1->pos[2] - minZ2) + (maxExtent - (maxZ2 - minZ2));
                dstL->y = (1.0f - 2.0f * m6) * (invMaxExtent * zterm + m6);
            }
            dstL->z = 1.0f;
            dstL->w = 1.0f;

            if (n1->flags & 1) {
                *(Vec4 *)(trackData + 0x6B0) = *dstL;
                *(f32 *)(trackData + 0x6C4) = offX;
                *(f32 *)(trackData + 0x6C0) = offZ;
            }

            dstL[1] = *dstL;
            *dstR = *dstL;
            dstR[1] = *dstL;

            offX *= scale;
            offZ *= scale;

            dstL->x += offX;
            dstL->y += offZ;
            dstR->x -= offX;
            dstR->y -= offZ;

            dstCL[0].r = 0xFF; dstCL[0].g = 0xFF; dstCL[0].b = 0xFF; dstCL[0].a = 0;
            dstCL[1].r = 0xFF; dstCL[1].g = 0xFF; dstCL[1].b = 0xFF; dstCL[1].a = 0x3C;

            dstCR[0].r = 0xFF; dstCR[0].g = 0xFF; dstCR[0].b = 0xFF; dstCR[0].a = 0;
            dstCR[1].r = 0xFF; dstCR[1].g = 0xFF; dstCR[1].b = 0xFF; dstCR[1].a = 0x3C;

            dstL += 2;
            dstR += 2;
            dstCL += 2;
            dstCR += 2;

            n0 = n1;
            n1 = n2;
        }

        dstL[0] = leftVerts[0];
        dstL[1] = leftVerts[1];
        dstCL[0] = leftColors[0];
        dstCL[1] = leftColors[1];

        dstR[0] = rightVerts[0];
        dstR[1] = rightVerts[1];
        dstCR[0] = rightColors[0];
        dstCR[1] = rightColors[1];
    }

    dmaPacketLeft[0] = (u32)totalVerts;
    dmaPacketLeft[5] = (u32)leftVerts;
    dmaPacketLeft[6] = (u32)leftColors;

    dmaPacketRight[0] = (u32)totalVerts;
    dmaPacketRight[5] = (u32)rightVerts;
    dmaPacketRight[6] = (u32)rightColors;

    *(u8 *)(vif + 0x10) = 0;
    *(u8 *)(vif + 0x1C) = 1;
    *(u32 *)(vif + 0x14) = 0;
    *(u32 *)(vif + 0x18) = 0;

    if (*(volatile u8 *)(vif + 0x1D) != 0) {
        while ((*(volatile u32 *)0x1000E010 & 0x100) == 0);
        *(volatile u8 *)(vif + 0x1D) = 0;
    }

    *(u32 *)(vif + 0x00) = 0;
    *(u32 *)(vif + 0x04) = 0x70000000;
    *(u32 *)(vif + 0x08) = *(u32 *)(vif + 0x04);

    savedVif24 = *(u32 *)(vif + 0x24);
    savedVif20 = *(u32 *)(vif + 0x20);
    trackData = (u8 *)GP32(-0x3D00);
    *(u32 *)(vif + 0x20) = *(u32 *)(trackData + 4);
    *(u32 *)(vif + 0x24) = 4000;

    spr_vif_flush();

    *(u8 *)(vif + 0x10) = 2;
    *(void **)(vif + 0x0C) = (void *)D_001ED910;

    {
        void (**vt)(void *) = *(void (***)(void *))(vif + 0x0C);
        ((void (*)(void))vt[0])();
        vt = *(void (***)(void *))(vif + 0x0C);
        vt[3](dmaPacketLeft);
        vt = *(void (***)(void *))(vif + 0x0C);
        vt[3](dmaPacketRight);
        vt = *(void (***)(void *))(vif + 0x0C);
        vt[1](dmaPacketLeft);
        vt = *(void (***)(void *))(vif + 0x0C);
        vt[1](dmaPacketRight);
    }

    {
        f32 padVal = k6e5 * *(f32 *)((u8 *)GP32(-0x3D00) + 0x6A0);
        for (i = 0; i < totalVerts; i++) {
            leftColors[i].r = 0;
            leftColors[i].g = 0;
            leftColors[i].b = 1;

            rightColors[i].r = 0;
            rightColors[i].g = 0;
            rightColors[i].b = 1;

            leftVerts[i].x += padVal;
            leftVerts[i].y += padVal;
            leftVerts[i].w += 1.0f;

            rightVerts[i].x += padVal;
            rightVerts[i].y += padVal;
            rightVerts[i].w += 1.0f;
        }
    }

    {
        void (**vt)(void *) = *(void (***)(void *))(vif + 0x0C);
        vt[1](dmaPacketLeft);
        vt = *(void (***)(void *))(vif + 0x0C);
        vt[1](dmaPacketRight);
    }

    spr_vif_flush();

    remainingVif = *(u32 *)(vif + 0x24);
    trackData = (u8 *)GP32(-0x3D00);
    *(u32 *)(trackData + 8) = 4000 - remainingVif;
    *(u32 *)(vif + 0x20) = savedVif20;
    *(u32 *)(vif + 0x24) = savedVif24;

    if (*(volatile u8 *)(vif + 0x1D) != 0) {
        while ((*(volatile u32 *)0x1000E010 & 0x100) == 0);
        *(volatile u8 *)(vif + 0x1D) = 0;
    }

    heap_free(leftVerts);
}
