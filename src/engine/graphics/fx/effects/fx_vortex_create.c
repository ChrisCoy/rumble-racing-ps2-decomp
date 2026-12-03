/* @orig func_001705A0 0x001705A0 */
#include "ps2types.h"

struct Node;
extern struct Node *res_find(s32 key1, s32 key2);
extern void fx_emitter_desc_init(u32 *obj, u32 param2, u32 param3);
extern void *heap_alloc(u32 size, u32 param2, u32 param3);
extern void heap_free(void *ptr);
extern void obf_node_set_flags(u32 param1, u32 param2, u32 param3);
extern void fx_emitter_desc_init_cone(void *stack_obj, u32 param2, void *matrix, void *handle, f32 f12, f32 f13, f32 f14, f32 f15);
extern void *fx_emitter_desc_init_rain(void *stack_obj, u32 param2, void *matrix);
extern void fx_emitter_spawn_particles(void *obj, u32 param2, void *param3, u32 param4, u32 param5);
extern void *fx_obj_spawn(void *stack_obj);
extern void *fx_o3d_ring_create(u32 id1, u32 id2);
extern void render_obj_init(void *obj, void *sub, u32 flags);
extern void fx_vortex_destroy(void *obj);

extern void *D_001F26E0;
extern u8 D_001E9700[];

/* The original never touches s4..s8 / $f20+ (callees spill whatever they hold; keeping GCC off them also keeps
   this frame below the in-place struct at $sp+80). */
register u32 __res_s4 __asm__("$20");
register u32 __res_s5 __asm__("$21");
register u32 __res_s6 __asm__("$22");
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f20 __asm__("$f20");
register f32 __res_f21 __asm__("$f21");
register f32 __res_f22 __asm__("$f22");
register f32 __res_f23 __asm__("$f23");
register f32 __res_f24 __asm__("$f24");
register f32 __res_f25 __asm__("$f25");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

#define F32U(x) ((union { u32 u; f32 f; }){ .u = (x) }).f

/*
 * func_001705A0: creates the 0x360-byte "light/flare rig" object (4 sub-meshes, a root emitter and two optional
 * child emitters) and makes it the current one (D_001F26E0).
 *
 * Stack/register fidelity (deeper original code reads stale stack and spilled callee-saved registers):
 *  - the emitter description is the original's sp+80 (0x60 bytes) with the position at sp+176; this C frame
 *    holds only register saves and frame_parity grows it to 352 at the top, so $sp+80 is untouched padding;
 *  - s0..s3 hold the same values as in the original at every call (s3 = param1, s1 = obj, s0 = param3 / i / h1,
 *    s2 = param2 / mesh / h2).
 */
void *fx_vortex_create(void *param1, u8 param2, u128 *param3) {
    register u32 rs3 __asm__("$19") = (u32)param1;
    register u32 rs2 __asm__("$18") = (u32)param2;
    register u32 rs0 __asm__("$16") = (u32)param3;
    register u8 *obj __asm__("$17");
    u32 *stack_obj;   /* = $sp+80 */
    u32 *stack_b0;    /* = $sp+176 */
#define PIN023() __asm__ volatile("" :: "r"(rs0), "r"(rs2), "r"(rs3))
#define PIN0123() __asm__ volatile("" :: "r"(rs0), "r"(obj), "r"(rs2), "r"(rs3))
#define VF0_TO_B0() do { stack_b0[0] = 0; stack_b0[1] = 0; stack_b0[2] = 0; stack_b0[3] = 0x3F800000; } while (0)

    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); stack_obj = (__typeof__(stack_obj))(sb_ + 80); }   /* opaque $sp + 80 */
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); stack_b0 = (__typeof__(stack_b0))(sb_ + 176); }   /* opaque $sp + 176 */

    if (D_001F26E0 != NULL) {
        PIN023();
        fx_vortex_destroy(D_001F26E0);
        D_001F26E0 = NULL;
    }
    PIN023();
    obj = (u8 *)heap_alloc(0x360, 2, 0x40);
    if (obj == NULL) {
        return NULL;
    }

    /* identity matrix at obj+0x10 (row 3 is then replaced by *param3) */
    *(u32 *)(obj + 0x10) = 0x3F800000; *(u32 *)(obj + 0x14) = 0; *(u32 *)(obj + 0x18) = 0; *(u32 *)(obj + 0x1C) = 0;
    *(u32 *)(obj + 0x20) = 0; *(u32 *)(obj + 0x24) = 0x3F800000; *(u32 *)(obj + 0x28) = 0; *(u32 *)(obj + 0x2C) = 0;
    *(u32 *)(obj + 0x30) = 0; *(u32 *)(obj + 0x34) = 0; *(u32 *)(obj + 0x38) = 0x3F800000; *(u32 *)(obj + 0x3C) = 0;
    *(u32 *)(obj + 0x40) = 0; *(u32 *)(obj + 0x44) = 0; *(u32 *)(obj + 0x48) = 0; *(u32 *)(obj + 0x4C) = 0x3F800000;
    *(u128 *)(obj + 0x90) = *(const u128 *)rs0;
    *(u128 *)(obj + 0x40) = *(const u128 *)rs0;
    *(void **)(obj + 0x50) = (void *)rs3;
    if (*(void **)(obj + 0x50) != NULL) {
        *(u32 *)((u8 *)*(void **)(obj + 0x50) + 0x1C) |= 1;
    }
    *(u8 *)(obj + 0x64) = (u8)rs2;

    for (rs0 = 0; rs0 < 4; rs0++) {
        PIN0123();
        rs2 = *(u32 *)res_find(0x6F336420, rs0 + 0x1389);
        PIN0123();
        obf_node_set_flags(*(u32 *)(rs2 + 0x10), 0x10, 1);
        PIN0123();
        render_obj_init(obj + rs0 * 0x90 + 0x100, (void *)rs2, 0);
        *(u32 *)(obj + rs0 * 4 + 0x350) = 0;
        *(u8 *)(obj + rs0 * 0x90 + 0x188) = 0;
    }

    *(u32 *)(obj + 0x340) = 0x4116CBE4;   /* 3*pi */
    *(u32 *)(obj + 0x344) = 0x40490FDB;   /* pi */
    *(u32 *)(obj + 0x348) = 0x3FC90FDB;   /* pi/2 */
    *(u32 *)(obj + 0x34C) = 0x3E860A92;   /* pi/12 */

    PIN0123();
    fx_emitter_desc_init_rain(stack_obj, 0x1F, obj + 0x10);
    VF0_TO_B0();
    PIN0123();
    *(void **)(obj + 0x54) = fx_obj_spawn(stack_obj);
    if (*(void **)(obj + 0x54) == NULL) {
        *(u32 *)(obj + 0x58) = 0;
        *(u32 *)(obj + 0x5C) = 0;
    } else {
        void *h1;
        PIN0123();
        h1 = fx_o3d_ring_create(0x13BA, 0x13C9);
        rs0 = (u32)h1;   /* the original moves h1 to s0 in the second call's delay slot */
        PIN0123();
        rs2 = (u32)fx_o3d_ring_create(0x13BA, 0x13C9);
        if (rs0 == 0) {
            *(u32 *)(obj + 0x58) = 0;
        } else {
            PIN0123();
            fx_emitter_desc_init_cone(stack_obj, 0x20, obj + 0x10, (void *)rs0,
                          F32U(0x40C80000), F32U(0x3EC90FDB), F32U(0x3FC90FDB), F32U(0x40490FDB));
            stack_b0[0x1C / 4] = *(u32 *)(obj + 0x54) + 0x110;
            VF0_TO_B0();
            PIN0123();
            *(void **)(obj + 0x58) = fx_obj_spawn(stack_obj);
            if (*(void **)(obj + 0x58) == NULL) {
                PIN0123();
                heap_free((void *)rs0);
            } else {
                PIN0123();
                fx_emitter_spawn_particles(*(void **)(obj + 0x58), 0x20, D_001E9700, 0, 0x10);
            }
        }
        if (rs2 != 0) {
            PIN0123();
            fx_emitter_desc_init_cone(stack_obj, 0x20, obj + 0x10, (void *)rs2,
                          F32U(0x413E0000), F32U(0x3F490FDB), F32U(0x3F96CBE4), F32U(0x3FC90FDB));
            stack_b0[0x1C / 4] = *(u32 *)(obj + 0x54) + 0x110;
            VF0_TO_B0();
            PIN0123();
            *(void **)(obj + 0x5C) = fx_obj_spawn(stack_obj);
            if (*(void **)(obj + 0x5C) == NULL) {
                PIN0123();
                heap_free((void *)rs2);
            } else {
                PIN0123();
                fx_emitter_spawn_particles(*(void **)(obj + 0x5C), 0x20, D_001E9700, 0, 0x18);
            }
        }
    }

    PIN0123();
    fx_emitter_desc_init(stack_obj, (u32)-2, (u32)(obj + 0x10));
    VF0_TO_B0();
    *(u32 *)(obj + 0x60) = 0;
    if (*(void **)(obj + 0x58) != NULL) {
        *(u32 *)((u8 *)*(void **)(obj + 0x58) + 0x0C) |= 0x1000000;
    }
    if (*(void **)(obj + 0x5C) != NULL) {
        *(u32 *)((u8 *)*(void **)(obj + 0x5C) + 0x0C) |= 0x1000000;
    }
    if (*(void **)(obj + 0x54) != NULL) {
        *(u32 *)((u8 *)*(void **)(obj + 0x54) + 0x0C) |= 0x1000000;
    }
    *(u32 *)(obj + 0xA0) = 0xBF200000;   /* -0.625 */
    *(u32 *)(obj + 0xA4) = 0;
    *(u32 *)(obj + 0xA8) = 0;
    *(u32 *)(obj + 0xAC) = 0;
    *(u32 *)(obj + 0xDC) = 0x40FA0000;   /* 7.8125 */
    *(u32 *)(obj + 0x74) = 0x400C0000;   /* 2.1875 */
    *(u32 *)(obj + 0x78) = 0x3FA00000;   /* 1.25 */
    *(u32 *)(obj + 0x7C) = 0;
    *(u32 *)(obj + 0xE0) = 0x40960000;   /* 4.6875 */
    *(u128 *)(obj + 0xB0) = (u128){0, 0};
    *(u128 *)(obj + 0xC0) = (u128){0, 0};
    *(u32 *)(obj + 0xE4) = 0x40480000;   /* 3.125 */
    *(u32 *)(obj + 0xE8) = 0x40200000;   /* 2.5 */
    *(u32 *)(obj + 0xEC) = 0x3EA00000;   /* 0.3125 */
    *(u32 *)(obj + 0xF0) = 0x40100000;   /* 2.25 */
    *(u32 *)(obj + 0x70) = 0;
    *(u32 *)(obj + 0x00) = 0;
    *(u32 *)(obj + 0xD0) = 0;
    *(u32 *)(obj + 0xD4) = 0;
    *(u32 *)(obj + 0xD8) = 0;
    *(u32 *)(obj + 0x68) = 0x40400000;   /* 3.0 */
    D_001F26E0 = obj;
    return obj;
}
