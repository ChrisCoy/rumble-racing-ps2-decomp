/* @orig func_00136080 0x00136080 */
#include "ps2types.h"

extern void *fx_obj_spawn(void *arg);
extern void fx_emitter_spawn_particles(u8 *a0, s32 a1, u8 *a2, u32 a3, s32 t0);

#define F32_BITS(x) ((union { f32 f; u32 u; }){ .f = (x) }).u

/*
 * func_00136080: spawns an emitter (00134230) at the object's position and attaches effect 0x35 (00131150).
 *
 * The original builds the emitter parameters at sp+32 and the direction at sp+304 of its 320-byte frame and
 * writes only some fields (p+0x54..0x5F and p+0x84.. stay stale stack that 00134230 reads). This C function has
 * no locals, so its frame only holds the ra/s0 saves and frame_parity grows it to 320 at the top: $sp+32.. is
 * untouched padding holding the original's exact stale bytes, and the structs are built there in place.
 * ctx stays in s0 like the original (callees spill it).
 */
void fx_spawn_car_debris(u8 *ctx) {
    register u8 *rs0 __asm__("$16") = ctx;
    u32 *p;     /* = $sp+32, p[k] = byte offset 4k */
    u32 *dir;   /* = $sp+304 */
    u8 *em;
    u32 v;

    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); p = (__typeof__(p))(sb_ + 32); }   /* opaque $sp + 32 */
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); dir = (__typeof__(dir))(sb_ + 304); }   /* opaque $sp + 304 */

    p[0x38 / 4] = 0x3F490FDB;          /* pi/4 */
    p[0x3C / 4] = 0x40490FDB;          /* pi */
    p[0x28 / 4] = F32_BITS(0.25f * *(f32 *)(*(u8 **)(rs0 + 0xC) + 0x154));
    p[0x2C / 4] = F32_BITS(0.5f * *(f32 *)(*(u8 **)(rs0 + 0xC) + 0x154));
    p[0x30 / 4] = 0;
    p[0x34 / 4] = 0x3D000000;          /* 1/32 */
    p[0x1C / 4] = 0;
    p[0x20 / 4] = 0;
    p[0x24 / 4] = 0;
    p[0x40 / 4] = 0;
    p[0x44 / 4] = 0;
    p[0x48 / 4] = 0;
    p[0x4C / 4] = 0;
    p[0x70 / 4] = 0;
    p[0x74 / 4] = 0;
    p[0x78 / 4] = 0;
    p[0x0C / 4] = 100;
    p[0x08 / 4] = 0x200000;
    v = (*(u32 *)(rs0 + 0x1C) & 0x01000000) ? *(u32 *)(*(u8 **)(rs0 + 0x10) + 0xC) : 0;
    p[0x7C / 4] = v;
    p[0x10 / 4] = 0;
    p[0x14 / 4] = 0;
    p[0x18 / 4] = 0;
    p[0x80 / 4] = 0;
    p[0x00 / 4] = 0;
    p[0x04 / 4] = 0;
    p[0x50 / 4] = 0x3F200000;          /* 0.625 */
    *(u128 *)(p + 0x60 / 4) = *(const u128 *)(*(u8 **)(rs0 + 0xC) + 0xD0);
    *(u128 *)dir = *(const u128 *)(*(u8 **)(rs0 + 0xC) + 0x60);
    dir[1] = 0;

    __asm__ volatile("" :: "r"(rs0));
    em = (u8 *)fx_obj_spawn(p);
    if (em != 0) {
        fx_emitter_spawn_particles(em, 0x35, *(u8 **)(rs0 + 0xC) + 0xD0, (u32)dir, GP8(0xACF) ? 10 : 50);
    }
}
