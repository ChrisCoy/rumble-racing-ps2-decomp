/* @orig func_00145050 0x00145050 */
#include "ps2types.h"

/*
 * func_00145050: creates a race car object (2848 bytes) from a spawn record and returns it.
 *
 *   a0 = p: +0 car model (p[0] -> +0 -> +112 bounding geometry: centre +48, half extents +64), +4 body id,
 *        +16 spawn position (written back with the ride height), +32 extra-parts table, +44 driver/slot record
 *        (+198 human flag, +311 car class), +48 / +52 setup records
 * The constructor fills several config records on its stack and hands each one to a factory: collision box
 * (0014FE00), wheel dust emitters (0015E820), three exhaust/spark emitters and four wheel trails (001300D0 +
 * 00134230), two headlights (00173B40) and the shadow (001BF720). Those records are kept at the original's sp
 * offsets (frame_parity: C $sp == original $sp) because the factories read fields this function never writes.
 */

extern void *heap_alloc(s32 size, s32 a1, s32 align);
extern void car_init_suspension(void *obj, u32 setup);
extern void car_init_engine(void *obj, u32 setup2, u32 setup);
extern u32 phys_box_collider_create(void *cfg);
extern void car_init_phys_body(void *obj, u32 setup, u32 box);
extern void phys_collider_query_ground(u32 box, void *pos);
extern u32 skidmark_create(void *cfg);
extern void fx_emitter_load_preset(void *cfg, s32 kind);
extern u32 fx_obj_spawn(void *cfg);
extern void car_fx_spawn_body_pair(void *obj, void *part, void *dst);
extern void car_fx_spawn_attach_pair(void *obj, void *part, void *dst);
extern u32 fx_spark_spawn(void *cfg);
extern u32 fx_mesh_grid_create(void *cfg);
extern void phys_body_init_surface_state(void *obj, s32 flag);

extern u8 D_00228722;

/* Reserved (never allocated, so never saved): GCC's register save area must fit below sp+0x40, where the
 * original's own saves end and its first config record starts. The values pass through untouched. */
register u32 rsv_s4 __asm__("$20");
register u32 rsv_s5 __asm__("$21");
register u32 rsv_s6 __asm__("$22");
register u32 rsv_s7 __asm__("$23");
register u32 rsv_fp __asm__("$30");

/* volatile "move", not "addiu $sp,N" (the frame_parity pass rebases N($sp) offsets); recomputed at each use so
 * GCC keeps no $sp-derived pointers in callee-saved registers */
#define SPB(off)   ({ u8 *p_; p_ = (__typeof__(p_))__builtin_stack_address(); __asm__ volatile("" : "+r"(p_));   /* opaque $sp: no visible N($sp) for frame_parity */ p_ + (off); })
#define SW(off)    (*(u32 *)SPB(off))
#define SF(off)    (*(f32 *)SPB(off))
#define OW(off)    (*(u32 *)(obj + (off)))
#define OF(off)    (*(f32 *)(obj + (off)))
#define CLASS(obj) (*(u8 *)(*(u8 **)((obj) + 2568) + 311))

static inline void vf0_store(void *dst)
{
    f32 *D = (f32 *)dst; /* $vf0 is the constant (0, 0, 0, 1) */
    D[0] = 0.0f; D[1] = 0.0f; D[2] = 0.0f; D[3] = 1.0f;
}

/* emitter record common tail (base = record start) */
static inline void emitter_zero(u32 base)
{
    SW(base + 28) = 0;
    SW(base + 32) = 0;
    SW(base + 36) = 0;
    SW(base + 64) = 0;
    SW(base + 68) = 0;
    SW(base + 72) = 0;
    SW(base + 76) = 0;
}

static inline s32 wants_dust(const u8 *p, const u8 *obj)
{
    return *(u8 *)(*(u8 **)(p + 44) + 198) == 1 ||
           (D_00228722 != 0 && (*(u8 *)(ps2_gp + 0xA87 + ((u32)CLASS(obj) << 3)) & 1));
}

u8 *car_create(u8 *p)
{
    u8 *obj;
    u8 *geom;
    s32 i;
    f32 f, sum;
    u8 tag;

    obj = (u8 *)heap_alloc(2848, 2, 64);
    OW(2568) = *(u32 *)(p + 44);
    OW(2548) = 0;
    OW(2552) = 0;
    if (*(u8 *)(*(u8 **)(p + 44) + 198) == 1) {
        OW(2548) |= 1;
    }
    OW(20) = *(u32 *)p;
    car_init_suspension(obj, *(u32 *)(p + 48));
    car_init_engine(obj, *(u32 *)(p + 52), *(u32 *)(p + 48));

    /* collision box record (sp+0x40): body id, centre, AABB, constants, 8 corners */
    SW(64) = *(u32 *)(p + 4);
    SW(176) = 31;
    geom = *(u8 **)(**(u8 ***)p + 112);
    SF(120) = *(f32 *)(geom + 64);
    SF(124) = *(f32 *)(geom + 68);
    SF(128) = *(f32 *)(geom + 72);
    *(u128 *)SPB(80) = *(u128 *)(geom + 48);
    geom = *(u8 **)(**(u8 ***)p + 112);
    SF(96) = *(f32 *)(geom + 48) - *(f32 *)(geom + 64);
    SF(100) = *(f32 *)(geom + 48) + *(f32 *)(geom + 64);
    SF(104) = SF(84) - 0.800000012f * SF(124);
    SF(108) = SF(84) + 0.800000012f * SF(124);
    SF(112) = *(f32 *)(geom + 56) - *(f32 *)(geom + 72);
    SF(116) = *(f32 *)(geom + 56) + *(f32 *)(geom + 72);
    SW(184) = 0x3A83126FU;
    SW(180) = 0x3F000000U;
    SW(188) = 0x3F9AE148U;
    SW(192) = 0x466A6000U;
    SW(196) = 0x3F000000U;
    SW(200) = 0x3F000000U;
    SW(204) = 0x3EE6B096U;
    SW(208) = 0x41EB9DEAU;
    SW(212) = 0x3F87803DU;
    SW(216) = 0x3F800000U;
    {
        /* corners: (x, y, z) offsets into the AABB at sp+96 (x0, x1, y0, y1, z0, z1) */
        static const u8 cx[8] = { 100, 96, 96, 100, 96, 100, 100, 96 };
        static const u8 cy[8] = { 108, 108, 108, 108, 104, 104, 104, 104 };
        static const u8 cz[8] = { 116, 116, 112, 112, 112, 112, 116, 116 };
        for (i = 0; i < 8; i++) {
            SF(224 + i * 16) = SF(cx[i]);
            SF(228 + i * 16) = SF(cy[i]);
            SF(232 + i * 16) = SF(cz[i]);
            SW(236 + i * 16) = 0x3F800000U;
        }
    }
    OW(16) = phys_box_collider_create(SPB(64));
    car_init_phys_body(obj, *(u32 *)(p + 48), OW(16) + 16);

    /* steering ratio from the wheelbase */
    OW(412) |= 1;
    OW(2524) = 0;
    OW(2528) = 0;
    f = *(f32 *)(*(u8 **)(obj + 124) + 48);
    if (!(f <= 15.769588470458984f)) {
        f = 15.769588470458984f;            /* 0x417C503C */
    } else if (f < 3.75466394f) {
        f = 3.75466394f;            /* 0x40704C6A */
    }
    /* opaque: a clamped (constant) f would let GCC fold the ratio below at compile time with round-to-nearest,
     * the EE FPU rounds toward zero */
    __asm__("" : "+f"(f));
    OW(2532) = 0x41592B76U;         /* 13.573110580444336 */
    if (!(13.573110580444336f <= f)) {
        OF(2536) = 1.0f + (OF(2532) - f) / (15.769588470458984f - f);
    } else {
        OF(2536) = (OF(2532) - 3.75466394f) / (f - 3.75466394f);
    }

    /* ride height = mean wheel radius + 0.0099 */
    sum = 0.0f;
    for (i = 0; i < 4; i++) {
        sum = sum + *(f32 *)(*(u8 **)(obj + 20) + i * 16 + 84);
    }
    OF(2352) = 0.009894374758005142f /* 0x3C221C04 */ + sum / 4.0f;
    *(u32 *)(*(u8 **)(obj + 12) + 240) = 0;
    *(f32 *)(*(u8 **)(obj + 12) + 244) = OF(2352);
    *(u32 *)(*(u8 **)(obj + 12) + 248) = 0;
    *(u32 *)(*(u8 **)(obj + 12) + 252) = 0x3F800000U;
    phys_collider_query_ground(OW(16), p + 16);
    *(f32 *)(p + 20) = *(f32 *)(*(u8 **)(obj + 16) + 120) + 2.0f * OF(432);
    *(u128 *)(*(u8 **)(obj + 12) + 208) = *(u128 *)(p + 16);

    for (i = 0; i < 4; i++) {
        OW(592 + i * 8) = 0;
        OW(596 + i * 8) = 0;
        OW(624 + i * 4) = 0;
        OW(1776 + i * 4) = 0;
        OW(688 + i * 4) = 0;
    }
    OW(2336) = 0;
    OW(2344) = 0xFFFFFFFFU;
    OW(2340) = 0xFFFFFFFFU;
    OW(2348) = 0xFFFFFFFFU;
    OW(2332) = 0;
    OW(2544) = 0x3F800000U;
    OW(1708) = 0;
    OW(2556) = 0;
    OW(2560) = 0;
    OW(2572) = 0;
    OW(2596) = 0;
    OW(2588) = 0;
    OW(2592) = 0;
    OW(2600) = 0;
    OW(2608) = 0x3F800000U;
    OW(2612) = 0;
    OW(2616) = 0;
    OW(2620) = 0;
    OW(2636) = 0;
    OW(2640) = 0;
    OW(2644) = 0;
    OW(2284) = 0;
    OW(2652) = 0;
    OW(2728) = 0x3F800000U;
    OW(2648) = 0;
    OW(2724) = 0;
    obj[2780] = 0;
    OW(2784) = 0;
    obj[2583] = 0;
    OW(2816) = 0;
    OW(2584) = 0;
    OW(2324) = 0;

    tag = *(u8 *)(ps2_gp + 0xA82 + ((u32)CLASS(obj) << 3));
    OF(2720) = *(f32 *)(ps2_gp - 0x6A70 + tag * 28 + 24);
    obj[2580] = 0;
    obj[2581] = 0;
    tag = *(u8 *)(ps2_gp + 0xA82 + ((u32)CLASS(obj) << 3));
    if (tag == 9 || tag == 27 || tag == 33) {
        OW(2548) |= 0x10000;
    }
    OW(4) = 0x139590U;
    OW(8) = 0x143150U;
    OW(0) = 0;

    /* wheel dust emitters (sp+0x160) */
    if (wants_dust(p, obj)) {
        SW(352) = (*(u8 *)(ps2_gp + 0xACF) != 0) ? 100 : 200;
        SW(356) = 8;
        SW(360) = 0x3E000000U;
        for (i = 0; i < 4; i++) {
            SF(364) = OF(448 + i * 4);
            OW(2292 + i * 4) = skidmark_create(SPB(352));
        }
    } else {
        SW(352) = 24;
        SW(356) = 4;
        SW(360) = 0x3E000000U;
        for (i = 0; i < 4; i++) {
            SF(364) = OF(448 + i * 4);
            OW(2292 + i * 4) = 0;
        }
    }
    if (wants_dust(p, obj)) {
        SW(352) = 100;
        SW(356) = 16;
    } else {
        SW(352) = 20;
        SW(356) = 4;
    }
    SW(360) = 0x3D800000U;
    SW(364) = 0x3C800000U;
    OW(2308) = 0;

    /* exhaust emitter (sp+0x170, kind 36) */
    SW(424) = 0x3FAFEDE0U;
    SW(428) = 0x3FC90FDBU;
    SW(408) = 0x3D800000U;
    SW(412) = 0x3FA00000U;
    SW(416) = 0;
    SW(420) = 0x3E200000U;
    emitter_zero(368);
    SW(480) = *(u32 *)(obj + 12) + 160;
    SW(484) = *(u32 *)(obj + 12) + 96;
    SW(488) = *(u32 *)(obj + 12) + 128;
    SW(492) = *(u32 *)(*(u8 **)(obj + 16) + 12);
    SW(380) = 100;
    SW(376) = 0x02000000U;
    SW(384) = 0;
    SW(388) = 0;
    SW(392) = 0;
    SW(496) = 0;
    SW(368) = 0;
    SW(372) = 0;
    SW(448) = 0x3F200000U;
    vf0_store(SPB(464));
    fx_emitter_load_preset(SPB(368), 36);
    OW(2320) = fx_obj_spawn(SPB(368));

    /* spark emitters (sp+0x280 and sp+0x390, kind 37) */
    SW(696) = 0;
    SW(700) = 0x40490FDBU;
    SW(680) = 0;
    SW(684) = 0x3F200000U;
    SW(688) = 0;
    SW(692) = 0x3D800000U;
    emitter_zero(640);
    SW(752) = *(u32 *)(obj + 12) + 160;
    SW(756) = 0;
    SW(760) = 0;
    SW(764) = *(u32 *)(*(u8 **)(obj + 16) + 12);
    SW(652) = 50;
    SW(648) = 0x02080000U;
    SW(656) = 0;
    SW(660) = 0;
    SW(664) = 0;
    SW(768) = 0;
    SW(640) = 0;
    SW(644) = 0;
    SW(720) = 0x3F200000U;
    vf0_store(SPB(736));
    fx_emitter_load_preset(SPB(640), 37);
    OW(2316) = fx_obj_spawn(SPB(640));

    SW(968) = 0;
    SW(972) = 0x40490FDBU;
    SW(952) = 0;
    SW(956) = 0x3F200000U;
    SW(960) = 0;
    SW(964) = 0x3D000000U;
    emitter_zero(912);
    SW(1024) = *(u32 *)(obj + 12) + 160;
    SW(1028) = *(u32 *)(obj + 12) + 96;
    SW(1032) = *(u32 *)(obj + 12) + 128;
    SW(1036) = *(u32 *)(*(u8 **)(obj + 16) + 12);
    SW(924) = 200;
    SW(920) = 0x02000000U;
    SW(928) = 0;
    SW(932) = 0;
    SW(936) = 0;
    SW(1040) = 0;
    SW(912) = 0;
    SW(916) = 0;
    SW(992) = 0x3F200000U;
    vf0_store(SPB(1008));
    fx_emitter_load_preset(SPB(912), 37);
    OW(2312) = fx_obj_spawn(SPB(912));

    /* wheel trails (sp+0x4A0, kind 0) */
    OW(2328) = 0;
    { u128 z_ = { 0, 0 }; *(u128 *)(obj + 1680) = z_; }
    for (i = 0; i < 4; i++) {
        SW(1240) = 0;
        SW(1244) = 0x3EC90FDBU;
        SW(1296) = (u32)obj + 1408 + i * 64;
        SW(1300) = 0;
        SW(1304) = 0;
        SW(1308) = (u32)obj + 624 + i * 4;
        SW(1196) = (*(u8 *)(ps2_gp + 0xACF) != 0) ? 32 : 100;
        SW(1192) = 0x02000000U;
        SW(1240) = 0;
        SW(1244) = 0x40490FDBU;
        SW(1224) = 0;
        SW(1228) = 0;
        SW(1232) = 0;
        SW(1236) = 0x3C800000U;
        emitter_zero(1184);
        SW(1200) = 0;
        SW(1204) = 0;
        SW(1208) = 0;
        SW(1312) = 0;
        SW(1184) = 0;
        SW(1188) = 0;
        SW(1264) = 0x3FF00000U;
        vf0_store(SPB(1280));
        fx_emitter_load_preset(SPB(1184), 0);
        OW(1664 + i * 4) = fx_obj_spawn(SPB(1184));
    }

    /* extra parts */
    if (*(u8 **)(p + 32) != NULL) {
        OW(2400) = *(u32 *)(*(u8 **)(p + 32) + 4);
        OW(2512) = **(u32 **)(p + 32);
        for (i = 0; i < *(s32 *)(obj + 2400); i++) {
            u8 *e = *(u8 **)(p + 32) + i * 12;
            if (*(s32 *)(e + 8) < 2) {
                car_fx_spawn_body_pair(obj, e + 8, obj + 2416 + i * 48);
            } else {
                car_fx_spawn_attach_pair(obj, e + 8, obj + 2416 + i * 48);
            }
        }
    } else {
        OW(2400) = 0;
        OW(2512) = 0;
    }

    /* headlights (sp+0x5B0) */
    SW(1472) = 0x3C800000U;
    SW(1476) = 0x3C19999AU;
    SW(1480) = 0x3DCCCCCDU;
    SW(1484) = 0x3DCCCCCDU;
    SW(1488) = 0x3DCCCCCDU;
    SW(1492) = 0;
    SW(1496) = 0;
    SW(1500) = 0;
    SW(1504) = 0;
    SW(1508) = 0;
    SW(1512) = 0;
    SW(1516) = 0x3DCCCCCDU;
    SW(1520) = 0;
    SW(1524) = 0;
    SW(1528) = 0x3D800000U;
    SW(1532) = 0;
    SW(1536) = 0;
    SW(1540) = 0;
    SW(1544) = 0;
    SW(1548) = 0;
    SW(1552) = 0;
    SW(1556) = 16;
    SW(1560) = *(u32 *)(obj + 12) + 160;
    *(u128 *)SPB(1456) = *(u128 *)(*(u8 **)(obj + 20) + 112);
    OW(2516) = fx_spark_spawn(SPB(1456));
    *(u32 *)(*(u8 **)(obj + 2516) + 104) |= 0x40;
    *(u128 *)SPB(1456) = *(u128 *)(*(u8 **)(obj + 20) + 128);
    OW(2520) = fx_spark_spawn(SPB(1456));
    *(u32 *)(*(u8 **)(obj + 2520) + 104) |= 0x40;

    /* shadow (sp+0x620) */
    if (!(OW(2548) & 0x40000000)) {
        SW(1568) = 0x1C0440U;
        SF(1572) = 1.5f * *(f32 *)(*(u8 **)(obj + 16) + 36);
        SW(1576) = 0x3F860A92U;
        SW(1580) = 0x40060A92U;
        SW(1584) = 0xBFC90FDBU;
        SW(1588) = 0x3FC90FDBU;
        SW(1592) = 5;
        SW(1596) = 19;
        SW(1600) = 0x3F3C28F6U;
        SW(1604) = 0x3EBC28F6U;
        SW(1608) = 0;
        SW(1612) = 0x3F000000U;
        SW(1616) = 0;
        SW(1620) = 0;
        *SPB(1652) = 2;
        SW(1656) = 0xFFFFFFFFU;
        SW(1648) = 1;
        OW(2564) = fx_mesh_grid_create(SPB(1568));
    } else {
        OW(2564) = 0;
    }

    /* model init callback (a0 = obj, a1 = model, f12 = 0) */
    {
        u8 *model = *(u8 **)(obj + 20);
        ((void (*)(void *, void *, f32))*(u32 *)(model + 4))(obj, model, 0.0f);
    }

    /* world position of the body origin: M(+0xA0) * (+0xE0 + +0xF0, 1) -> +0x100 */
    {
        u8 *body = *(u8 **)(obj + 12);
        {
            const f32 *A = (const f32 *)(body + 224), *B = (const f32 *)(body + 240);
            f32 r0 = A[0] + B[0], r1 = A[1] + B[1], r2 = A[2] + B[2], r3 = A[3] + B[3];
            f32 *D = (f32 *)(SPB(1664));
            D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3; /* VU0 vadd.xyzw as FPU math */
        }
    }
    SW(1676) = 0x3F800000U;
    {
        u8 *body = *(u8 **)(obj + 12);
        {   /* VU0 vmulax/vmadday/vmaddaz/vmaddw: d = ((m0*v.x + m1*v.y) + m2*v.z) + m3*v.w */
            const f32 *M = (const f32 *)(body + 160), *V = (const f32 *)SPB(1664);
            f32 *D = (f32 *)(body + 256);
            f32 r0 = ((M[0] * V[0] + M[4] * V[1]) + M[8] * V[2]) + M[12] * V[3];
            f32 r1 = ((M[1] * V[0] + M[5] * V[1]) + M[9] * V[2]) + M[13] * V[3];
            f32 r2 = ((M[2] * V[0] + M[6] * V[1]) + M[10] * V[2]) + M[14] * V[3];
            f32 r3 = ((M[3] * V[0] + M[7] * V[1]) + M[11] * V[2]) + M[15] * V[3];
            D[0] = r0; D[1] = r1; D[2] = r2; D[3] = r3;
        }
    }
    phys_body_init_surface_state(obj, 1);
    OW(28) |= 0x01000000;
    return obj;
}
