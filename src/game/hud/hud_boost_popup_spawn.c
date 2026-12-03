/* @orig func_001D37E0 0x001D37E0 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern u64 hud_sprite_pool_spawn(u8 *param_1, u8 *param_2);
extern void hud_sprite_enqueue_tweens(u32 param_1, void *param_2, s32 param_3);

/*
 * External data references (gp-relative in original binary)
 * GP is typically at 0x001F16F0 in SLUS_201.74:
 *   -0x2820($gp) -> 0x001EEED0
 *   -0x3ab8($gp) -> 0x001EDC38
 *   -0x3adc($gp) -> 0x001EDC14
 *   -0x3ab4($gp) -> 0x001EDC3C
 *   -0x3ad8($gp) -> 0x001EDC18
 *   -0x3a9c($gp) -> 0x001EDC54
 *   -0x3a98($gp) -> 0x001EDC58
 *   -0x2af0($gp) -> 0x001EEC00
 *   -0x2a70($gp) -> 0x001EEC80
 *   -0x2a6c($gp) -> 0x001EEC84
 *   -0x2a68($gp) -> 0x001EEC88
 *   -0x2a64($gp) -> 0x001EEC8C
 */
extern u8 *g_hud_mgr;
extern u8 D_001EDC38[];
extern u8 D_001EDC14[];
extern u8 D_001EDC3C[];
extern u8 D_001EDC18[];
extern u8 D_001EDC54[];
extern u8 D_001EDC58[];
extern u8 D_001EEC00[];
extern f32 D_001EEC80;
extern f32 D_001EEC84;
extern f32 D_001EEC88;
extern f32 D_001EEC8C;

/*
 * func_001D37E0:
 * Calculates coordinates / offsets for a vehicle or object and updates global data.
 */
void hud_boost_popup_spawn(u8 *obj)
{
    u64 res;
    u32 offset;

    *(u8 **)(g_hud_mgr + 0x598) = obj + 0xc89;
    res = hud_sprite_pool_spawn(obj + 0xc14, g_hud_mgr + 0x550);

    offset = (u32)obj[0xc46] << 8;
    D_001EEC80 = *(f32 *)(D_001EDC38 + offset) + *(f32 *)(D_001EDC14 + offset);
    D_001EEC84 = *(f32 *)(D_001EDC3C + offset) + *(f32 *)(D_001EDC18 + offset);
    D_001EEC88 = *(f32 *)(D_001EDC54 + offset) + *(f32 *)(D_001EDC14 + offset);
    D_001EEC8C = *(f32 *)(D_001EDC58 + offset) + *(f32 *)(D_001EDC18 + offset);

    hud_sprite_enqueue_tweens(res, D_001EEC00, 1);
}
