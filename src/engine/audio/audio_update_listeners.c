/* @orig func_001AD500 0x001AD500 */
#include "ps2types.h"

/*
 * Disassembly analysis and register notes:
 * 001AD500: stack frame 0x40. Saves ra, s2, s1, s0 via sd / sq (R5900 extended ops).
 * gp-relative loads:
 *   lw $a3, 0x1ae4($gp)  -> D_001F31D4
 *   lui $v1, 0x24; addiu $a1, $v1, 0xc0 -> 0x002400C0
 *   lw $v1, 0x1adc($gp)  -> D_001F31CC
 *   lw $a0, 0x120c($gp)  -> D_001F28FC
 *   lbu $v1, 0x1fd2($gp) -> D_001F36C2
 *
 * Math on a3:
 *   sll a2, a3, 4
 *   addu a3, a2, a3       (a3 * 17)
 *   sll a2, a3, 2
 *   subu a2, a2, a3       (a3 * 3 = orig_a3 * 51)
 *   sll a2, a2, 6         (orig_a3 * 51 * 64 = orig_a3 * 3264 = orig_a3 * 0xCC0)
 *
 * Base pointer calculation:
 *   a1 = 0x2400c0 + D_001F31D4 * 0xcc0
 *   a0 = (i << 6) + a1
 *   s1 = a0 + 0xc40
 *
 * Each entry is 0x40 bytes:
 *   Offset 0x00..0x08: 3 s32 values (x, y, z converted from float * 4096.0f (0x45800000))
 *   Offset 0x18..0x38: 3x3 matrix (row-major 3x3 of s32, converted from float * 65536.0f (0x47800000), source rows pitch 0x10)
 *   Offset 0x3c: u8 flags / mode
 *   Offset 0x3d: u8 status (1)
 */

extern s32 D_001F31D4;
extern s32 D_001F31CC;
extern u8 *D_001F28FC;
extern u8 D_001F36C2;

extern void* cam_director_get_active(s32 idx);

void audio_update_listeners(void) {
    s32 i;
    for (i = 0; i < (s32)(u32)D_001F36C2; i++) {
        u8* obj;
        u8* dst;
        u8* srcMat;
        s32 r, c;
        u16 flags;
        u8 mode;

        dst = (u8*)(0x2400c0 + D_001F31D4 * 0xcc0 + i * 0x40 + 0xc40);

        if (D_001F31CC == 0) {
            void** res = (void**)cam_director_get_active(i);
            obj = res ? (u8*)*res : NULL;
        } else {
            obj = *(u8**)((u8*)D_001F28FC + i * 4 + 0xd8);
        }

        if (obj == NULL) {
            continue;
        }

        srcMat = obj + 0x180;
        for (r = 0; r < 3; r++) {
            for (c = 0; c < 3; c++) {
                *(s32*)(dst + 0x18 + (r * 3 + c) * 4) = (s32)(*(f32*)(srcMat + c * 4) * 65536.0f);
            }
            srcMat += 0x10;
        }

        *(s32*)(dst + 0x00) = (s32)(*(f32*)(obj + 0x2f0) * 4096.0f);
        *(s32*)(dst + 0x04) = (s32)(*(f32*)(obj + 0x2f4) * 4096.0f);
        *(s32*)(dst + 0x08) = (s32)(*(f32*)(obj + 0x2f8) * 4096.0f);

        flags = *(u16*)(*(u8**)(obj + 0x5bc) + 0xe);
        mode = 0;
        if (flags & 0x800) {
            mode++;
        }
        if (flags & 2) {
            mode += 2;
        }

        *(u8*)(dst + 0x3c) = mode;
        *(u8*)(dst + 0x3d) = 1;
    }
}
