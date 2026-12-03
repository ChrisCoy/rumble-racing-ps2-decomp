/* @orig func_00162670 0x00162670 */
#include "ps2types.h"

/**
 * track_query_ground - query the track collision grid at `pos` for ground height, normal, and polygon info.
 *
 * Looks up the cell in D_001F1EBC->world, tests candidate quads via track_point_in_quad, evaluates
 * height and normal via track_tri_height_normal, and returns the ground Y coordinate.
 * Note: preserves exact callee-saved register layout (frame 0xE0) because downstream code copies
 * stack leftovers.
 * 44 callers.
 * @orig func_00162670
 */

/*
 * Callee declarations
 */
extern s32 track_point_in_quad(void *poly, s32 vertices, f32 *pos); /* func_001623A0 */
extern f32 track_tri_height_normal(void *v0, void *v1, void *v2, f32 *pos, f32 *normal); /* func_00162450 */

/*
 * Global structure reference
 */
extern struct {
    u8 pad[0xc];
    struct {
        u8 pad0[0x10];
        u16 width;          /* 0x10 */
        u16 height;         /* 0x12 */
        u8 pad1[0xc];
        f32 minX;           /* 0x20 */
        f32 pad2;           /* 0x24 */
        f32 minZ;           /* 0x28 */
        u8 pad3[0x14];
        u32 vertices;       /* 0x40 */
        u8 pad4[0x4];
        u32 polys;          /* 0x48 */
        u8 pad5[0x4];
        u16 *grid[];        /* 0x50 */
    } *world;
} *D_001F1EBC;   /* lw $v0, 0x7cc($gp): the global HOLDS A POINTER; world = *(ptr + 0xc) */

/* Out of line: inlined at -O1 its temporaries become stack spills (no free s register) and grow the frame. */
static __attribute__((noinline)) void normalize3(f32 *n)
{
    f32 nx = n[0], ny = n[1], nz = n[2];
    f32 lsq = (nx * nx + ny * ny) + nz * nz;
    f32 inv = ps2_rsqrtf_rz(lsq);
    n[0] = nx * inv;
    n[1] = ny * inv;
    n[2] = nz * inv;
    n[3] = 0.0f;
}

/* Reserved: GCC never allocates or saves them; they hold the original's variables and are saved in its layout (frame 0xE0:
 * f20/f21 at sp+0/+4, s0..s8 at 0x10..0x9F). 001195E0
 * later copies these never-initialised bytes to the heap (tree 00146F50). */
register u64 r_s0 __asm__("$16");
register u64 r_s1 __asm__("$17");
register u64 r_s2 __asm__("$18");
register u64 r_s3 __asm__("$19");
register u64 r_s4 __asm__("$20");
register u64 r_s5 __asm__("$21");
register u64 r_s6 __asm__("$22");
register u64 r_s7 __asm__("$23");
register u64 r_s8 __asm__("$30");
register f32 r_f20 __asm__("$f20");
register f32 r_f21 __asm__("$f21");

/*
 * func_00162670
 *
 * Collision test against terrain / polygons at a given 3D position.
 * Returns the height (Y) at the point of collision, or -65536.0f on miss.
 * Also calculates surface normal vector at outNormal if requested.
 */
f32 track_query_ground(u16 **pLastPoly_arg, f32 *pos_arg, f32 *outNormal_arg)
{
    volatile u64 save[20];
    f32 curDist;
    volatile f32 normAbove[4] __attribute__((aligned(16)));
    volatile f32 normBelow[4] __attribute__((aligned(16)));   /* volatile: kept in memory, not split into $f22+ */
    u16 *polyBelow;
    s32 gridX;
    s32 gridZ;

    ((volatile f32 *)save)[1] = r_f21;
    ((volatile f32 *)save)[0] = r_f20;
    save[2] = r_s0;
    save[3] = 0;
    save[4] = r_s1;
    save[5] = 0;
    save[6] = r_s2;
    save[7] = 0;
    save[8] = r_s3;
    save[9] = 0;
    save[10] = r_s4;
    save[11] = 0;
    save[12] = r_s5;
    save[13] = 0;
    save[14] = r_s6;
    save[15] = 0;
    save[16] = r_s7;
    save[17] = 0;
    save[18] = r_s8;
    save[19] = 0;
#define U64(p)     ((u64)(s64)(s32)(p))
#define outNormal  ((f32 *)(u32)r_s0)
#define pos        ((f32 *)(u32)r_s1)
#define vertices   ((u32)r_s2)
#define count      ((s32)r_s3)
#define poly       ((u16 *)(u32)r_s4)
#define polys      ((u32)r_s5)
#define cellList   ((u16 *)(u32)r_s6)
#define pLastPoly  ((u16 **)(u32)r_s7)
#define polyAbove  ((u16 *)(u32)r_s8)
#define maxBelow   r_f20
#define minAbove   r_f21
    r_s7 = U64(pLastPoly_arg);
    r_s1 = U64(pos_arg);
    r_s0 = U64(outNormal_arg);

    r_s3 = U64(D_001F1EBC->world);
    r_s2 = U64(*(u32 *)((u32)r_s3 + 0x40));   /* world->vertices */

    if (pLastPoly != NULL) {
        r_s4 = U64(*pLastPoly);
        if (poly != NULL && (poly[7] & 1) == 0) {
            s32 res = track_point_in_quad(poly, vertices, pos);
            if (res != 0) {
                if (res == 1) {
                    curDist = track_tri_height_normal((u8 *)vertices + ((u32)poly[0] << 4),
                                            (u8 *)vertices + ((u32)poly[1] << 4),
                                            (u8 *)vertices + ((u32)poly[3] << 4),
                                            pos, outNormal);
                } else {
                    curDist = track_tri_height_normal((u8 *)vertices + ((u32)poly[1] << 4),
                                            (u8 *)vertices + ((u32)poly[2] << 4),
                                            (u8 *)vertices + ((u32)poly[3] << 4),
                                            pos, outNormal);
                }
                goto normalize_normal;
            }
        }
    }

    gridX = (s32)(pos[0] - D_001F1EBC->world->minX);
    gridZ = (s32)(pos[2] - D_001F1EBC->world->minZ);

    if (gridX >= 0 && gridX < (s32)(u32)D_001F1EBC->world->width &&
        gridZ >= 0 && gridZ < (s32)(u32)D_001F1EBC->world->height)
    {
        u16 *cell = *(u16 **)((u8 *)&D_001F1EBC->world->grid + ((gridX + (u32)D_001F1EBC->world->width * gridZ) << 2));
        if (cell != NULL) {
            r_s5 = U64(*(u32 *)((u32)r_s3 + 0x48));   /* world->polys */
            r_s6 = U64((u8 *)cell + 2);
            r_s3 = (u64)*(u8 *)cell;
            maxBelow = -65536.0f;
            minAbove = 65536.0f;

            while (count > 0) {
                r_s3 = U64(count - 1);
                r_s4 = U64(polys + ((u32)*cellList << 4));
                r_s6 = U64(cellList + 1);

                s32 res = track_point_in_quad(poly, vertices, pos);
                if (res != 0) {
                    if (res == 1) {
                        curDist = track_tri_height_normal((u8 *)vertices + ((u32)poly[0] << 4),
                                                (u8 *)vertices + ((u32)poly[1] << 4),
                                                (u8 *)vertices + ((u32)poly[3] << 4),
                                                pos, outNormal);
                    } else {
                        curDist = track_tri_height_normal((u8 *)vertices + ((u32)poly[1] << 4),
                                                (u8 *)vertices + ((u32)poly[2] << 4),
                                                (u8 *)vertices + ((u32)poly[3] << 4),
                                                pos, outNormal);
                    }

                    if ((poly[7] & 1) == 0) {
                        goto update_last_poly;
                    }

                    if (curDist <= pos[1]) {
                        if (curDist > maxBelow) {
                            maxBelow = curDist;
                            polyBelow = poly;
                            if (outNormal != NULL) {
                                normBelow[0] = outNormal[0];
                                normBelow[1] = outNormal[1];
                                normBelow[2] = outNormal[2];
                                normBelow[3] = outNormal[3];
                            }
                        }
                    } else {
                        if (curDist < minAbove) {
                            minAbove = curDist;
                            r_s8 = r_s4;
                            if (outNormal != NULL) {
                                normAbove[0] = outNormal[0];
                                normAbove[1] = outNormal[1];
                                normAbove[2] = outNormal[2];
                                normAbove[3] = outNormal[3];
                            }
                        }
                    }
                }
            }

            if (maxBelow != -65536.0f || minAbove != 65536.0f) {
                if (maxBelow == -65536.0f) {
                    curDist = minAbove;
                    r_s4 = r_s8;
                    if (outNormal != NULL) {
                        outNormal[0] = normAbove[0];
                        outNormal[1] = normAbove[1];
                        outNormal[2] = normAbove[2];
                        outNormal[3] = normAbove[3];
                    }
                } else if (minAbove == 65536.0f) {
                    curDist = maxBelow;
                    r_s4 = U64(polyBelow);
                    if (outNormal != NULL) {
                        outNormal[0] = normBelow[0];
                        outNormal[1] = normBelow[1];
                        outNormal[2] = normBelow[2];
                        outNormal[3] = normBelow[3];
                    }
                } else if ((minAbove - maxBelow) < 0.75f || (minAbove - 0.125f) < pos[1]) {
                    curDist = minAbove;
                    r_s4 = r_s8;
                    if (outNormal != NULL) {
                        outNormal[0] = normAbove[0];
                        outNormal[1] = normAbove[1];
                        outNormal[2] = normAbove[2];
                        outNormal[3] = normAbove[3];
                    }
                } else {
                    curDist = maxBelow;
                    r_s4 = U64(polyBelow);
                    if (outNormal != NULL) {
                        outNormal[0] = normBelow[0];
                        outNormal[1] = normBelow[1];
                        outNormal[2] = normBelow[2];
                        outNormal[3] = normBelow[3];
                    }
                }

update_last_poly:
                if (pLastPoly != NULL) {
                    *pLastPoly = poly;
                }
                goto normalize_normal;
            }
        }
    }

    if (outNormal != NULL) {
        outNormal[0] = 0.0f;
        outNormal[1] = 1.0f;
        outNormal[2] = 0.0f;
        outNormal[3] = 0.0f;
    }

    if (pLastPoly != NULL) {
        *pLastPoly = NULL;
    }

    curDist = -65536.0f;
    goto done;

normalize_normal:
    if (outNormal != NULL) {
        normalize3(outNormal);
    }

done:
    r_f20 = ((volatile f32 *)save)[0];
    r_f21 = ((volatile f32 *)save)[1];
    r_s0 = save[2];
    r_s1 = save[4];
    r_s2 = save[6];
    r_s3 = save[8];
    r_s4 = save[10];
    r_s5 = save[12];
    r_s6 = save[14];
    r_s7 = save[16];
    r_s8 = save[18];
    return curDist;
#undef U64
#undef outNormal
#undef pos
#undef vertices
#undef count
#undef poly
#undef polys
#undef cellList
#undef pLastPoly
#undef polyAbove
#undef maxBelow
#undef minAbove
}
