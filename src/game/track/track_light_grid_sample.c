/* @orig func_00160290 0x00160290 */
#include "ps2types.h"

/*
 * func_00160290:
 * Calculates lighting / color influence and finds up to 2 closest lights from a grid
 * structure for an entity or object, writing the resulting vector/color entries into
 * the object's light buffer at offset 0x74.
 */

struct LightGridEntry {
    f32 dir[3];
    f32 range;                   /* 0x0C (w of the 128-bit position load) */
    f32 color[3];                /* 0x10 (w lane of the color quad overlaps next) */
    struct LightGridEntry *next; /* 0x1C */
};

struct LightGrid {
    u32 unk0;
    u32 unk4;
    s32 stride;
    u32 unkC;
    f32 minX;
    f32 minZ;
    struct LightGridEntry *cells[1];
};

struct LightCandidate {
    f32 dir[4];
    struct LightGridEntry *entry;
    f32 distInv;
    u32 pad[2];
};

extern struct {
    u32 unk0;
    u32 unk4;
    u32 unk8;
    u32 unkC;
    f32 ambDir[4];
    f32 ambColor[4];
} *D_001F1EC0;

void track_light_grid_sample(u8 *obj, u8 *colorSrc, void **adjacentObjs)
{
    u8 *lightBuf;
    s32 c0, c1;
    s32 i;
    f32 colorScale;
    u8 *gridPtr;
    struct LightCandidate candidates[2] __attribute__((aligned(16)));
    s32 bestIdx = 0;
    s32 nextIdx = 1;

    if (adjacentObjs == NULL) {
        c0 = (s32)colorSrc[0xc] << 4;
        c1 = (s32)colorSrc[0xd] << 4;
    } else {
        c0 = 0;
        c1 = 0;
        for (i = 0; i < 4; i++) {
            u8 *adj = (u8 *)adjacentObjs[i];
            if (adj != NULL) {
                c0 += adj[0xc];
                c1 += adj[0xd];
            }
        }
        c0 = c0 * 3 + (colorSrc[0xc] << 2);
        c1 = c1 * 3 + (colorSrc[0xd] << 2);
    }

    lightBuf = *(u8 **)(obj + 0x74);
    c0 >>= 1;

    lightBuf[0x91] = 1;

    colorScale = (f32)c1 * 0.00048828125f;

    /* Base ambient light vector and scaled color calculation (VU0/COP2) */
    {
        f32 *ambDir = (f32 *)((u8 *)D_001F1EC0 + 0x10);
        f32 *outDir = (f32 *)(lightBuf + 0x00);
        f32 *ambCol = (f32 *)((u8 *)D_001F1EC0 + 0x30);
        f32 *outCol = (f32 *)(lightBuf + 0x40);

        outDir[0] = ambDir[0];
        outDir[1] = ambDir[1];
        outDir[2] = ambDir[2];
        outDir[3] = ambDir[3];

        outCol[0] = ambCol[0] * colorScale;
        outCol[1] = ambCol[1] * colorScale;
        outCol[2] = ambCol[2] * colorScale;
        outCol[3] = 0.0f;
    }

    *(u32 *)(lightBuf + 0x10) = 0;
    *(u32 *)(lightBuf + 0x14) = 0;
    *(u32 *)(lightBuf + 0x18) = 0;
    *(u32 *)(lightBuf + 0x1c) = 0;
    *(u32 *)(lightBuf + 0x20) = 0;
    *(u32 *)(lightBuf + 0x24) = 0;
    *(u32 *)(lightBuf + 0x28) = 0;
    *(u32 *)(lightBuf + 0x2c) = 0;

    if ((*(u32 *)(obj + 0x78) & 8) != 0) {
        f32 f = (f32)c0;
        f32 val = f * 0.0009765625f;
        *(f32 *)(lightBuf + 0x70) = val;
        *(f32 *)(lightBuf + 0x74) = val;
        *(f32 *)(lightBuf + 0x78) = f * 0.00146484375f;
    } else {
        f32 val = (f32)c0 * 0.00048828125f;
        *(f32 *)(lightBuf + 0x78) = val;
        *(f32 *)(lightBuf + 0x74) = val;
        *(f32 *)(lightBuf + 0x70) = val;
    }

    gridPtr = *(u8 **)D_001F1EC0;
    i = 1;

    if (gridPtr != NULL) {
        s32 gridX, gridZ;
        s32 zIter, xIter;
        struct LightGridEntry **cellPtr;

        candidates[0].distInv = 0.0f;
        candidates[1].distInv = 0.0f;

        gridX = (s32)(((*(f32 *)(obj + 0x30) - *(f32 *)(gridPtr + 0x10)) - 4.0f) * 0.125f);
        gridZ = (s32)(((*(f32 *)(obj + 0x38) - *(f32 *)(gridPtr + 0x14)) - 4.0f) * 0.125f);

        cellPtr = (struct LightGridEntry **)(gridPtr + 0x18 + (gridX + gridZ * *(s32 *)(gridPtr + 8)) * 4);

        for (zIter = 2; zIter > 0; zIter--) {
            for (xIter = 2; xIter > 0; xIter--) {
                struct LightGridEntry *entry;
                for (entry = *cellPtr; entry != NULL; entry = entry->next) {
                    f32 dx = entry->dir[0] - *(f32 *)(obj + 0x30);
                    f32 dy = entry->dir[1] - *(f32 *)(obj + 0x34);
                    f32 dz = entry->dir[2] - *(f32 *)(obj + 0x38);
                    f32 distSq = dx * dx + dy * dy + dz * dz;
                    f32 invDist = (distSq > 0.0f) ? (1.0f / sqrtf(distSq)) : 0.0f;

                    if (invDist > candidates[nextIdx].distInv) {
                        candidates[nextIdx].distInv = invDist;
                        candidates[nextIdx].entry = entry;
                        candidates[nextIdx].dir[0] = dx * invDist;
                        candidates[nextIdx].dir[1] = dy * invDist;
                        candidates[nextIdx].dir[2] = dz * invDist;
                        candidates[nextIdx].dir[3] = entry->range; /* vmove.w keeps the range lane */

                        if (invDist > candidates[bestIdx].distInv) {
                            s32 tmp = nextIdx;
                            nextIdx = bestIdx;
                            bestIdx = tmp;
                        }
                    }
                }
                cellPtr++;
            }
            cellPtr += *(s32 *)(gridPtr + 8) - 2;
        }

        for (bestIdx = 0; bestIdx < 2; bestIdx++) {
            f32 distInv = candidates[bestIdx].distInv;
            if (distInv != 0.0f) {
                struct LightGridEntry *entry = candidates[bestIdx].entry;
                f32 intensity = entry->range * distInv - 1.0f;
                if (intensity > 0.0f) {
                    f32 factor = intensity;
                    u8 *slot = lightBuf + i * 16;
                    f32 *outSlotDir = (f32 *)slot;
                    f32 *outSlotCol = (f32 *)(slot + 0x40);

                    if (factor > 2.0f) {
                        factor = 2.0f;
                    }

                    outSlotDir[0] = candidates[bestIdx].dir[0];
                    outSlotDir[1] = candidates[bestIdx].dir[1];
                    outSlotDir[2] = candidates[bestIdx].dir[2];
                    outSlotDir[3] = candidates[bestIdx].dir[3];

                    outSlotCol[0] = entry->color[0] * factor;
                    outSlotCol[1] = entry->color[1] * factor;
                    outSlotCol[2] = entry->color[2] * factor;
                    outSlotCol[3] = 0.0f;

                    i++;
                }
            }
        }
    }

    lightBuf[0x90] = (u8)i;
    *(u16 *)(obj + 0x8a) = *(u16 *)(colorSrc + 0xe);
}
