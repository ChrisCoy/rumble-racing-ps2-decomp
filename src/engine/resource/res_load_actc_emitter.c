/* @orig func_0012F6D0 0x0012F6D0 */
#include "ps2types.h"

/* Forward declarations */
extern u8 *res_chunk_data(u8 *base, u32 size, u32 id, u32 type);
extern s32 math_rand_next_a(void);
/* EABI: a0=out, a1=id, a2=sub_id, f12..f16 = floats. Callee is naked asm and should be typed (IIIFFFFF) so an adapter is generated. */
extern void fx_emitter_desc_init_burst(void *out, s32 id, s32 sub_id, f32 f12, f32 f13, f32 f14, f32 f15, f32 f16);
extern void *heap_alloc(s32 a0, s32 a1, s32 a2);
extern void heap_free(void *param);
extern void *fx_obj_create_particles(void *param);

extern u8 D_001F21BF; /* 0xacf($gp) */
extern u8 D_00228880; /* -0x7780(lui 0x23) -> 0x00228880 */
extern void *D_001F0F10; /* -0x7e0($gp) */

/*
 * func_0012F6D0 (0x0012F6D0)
 * Processes and spawns a track/collision/camera entity structure (ACTC chunk).
 */
/* The original never touches s3..s8 / $f20+: keep GCC off them (callees spill whatever they hold, and they
   would also push this frame past the in-place struct at $sp+64). */
register u32 __res_s3 __asm__("$19");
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

void res_load_actc_emitter(void *param_1)
{
    /* Like the original: s2 = param_1, s0 = res, s1 = node (callees spill them). The 0x60+ byte struct passed to
       0012FBF0/001300F0 is the original's sp+64 (partly stale); this C frame holds only register saves and
       frame_parity grows it to 336 at the top, so $sp+64 is untouched padding: build it there in place. */
    register void *rs2 __asm__("$18") = param_1;
    register u8 *res __asm__("$16");
    register u8 *node __asm__("$17");
    u8 *st;   /* = $sp+64 (the code below keeps the old sp[] offsets: sp[k] == st[k - 0x40]) */
#define sp (st - 0x40)
#define PIN_S2() __asm__ volatile("" :: "r"(rs2))
#define PIN_S02() __asm__ volatile("" :: "r"(rs2), "r"(res))
#define PIN_S012() __asm__ volatile("" :: "r"(rs2), "r"(res), "r"(node))
    u8 *input_data = *(u8 **)param_1;
    u32 size = *(u32 *)((u8 *)param_1 + 0x24);
    u32 type = *(u32 *)((u8 *)param_1 + 0x20);

    st = (__typeof__(st))__builtin_stack_address(); __asm__ volatile("" : "+r"(st)); st = (__typeof__(st))((u8 *)st + 64); __asm__ volatile("" : "+r"(st));   /* opaque $sp + 64 */
    PIN_S2();
    res = res_chunk_data(input_data, size, 0x74414354, type);
    res -= 4;

    if (D_001F21BF != 0) {
        if ((*(u32 *)(res + 0x48) & 2) != 0) {
            PIN_S02();
            heap_free(param_1);
            return;
        }
    }

    if (D_00228880 == 1) {
        PIN_S02();
        node = (u8 *)heap_alloc(0x58, 2, 0x40);
        if (node == NULL) {
            PIN_S012();
            heap_free(param_1);
            return;
        }

        {
            f32 rot_x = ((f32)*(s32 *)(res + 0x28) * 3.1415927f) / 2048.0f;
            f32 rot_y = ((f32)*(s32 *)(res + 0x2C) * 3.1415927f) / 2048.0f;
            f32 rot_z = ((f32)*(s32 *)(res + 0x30) * 3.1415927f) / 2048.0f;
            f32 scale = *(f32 *)(res + 0x40) * 64.0f * 0.0009765625f;
            s32 id = *(s32 *)(res + 0x14);
            s16 sub_id = *(s16 *)(res + 0x66);

            PIN_S012();
            fx_emitter_desc_init_burst(&sp[0x40], id, sub_id, rot_x, rot_y, 0.0f, rot_z, scale);
        }

        *(f32 *)&sp[0xA0] = *(f32 *)(res + 0x08);
        *(f32 *)&sp[0xA4] = *(f32 *)(res + 0x0C);
        *(f32 *)&sp[0xA8] = *(f32 *)(res + 0x10);
        *(u32 *)&sp[0xAC] = 0x3F800000;

        if ((*(u32 *)(res + 0x48) & 1) != 0) {
            *(u32 *)&sp[0x48] |= 0x00100000;
        }

        PIN_S012();
        *(void **)(node + 0x04) = fx_obj_create_particles(&sp[0x40]);
        if (*(void **)(node + 0x04) == NULL) {
            PIN_S012();
            heap_free(node);
            PIN_S012();
            heap_free(param_1);
            return;
        }

        {
            u8 *sub = *(u8 **)(node + 0x04);
            *(f32 *)(sub + 0x154) += *(f32 *)(res + 0x24);
            *(u32 *)(node + 0x4C) = *(u32 *)(res + 0x00);

            if (*(s32 *)(res + 0x20) == 0) {
                *(u32 *)(res + 0x50) = 0;
            }
            if (*(s32 *)(res + 0x1C) == 0) {
                *(u32 *)(res + 0x4C) = 0;
            }

            *(f32 *)(sub + 0xB0) = 1.5707964f - (((f32)*(s32 *)(res + 0x34) * 3.1415927f) / 2048.0f);
            *(f32 *)(sub + 0xB4) = 1.5707964f - (((f32)*(s32 *)(res + 0x30) * 3.1415927f) / 2048.0f);

            *(u32 *)(node + 0x08) = *(u32 *)(res + 0x14);
            *(u32 *)(node + 0x0C) = *(u32 *)(res + 0x18);
            *(u32 *)(node + 0x10) = *(u32 *)(res + 0x1C);
            *(u32 *)(node + 0x14) = *(u32 *)(res + 0x20);

            *(f32 *)(node + 0x20) = *(f32 *)(res + 0x40) * 64.0f * 0.0009765625f;
            *(f32 *)(node + 0x24) = *(f32 *)(res + 0x44) * 64.0f * 0.0009765625f;

            *(u32 *)(node + 0x28) = *(u32 *)(res + 0x48);
            *(u32 *)(node + 0x2C) = *(u32 *)(res + 0x4C);
            *(u32 *)(node + 0x30) = *(u32 *)(res + 0x50);
            *(u32 *)(node + 0x34) = *(u32 *)(res + 0x54);
            *(u32 *)(node + 0x38) = *(u32 *)(res + 0x5C);
            *(u32 *)(node + 0x3C) = *(u32 *)(res + 0x58);
            *(u32 *)(node + 0x40) = *(u32 *)(res + 0x60);

            *(f32 *)(node + 0x18) = *(f32 *)(res + 0x38) * 64.0f * 0.0009765625f;
            *(f32 *)(node + 0x1C) = *(f32 *)(res + 0x3C) * 64.0f * 0.0009765625f;

            *(s16 *)(node + 0x50) = *(s16 *)(res + 0x64);
            *(s32 *)(node + 0x54) = -1;

            *(void **)(node + 0x00) = D_001F0F10;
            D_001F0F10 = node;

            *(u32 *)(node + 0x48) = 0;

            {
                u32 rand_val;
                union { u32 u; f32 f; } rb;   /* mtc1: reinterpret the bits, not an int->float conversion */
                f32 rand_f;
                PIN_S012();
                rand_val = (u32)math_rand_next_a();
                rb.u = (rand_val << 9 >> 9) | 0x3F800000;
                rand_f = rb.f - 1.0f;
                *(f32 *)(node + 0x44) = *(f32 *)(node + 0x34) + (*(f32 *)(node + 0x3C) * rand_f);
            }

            *(f32 *)(sub + 0x90) = *(f32 *)(node + 0x2C);

            {
                f32 val = 0.0f;
                if (*(f32 *)(node + 0x2C) != 0.0f) {
                    val = 0.0099999998f; /* 0x3c23d70a */
                }
                *(f32 *)(sub + 0x94) = val;
            }

            *(u32 *)(sub + 0x98) = *(u32 *)(node + 0x08);
            *(u32 *)(sub + 0x9C) = *(u32 *)(node + 0x10);

            *(f32 *)(sub + 0xA0) = *(f32 *)(node + 0x20) * 0.5f;
            *(f32 *)(sub + 0xA4) = *(f32 *)(node + 0x20);
            *(f32 *)(sub + 0xA8) = *(f32 *)(node + 0x18);

            {
                f32 prod = *(f32 *)(sub + 0xA0) * *(f32 *)(sub + 0x90);
                f32 clamp_val = 0.0625f;
                if (prod <= 0.0625f) {
                    clamp_val = prod;
                }
                *(f32 *)(sub + 0xAC) = *(f32 *)(node + 0x1C) + clamp_val;
            }
        }
    }

    PIN_S02();
    heap_free(param_1);
}
