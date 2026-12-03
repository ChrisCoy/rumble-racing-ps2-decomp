/* @orig func_001D2600 0x001D2600 */
#include "ps2types.h"

static inline f32 u2f(u32 u) { union { u32 u; f32 f; } x = { u }; return x.f; }

extern void hud_sprite_bind_tex(void *ptr, s32 a1, s32 a2);
extern u32 hud_sprite_pool_spawn(void *ptr, void *stack_ptr);
extern void util_mem_copy(void *ptr, s32 a1, s32 a2);
extern void hud_tach_trigger_tween(void *ptr, s8 index);

/**
 * func_001D2600 - Initializes and scales sub-structures and transforms
 * for 15 elements using preconfigured float tables and coefficients.
 */
void hud_player_init_widgets(u8 *obj) {
    /* stack_buf is the original's sp+48..sp+127; 001D6510 also reads its unwritten (stale) bytes. This C frame
       holds only register saves (<= 48 bytes) and frame_parity grows it to 128 at the top, so $sp+48 is
       untouched padding with the original's exact stale contents: build it there in place.
       Like the original, obj stays in s1 and entry in s0 (callees spill them). */
    u8 *stack_buf;
    register u8 *pObj __asm__("$17") = obj;
    register u8 *entry __asm__("$16");
    u32 res;
    u32 byte_off;
    s32 i;
    f32 fVal0;
    f32 fVal1;
    f32 fVal2;
    f32 fVal3;
    f32 fVal4;
    f32 fScale;
    f32 fTermX;
    f32 fTermY;
    f32 fMul;

    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); stack_buf = (__typeof__(stack_buf))(sb_ + 48); }   /* opaque $sp + 48 */
    hud_sprite_bind_tex(pObj, 0x580, 0x300);
    hud_sprite_bind_tex(pObj + 0x48, 0x580, 0x300);
    __asm__ volatile("" :: "r"(pObj));
    hud_sprite_bind_tex(pObj + 0x90, 0x70, 0x3f0);
    __asm__ volatile("" :: "r"(pObj));
    hud_sprite_bind_tex(pObj + 0xb34, 0x580, 0x3c0);
    __asm__ volatile("" :: "r"(pObj));
    hud_sprite_bind_tex(stack_buf, 0x550, 0x3c0);

    *(void **)&stack_buf[0x48] = (void *)(pObj + 0xc8a);
    *(u32 *)&stack_buf[0x4c] = 1;

    __asm__ volatile("" :: "r"(pObj));
    res = hud_sprite_pool_spawn(pObj + 0xc14, stack_buf);
    *(u32 *)(pObj + 0xd8) = res;

    entry = pObj + 0xe0;
    __asm__ volatile("" :: "r"(pObj), "r"(entry));
    util_mem_copy(entry, 0x1e4610, 0xa50);

    byte_off = (u32)pObj[0xc46] << 8;

    fVal1 = *(f32 *)(&GP8(-0x3af4) + byte_off);
    fVal0 = *(f32 *)(&GP8(-0x3af0) + byte_off);
    fVal2 = *(f32 *)(&GP8(-0x3af8) + byte_off);
    fVal3 = *(f32 *)(&GP8(-0x3adc) + byte_off);
    fVal4 = *(f32 *)(&GP8(-0x3ad8) + byte_off);

    fTermX = fVal2 + ((u2f(0x3d958106) * fVal0) - fVal3);
    fTermY = fVal1 - fVal4;
    fScale = fVal0 * u2f(0x3cc49ba6);

    for (i = 0; i < 15; i++) {
        *(f32 *)(entry + 0x80) = fTermX + (*(f32 *)(entry + 0x80) * fScale);
        *(f32 *)(entry + 0x84) = fTermY + (*(f32 *)(entry + 0x84) * fScale);
        *(f32 *)(entry + 0x88) = fTermX + (*(f32 *)(entry + 0x88) * fScale);
        *(f32 *)(entry + 0x8c) = fTermY + (*(f32 *)(entry + 0x8c) * fScale);

        fMul = *(f32 *)(&GP8(-0x3b90) + ((u32)pObj[0xc46] << 8) + 0xfc);
        *(f32 *)(entry + 0x94) = (*(f32 *)(entry + 0x94) * fScale) * fMul;
        *(f32 *)(entry + 0x98) = (*(f32 *)(entry + 0x98) * fScale) * fMul;

        entry += 0xb0;
    }

    pObj[0xb31] = 0;
    *(u32 *)(pObj + 0xb7c) = 0;

    __asm__ volatile("" :: "r"(pObj), "r"(entry));
    hud_tach_trigger_tween(pObj, 0);
}
