/* @orig func_0016DDA0 0x0016DDA0 */
#include "ps2types.h"

typedef f32 Mat4Row[4];  /* row of a 4x4 matrix; pointer param keeps the EABI arg an INT (a0) */

// Note on VU0 / COP2 instructions:
// The original function uses VU0 macro mode instructions (lqc2, vmulax.xyzw, vmadday.xyzw,
// vmaddz.xyzw, vmaddw.xyzw, sqc2) disguised as COP2 instructions in the disassembly
// (which objdump / MIPS disassembler decodes as bbit032 / raw opcodes).
// Specifically:
// 0x16de30 - 0x16de3c: lqc2 vf1..vf4 from matrix in $a0
// 0x16de4c - 0x16de74: loop over 3 vectors transforming columns with COP2
// 0x16de7c - 0x16de90: transform position vector with COP2
// This performs an OBB (oriented bounding box) / AABB collision / overlap test between two objects.
//
// Below is the clean, readable, compilable C implementation of the mathematical logic.

static inline f32 fabsf_custom(f32 x) {
    return __builtin_fabsf(x);
}

/*
 * Checks collision / overlap along 3 axes between two bounding volumes.
 * param_1: 4x4 matrix (transformation from object 1 space to object 2 space)
 * param_2: pointer to object 1 bounding info (flags at 0x64, index at 0x6f, pos/extents)
 * param_3: pointer to object 2 bounding info (flags at 0x64, index at 0x6f, pos/extents)
 */
s32 actor_test_obb_axes(Mat4Row *m, u8 *obj1, u8 *obj2) {
    f32 *p1_pos;
    f32 *p1_ext;
    f32 *p2_pos;
    f32 *p2_ext;
    f32 rot[3][4];
    f32 trans_pos[4];
    s32 i;

    // Resolve obj1 position and extent vectors
    if (*(u32 *)(obj1 + 0x64) & 1) {
        u32 offset = (u32)obj1[0x6f] * 0x10;
        p1_pos = (f32 *)(obj1 + offset + 0x70);
        p1_ext = (f32 *)(obj1 + offset + 0x80);
    } else {
        p1_pos = (f32 *)(obj1 + 0x30);
        p1_ext = (f32 *)(obj1 + 0x40);
    }

    // Resolve obj2 position and extent vectors
    if (*(u32 *)(obj2 + 0x64) & 1) {
        u32 offset = (u32)obj2[0x6f] * 0x10;
        p2_pos = (f32 *)(obj2 + offset + 0x70);
        p2_ext = (f32 *)(obj2 + offset + 0x80);
    } else {
        p2_pos = (f32 *)(obj2 + 0x30);
        p2_ext = (f32 *)(obj2 + 0x40);
    }

    // Transform obj1 extent basis vectors by matrix
    // rot[i] = m * basis_i * ext[i]
    for (i = 0; i < 3; i++) {
        f32 ext = p1_ext[i];
        rot[i][0] = m[i][0] * ext;
        rot[i][1] = m[i][1] * ext;
        rot[i][2] = m[i][2] * ext;
    }

    // Transform obj1 position: trans_pos = m * p1_pos
    trans_pos[0] = m[0][0] * p1_pos[0] + m[1][0] * p1_pos[1] + m[2][0] * p1_pos[2] + m[3][0] * p1_pos[3];
    trans_pos[1] = m[0][1] * p1_pos[0] + m[1][1] * p1_pos[1] + m[2][1] * p1_pos[2] + m[3][1] * p1_pos[3];
    trans_pos[2] = m[0][2] * p1_pos[0] + m[1][2] * p1_pos[1] + m[2][2] * p1_pos[2] + m[3][2] * p1_pos[3];

    // Axis 0 test
    {
        f32 r = fabsf_custom(rot[2][0]) + (fabsf_custom(rot[0][0]) + fabsf_custom(rot[1][0]));
        f32 d = p2_pos[0] - p2_ext[0];
        f32 sum = p2_pos[0] + p2_ext[0];
        if (trans_pos[0] + r <= d)
            return 0;
        if (trans_pos[0] - r >= sum)
            return 0;
    }

    // Axis 1 test
    {
        f32 r = fabsf_custom(rot[2][1]) + (fabsf_custom(rot[0][1]) + fabsf_custom(rot[1][1]));
        f32 d = p2_pos[1] - p2_ext[1];
        f32 sum = p2_pos[1] + p2_ext[1];
        if (trans_pos[1] + r <= d)
            return 0;
        if (trans_pos[1] - r >= sum)
            return 0;
    }

    // Axis 2 test
    {
        f32 r = fabsf_custom(rot[2][2]) + (fabsf_custom(rot[0][2]) + fabsf_custom(rot[1][2]));
        f32 d = p2_pos[2] - p2_ext[2];
        f32 sum = p2_pos[2] + p2_ext[2];
        if (trans_pos[2] + r <= d)
            return 0;
        if (trans_pos[2] - r >= sum)
            return 0;
    }

    return 1;
}
