/* @orig func_00182120 0x00182120 */
#include "ps2types.h"

/* Forward declarations */
extern s32 actor_base_dispatch(u32 cmd, void *obj, void *arg3, s32 flag);
extern u32 actor_hazard_init(void *arg1, void *arg2, void *arg3);
extern void actor_hazard_update(void *arg1, void *arg2);

extern u8 D_001F21E4;  /* 0xaf4($gp) */
extern s32 D_001F28F4; /* 0x1204($gp) */

/*
 * Message / command dispatch handler.
 * Dispatches commands 1, 2, 3, 5, 6, 10 or forwards to func_0016D0A0.
 * In case 5, updates state and computes scaling/interpolation floats based on parameters.
 */
u32 actor_hazard_dispatch(u32 cmd, void *arg1, void *arg2, void *arg3)
{
    u8 code = (u8)cmd;
    volatile u8 frame_pad[0x20];
    /* The original parks its arguments in s0..s3 (a3, a2, a1, a0) and callees spill those registers into stack
       slots that deeper original code later reads back as stale data (181A50 tree). Keep the same values in the
       same callee-saved registers at every call. */
    register u32 rs0 __asm__("$16") = (u32)arg3;
    register u32 rs1 __asm__("$17") = (u32)arg2;
    register u32 rs2 __asm__("$18") = (u32)arg1;
    register u32 rs3 __asm__("$19") = cmd;
#define PIN_SREGS() __asm__ volatile("" :: "r"(rs0), "r"(rs1), "r"(rs2), "r"(rs3))
    __asm__ volatile("" :: "r"(frame_pad));

    switch (code) {
    case 3:
        break;

    case 5: {
        u8 *ctx = (u8 *)arg1;
        if (D_001F21E4 == 4) {
            u8 *target = *(u8 **)(ctx + 0xf0);
            if (target != NULL) {
                u16 id = *(u16 *)(target + 0xc0);
                if (id >= 10000 && id < 10008) {
                    u8 *sub = *(u8 **)(target + 0xec);
                    u8 *paramRef = *(u8 **)(sub + 0x7c);
                    f32 val = *(f32 *)(paramRef + 0x30);
                    f32 clampVal;

                    if (val <= 15.769588f) {
                        if (val < 3.754664f) {
                            clampVal = 3.754664f;
                        } else {
                            clampVal = val;
                        }
                    } else {
                        clampVal = 15.769588f;
                    }

                    f32 calc = (*(f32 *)(ctx + 0xf8) * 93.8666f) * 0.0008f + 0.056319956f;
                    *(f32 *)(sub + 0x9e4) = calc;

                    u8 *sub2 = *(u8 **)(*(u8 **)(ctx + 0xf0) + 0xec);
                    f32 f0 = *(f32 *)(sub2 + 0x9e4);

                    if (f0 <= clampVal) {
                        *(f32 *)(sub2 + 0x9e8) = (f0 - 3.754664f) / (clampVal - 3.754664f);
                    } else {
                        *(f32 *)(sub2 + 0x9e8) = 1.0f + ((f0 - clampVal) / (15.769588f - clampVal));
                    }
                }
            }
        }

        D_001F28F4--;

        u32 *flagPtr = *(u32 **)(ctx + 0xec);
        if (flagPtr != NULL) {
            *flagPtr |= 0x40000000;
        }
        break;
    }

    case 6:
        PIN_SREGS();
        actor_hazard_update(arg1, arg2);
        break;

    case 10:
        return 0;

    case 2:
        PIN_SREGS();
        return actor_hazard_init(arg1, arg2, arg3);

    case 1:
        return 0x110;

    default:
        break;
    }

    PIN_SREGS();
    return actor_base_dispatch(cmd, arg1, arg2, (s32)arg3);
}
