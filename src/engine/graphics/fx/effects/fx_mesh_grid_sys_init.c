/* @orig func_001460E0 0x001460E0 */
#include "ps2types.h"

/*
 * Struct representing a camera/view or audio/effect parameter block initialized on stack.
 */
typedef struct {
    void *callback;     /* 0x00: 0x001C0440 */
    f32 unk04;          /* 0x04: 0.1875f (0x3E400000) */
    f32 unk08;          /* 0x08: 1.0471976f (0x3F860A92 ~= pi/3) */
    f32 unk0C;          /* 0x0C: 2.0943952f (0x40060A92 ~= 2pi/3) */
    u32 unk10;          /* 0x10: 0 */
    f32 unk14;          /* 0x14: 6.2831855f (0x40C90FDB ~= 2pi) */
    s32 unk18;          /* 0x18: 5 */
    s32 unk1C;          /* 0x1C: 19 (0x13) */
    f32 unk20;          /* 0x20: 0.99199975f (0x3F7DF3B6) */
    f32 unk24;          /* 0x24: 0.671f (0x3F2BC6A8) */
    f32 unk28;          /* 0x28: 0.21f (0x3E570A3D) */
    f32 unk2C;          /* 0x2C: 0.5f (0x3F000000) */
    u32 unk30;          /* 0x30: 0 */
    f32 unk34;          /* 0x34: 1.0f (0x3F800000) */
    u8 pad38[0x18];     /* 0x38..0x4F */
    u32 unk50;          /* 0x50: 1 */
    u8 unk54;           /* 0x54: 2 */
    u8 pad55[3];        /* 0x55..0x57 */
    s32 unk58;          /* 0x58: -1 */
} InitParams;

extern u32 D_001F0F1C;
extern u8 D_001F0F60[];

extern u32 fx_mesh_grid_create(InitParams *params);
extern void render_obj_init(void *dst, u32 val, u32 count);

/*
 * Initializes a local parameter structure on the stack and registers it,
 * saving the returned ID/handle to D_001F0F1C, then clears an area at D_001F0F60.
 */
void fx_mesh_grid_sys_init(void) {
    /* The original builds params at sp+16 of its 112-byte frame and never writes pad38..4F / pad55 / 0x5C:
       001BF720 copies those stale bytes. This C frame only saves ra and frame_parity grows it to 112 at the top,
       so $sp+16 is untouched padding holding the original's exact stale bytes. */
    InitParams *params;
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); params = (__typeof__(params))(sb_ + 16); }   /* opaque $sp + 16 */

    params->callback = (void *)0x001C0440;
    params->unk04 = 0.1875f;
    *(u32 *)&params->unk08 = 0x3F860A92;
    *(u32 *)&params->unk0C = 0x40060A92;
    params->unk10 = 0;
    *(u32 *)&params->unk14 = 0x40C90FDB;
    params->unk18 = 5;
    params->unk1C = 19;
    *(u32 *)&params->unk20 = 0x3F7DF3B6;
    *(u32 *)&params->unk24 = 0x3F2BC6A8;
    *(u32 *)&params->unk28 = 0x3E570A3D;
    params->unk2C = 0.5f;
    params->unk30 = 0;
    params->unk34 = 1.0f;

    params->unk54 = 2;
    params->unk58 = -1;
    params->unk50 = 1;

    D_001F0F1C = fx_mesh_grid_create(params);
    render_obj_init(D_001F0F60, 0, 0x51);
}
