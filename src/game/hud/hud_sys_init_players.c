/* @orig func_001D3C40 0x001D3C40 */
#include "ps2types.h"

extern void hud_icon_init_b(u32 a0, void *a1); /* func_001D28E0 */
extern void hud_icon_init_a(u32 a0, void *a1); /* func_001D28B0 */
extern void hud_player_init(u32 a0, u32 a1); /* func_001D2810 */

extern u8 D_001E5060[];

/*
 * func_001D3C40: initialises the 2 + 18 + 2 HUD/effect slots of the table at *(gp-0x2820).
 *
 * The original keeps its loop state in s0..s2 and callees (001D2810 -> 001D2600) spill those registers into
 * stack slots that are later read back as stale data, so the same values must sit in the same callee-saved
 * registers at every call:
 *   loop 1: s0 = i,   s1 = ptr,    s2 = offset
 *   loop 2: s0 = ptr, s1 = offset, s2 = i
 *   loop 3: s0 = i,   s1 = offset, s2 = 18 (left over from loop 2)
 */
void hud_sys_init_players(void) {
    register u32 rs0 __asm__("$16");
    register u32 rs1 __asm__("$17");
    register u32 rs2 __asm__("$18");
#define PIN_S012() __asm__ volatile("" :: "r"(rs0), "r"(rs1), "r"(rs2))

    rs1 = (u32)&GP8(-0x2830);
    rs0 = 0;
    rs2 = 0;
    do {
        PIN_S012();
        hud_icon_init_b(GP32(-0x2820) + rs2 + 0x5a0, (void *)rs1);
        rs0++;
        rs1 += 8;
        rs2 += 0x50;
    } while ((s32)rs0 < 2);

    rs0 = (u32)D_001E5060;
    rs2 = 0;
    rs1 = 0;
    do {
        PIN_S012();
        hud_icon_init_a(GP32(-0x2820) + rs1, (void *)rs0);
        rs2++;
        rs0 += 0x80;
        rs1 += 0x50;
    } while ((s32)rs2 < 18);

    rs0 = 0;
    rs1 = 0;
    do {
        PIN_S012();
        hud_player_init(GP32(-0x2820) + rs1 + 0x640, rs0);
        rs0++;
        rs1 += 0xd20;
    } while ((s32)rs0 < 2);
}
