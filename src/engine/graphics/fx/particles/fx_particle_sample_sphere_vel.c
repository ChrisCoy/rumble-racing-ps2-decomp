/* @orig func_00130C30 0x00130C30 */
#include "ps2types.h"

/* Callee prototypes */
extern s32 math_rand_next_a(void);

/* External data */
extern f32 *D_001F2044; /* Sine/Cosine lookup table via $gp offset */

/* Structure representing input parameters */
struct Param130C30 {
    u8 pad0[12];
    u32 flags;          /* 0x0C */
    u8 pad10[144];      /* 0x10 .. 0x9F */
    f32 minRadius;      /* 0xA0 */
    f32 maxRadius;      /* 0xA4 */
    f32 minElevation;   /* 0xA8 */
    f32 maxElevation;   /* 0xAC */
    f32 minAzimuth;     /* 0xB0 */
    f32 maxAzimuth;     /* 0xB4 */
};

struct Vec4 {
    f32 x, y, z, w;
};

struct Matrix4x4 {
    struct Vec4 row[4];
};

/**
 * func_00130C30 - Generates randomized 3D coordinate vectors based on spherical bounds,
 * with optional transformation and offset.
 *
 * Notice: Uses VU0/COP2 macro instructions (lqc2, sqc2, vadd, vmul, vmadd) for 
 * vector transformation at the tail end.
 */
void fx_particle_sample_sphere_vel(struct Param130C30 *params, struct Matrix4x4 *matrix, struct Vec4 *offset, struct Vec4 *outVec1, struct Vec4 *outVec2) {
    u32 randVal1;
    u32 randVal2;
    f32 r, elev, azim;
    f32 diffElev, diffRadius, diffAzim;
    f32 randFrac;
    u32 sinTableIdx;
    f32 cosAzim, sinAzim;
    f32 cosElev, sinElev;
    f32 rCosElev, elevCosAzim;
    union {
        u32 u;
        f32 f;
    } conv;

    randVal1 = (u32)math_rand_next_a();

    diffElev = params->maxElevation - params->minElevation;
    diffRadius = params->maxRadius - params->minRadius;
    diffAzim = params->maxAzimuth - params->minAzimuth;

    r = params->maxRadius;
    if (diffRadius > 0.0f) {
        conv.u = ((randVal1 << 9) >> 9) | 0x3F800000;
        randFrac = conv.f - 1.0f;
        r = params->minRadius + diffRadius * randFrac;
    }

    /* Extract second pseudo-random float in [0, 1) from randVal1 */
    conv.u = ((((randVal1 >> 16) | (randVal1 << 16)) << 9) >> 9) | 0x3F800000;
    randFrac = conv.f - 1.0f;

    if (params->flags & 0x08000000) {
        randFrac = sqrtf(randFrac);
    }

    if (diffElev > 0.0f) {
        elev = params->minElevation + diffElev * randFrac;
    } else {
        elev = params->maxElevation;
    }

    randVal2 = (u32)math_rand_next_a();

    conv.u = ((randVal2 << 9) >> 9) | 0x3F800000;
    randFrac = conv.f - 1.0f;

    /* 2 * PI = 6.2831855f (0x40C90FDB), LUT scale = 2607.5945f (0x4522F983) */
    sinTableIdx = (u32)(s32)(randFrac * 6.2831855f * 2607.5945f);

    sinElev = *(f32 *)((u32)D_001F2044 + ((sinTableIdx & 0x3FFF) << 2));
    cosElev = *(f32 *)((u32)D_001F2044 + (((sinTableIdx + 0x1000) & 0x3FFF) << 2));

    if (diffAzim > 0.0f) {
        conv.u = (((((randVal2 >> 16) | (randVal2 << 16)) << 9) >> 9) | 0x3F800000);
        randFrac = conv.f - 1.0f;
        azim = params->minAzimuth + diffAzim * randFrac;
    } else {
        azim = params->maxAzimuth;
    }

    sinTableIdx = (u32)(s32)(azim * 2607.5945f);
    sinAzim = *(f32 *)((u32)D_001F2044 + ((sinTableIdx & 0x3FFF) << 2));
    cosAzim = *(f32 *)((u32)D_001F2044 + (((sinTableIdx + 0x1000) & 0x3FFF) << 2));

    elevCosAzim = elev * cosAzim;
    rCosElev = r * cosAzim;

    outVec1->x = elevCosAzim * cosElev;
    outVec1->y = elev * sinAzim;
    outVec1->z = elevCosAzim * sinElev;
    outVec1->w = 1.0f;

    outVec2->x = rCosElev * cosElev;
    outVec2->y = r * sinAzim;
    outVec2->z = rCosElev * sinElev;
    outVec2->w = 0.0f;

    if (offset != 0) {
        ps2_vadd4((f32 *)outVec2, (const f32 *)offset, (const f32 *)outVec2);
    }

    if (matrix != 0) {
        /* VU0: xyz = rows0..2 * v.xyz (vmula/vmadda/vmadd), w kept (vmove.w) */
        f32 w1 = outVec1->w, w2 = outVec2->w;
        ps2_vmul_mat3x4_v4((f32 *)outVec1, (const f32 *)matrix, (const f32 *)outVec1);
        outVec1->w = w1;
        ps2_vmul_mat3x4_v4((f32 *)outVec2, (const f32 *)matrix, (const f32 *)outVec2);
        outVec2->w = w2;
    }
}
