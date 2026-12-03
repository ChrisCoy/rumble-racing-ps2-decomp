/* @orig func_001D2810 0x001D2810 */
#include "ps2types.h"

/*
 * func_001D2810: per-frame update of an effect / sound object: 001D2800(obj, val), position the emitter at the
 * gp-15068 table row obj[3142] (001D6220 on obj+3056), update obj+3056 (001D61C0), then 001D27F0(obj), the two
 * empty hooks 001D27E0 / 001D27D0, 001D2600 and 001D25D0(obj).
 *
 * Like the original, obj stays in $s0 (callees spill it). 001D27E0 / 001D27D0 / 001D2600 get no argument from
 * the original: they receive whatever $a0 the previous callee left, so the C passes the live $a0 through.
 * (001D62F0 reads 0x3c of its own frame but rewrites all 16 bits before use: no stale-stack dependency.)
 */
extern void hud_player_set_car_state(u8 *obj, u32 val);
extern void hud_anim_mgr_set_origin(u8 *em, f32 x, f32 y, f32 z);
extern void hud_anim_mgr_init(u8 *mgr);
extern void hud_player_reset_flags(u8 *obj);
extern void hud_powerup_a_reset_count(u8 *base);
extern void hud_powerup_b_reset_count(u8 *base);
extern void hud_player_init_widgets(u8 *obj);
extern void hud_player_reset_banner(u8 *base);

register u32 rsv_s1 __asm__("$17");
register u32 rsv_s2 __asm__("$18");
register u32 rsv_s3 __asm__("$19");
register u32 rsv_s4 __asm__("$20");
register u32 rsv_s5 __asm__("$21");
register u32 rsv_s6 __asm__("$22");
register u32 rsv_s7 __asm__("$23");
register u32 rsv_fp __asm__("$30");

#define LIVE_A0() ({ register u8 *a0_ __asm__("$4"); __asm__ volatile("" : "=r"(a0_)); a0_; })

void hud_player_init(u32 a0_in, u32 val)
{
    register u8 *s0 __asm__("$16") = (u8 *)a0_in;
    u32 row;

    hud_player_set_car_state(s0, val);
    row = (u32)s0[3142] << 8;
    hud_anim_mgr_set_origin(s0 + 3056, *(f32 *)(ps2_gp - 15068 + row), *(f32 *)(ps2_gp - 15064 + row),
                  *(f32 *)(ps2_gp - 15060 + row));
    __asm__ volatile("" : "+r"(s0));
    hud_anim_mgr_init(s0 + 3056);
    hud_player_reset_flags(s0);
    hud_powerup_a_reset_count(LIVE_A0());
    hud_powerup_b_reset_count(LIVE_A0());
    hud_player_init_widgets(LIVE_A0());
    hud_player_reset_banner(s0);
}
