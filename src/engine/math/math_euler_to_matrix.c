/* @orig func_00121780 0x00121780 */
#include "ps2types.h"

extern const f32 *D_001F2044;

/* Callee-saved registers the original spills: reserved, so GCC never uses them and they hold the caller's values. */
register f32 r_f20 __asm__("$f20");
register f32 r_f21 __asm__("$f21");
register f32 rsv_f22 __asm__("$f22");
register f32 rsv_f23 __asm__("$f23");
register f32 rsv_f24 __asm__("$f24");
register f32 rsv_f25 __asm__("$f25");
register u64 r_s0 __asm__("$16");
register u64 r_s1 __asm__("$17");
register u64 r_s2 __asm__("$18");
register u64 r_s3 __asm__("$19");
register u64 r_s4 __asm__("$20");
register u64 r_s5 __asm__("$21");
register u64 r_s6 __asm__("$22");
register u64 r_ra __asm__("$31");   /* leaf function: GCC neither saves nor changes it */

/* The original's whole 0xC0-byte frame. Its remains are read later as part of a partly uninitialised stack matrix
 * (00168580 -> 001F0B00 / DMA buffer: tree 001C6A90, 00191A80), so every slot must hold what the original leaves. */
typedef struct {
    f32 f20, f21;          /* 0x00 */
    u32 pad08[2];
    u64 s[7][2];           /* 0x10: s0..s6 (sq) */
    u64 ra, ra_hi;         /* 0x80 */
    f32 vx[4];             /* 0x90: (sx, 0, cx, 0) -> vf5 */
    f32 vy[4];             /* 0xA0: (0, cy, sy, 0) -> vf6 */
    f32 vz[4];             /* 0xB0: (cz, sz, 0, 0) -> vf7 */
} Frame_121780;

void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, f32 *out)
{
    union { u32 u; f32 f; } k;
    const f32 *tbl = D_001F2044;
    s32 ix, iy, iz;
    f32 sx, cx, sy, cy, sz, cz;
    f32 v15x, v15z, v16x, v16y, v16z;
    Frame_121780 fr;

    fr.s[0][0] = r_s0;
    fr.s[0][1] = 0;
    fr.s[1][0] = r_s1;
    fr.s[1][1] = 0;
    fr.s[2][0] = r_s2;
    fr.s[2][1] = 0;
    fr.s[3][0] = r_s3;
    fr.s[3][1] = 0;
    fr.s[4][0] = r_s4;
    fr.s[4][1] = 0;
    fr.s[5][0] = r_s5;
    fr.s[5][1] = 0;
    fr.s[6][0] = r_s6;
    fr.s[6][1] = 0;
    fr.ra = r_ra;
    fr.ra_hi = 0;
    fr.vx[1] = 0.0f;
    fr.vx[3] = 0.0f;
    fr.vy[0] = 0.0f;
    fr.vy[3] = 0.0f;
    fr.vz[2] = 0.0f;
    fr.vz[3] = 0.0f;

    k.u = 0x4522f983u; /* 16384 / (2*pi) */
    ix = (s32)(k.f * rx);
    iy = (s32)(k.f * ry);
    iz = (s32)(k.f * rz);

    sx = tbl[ix & 0x3fff];
    cx = tbl[(ix + 0x1000) & 0x3fff];
    sy = tbl[iy & 0x3fff];
    cy = tbl[(iy + 0x1000) & 0x3fff];
    sz = tbl[iz & 0x3fff];
    cz = tbl[(iz + 0x1000) & 0x3fff];

    fr.vx[0] = sx;
    fr.vx[2] = cx;
    fr.vy[1] = cy;
    fr.vy[2] = sy;
    fr.vz[0] = cz;
    fr.vz[1] = sz;

    /* Mirrors VU0 microprogram 0x2C0 term by term (vf5=(sx,0,cx), vf6=(0,cy,sy), vf7=(cz,sz,0), vf8=(0,1,0)):
       every lane is a MULA + MADD/MSUB pair, so the zero lanes take part and decide the sign of zero results. */
    const f32 z = 0.0f;
    v15x = z + cx;                    /* ADDz.x vf15, vf0, vf5 */
    v15z = z - sx;                    /* SUBx.z vf15, vf0, vf5 */
    v16x = sx * sy + z * cy;          /* MULAz + MADDy (vf8.x = 0) */
    v16y = z * sy + cy;               /* vf5.y = 0, vf8.y = 1 */
    v16z = cx * sy + z * cy;

    out[0] = v15x * cz + v16x * sz;   /* vf25 = vf15*cz + vf16*sz */
    out[1] = z * cz + v16y * sz;
    out[2] = v15z * cz + v16z * sz;
    out[3] = 0.0f;

    out[4] = v16x * cz - v15x * sz;   /* vf26 = vf16*cz - vf15*sz */
    out[5] = v16y * cz - z * sz;
    out[6] = v16z * cz - v15z * sz;
    out[7] = 0.0f;

    out[8] = sx * cy - z * sy;        /* vf27 = vf5*cy - vf8*sy */
    out[9] = z * cy - sy;
    out[10] = cx * cy - z * sy;
    out[11] = 0.0f;
    /* The original's rows are still in vf25..vf27 when it returns (sqc2 $vf25/26/27). 001B4EA0 later stores the untouched
     * .y/.w lanes of vf24..vf27 (tree 00191A80, 001B4EA0 -> 008E5FF4..), so hand them over as they are. */
    __asm__ volatile("lqc2 $vf25,0(%0)\n\tlqc2 $vf26,16(%0)\n\tlqc2 $vf27,32(%0)" : : "r"(out) : "memory");
    /* Float spills last: in the prologue gcc_stack.spill_parity would zero their 16-byte chunks, whose upper bytes the
     * original leaves untouched. */
    __asm__ volatile("" : : : "memory");
    fr.f20 = r_f20;
    fr.f21 = r_f21;
    __asm__ volatile("" : : "m"(fr));   /* the frame's contents outlive the call */
}
