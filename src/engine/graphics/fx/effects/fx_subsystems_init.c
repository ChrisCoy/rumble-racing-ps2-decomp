/* @orig func_00135980 0x00135980 */
#include "ps2types.h"

/* Forward declarations of callees */
extern void fx_tube_sys_init(void);
extern void skidmark_sys_init(void);
extern void fx_lists_reset(void);
extern void fx_spark_sys_init(void);
extern void fx_trail_sys_init(void);
extern void fx_ring_sys_init(void);
extern void debris_sys_init(void);
extern void fx_burst_sys_init(void);
extern void fx_orbit_sys_init(void);
extern void fx_wave_sys_init(void);
extern void phys_world_clear_flag(void);
extern s32 fx_mesh_grid_create(void *params);

/* Global variables */
extern s32 D_001C0440;
extern s32 D_001F0F18; /* -0x7d8($gp) mapped global */

struct ConfigParams {
    void *ptr;         /* 0x10: 0x001C0440 */
    f32 f14;           /* 0x14: 0x3E400000 = 0.1875f */
    f32 f18;           /* 0x18: 0.0f */
    f32 f1C;           /* 0x1C: 0x40490FDB = 3.1415927f (pi) */
    f32 f20;           /* 0x20: 0.0f */
    f32 f24;           /* 0x24: 0x40C90FDB = 6.2831855f (2*pi) */
    s32 val28;         /* 0x28: 10 */
    s32 val2C;         /* 0x2C: 19 */
    f32 f30;           /* 0x30: 0x3F7DF3B6 = 0.992f */
    f32 f34;           /* 0x34: 0x3F4F5C29 = 0.81f */
    f32 f38;           /* 0x38: 0.0f */
    f32 f3C;           /* 0x3C: 0x3DCCCCCD = 0.1f */
    f32 f40;           /* 0x40: 0.0f */
    f32 f44;           /* 0x44: 0x3F800000 = 1.0f */
    u8 pad[0x18];      /* 0x48 - 0x5F */
    s32 val60;         /* 0x60: 1 */
    u8 val64;          /* 0x64: 2 */
    u8 pad65[3];       /* 0x65 - 0x67 */
    s32 val68;         /* 0x68: -1 */
};

/*
 * Initializes multiple sub-systems and configures system parameters
 * before passing the parameter block to func_001BF720.
 */
void fx_subsystems_init(void) {
    /* The original builds params at sp+16 of its 112-byte frame and never writes pad / pad65: 001BF720 copies
       those stale bytes. This C frame only saves ra and frame_parity grows it to 112 at the top, so $sp+16 is
       untouched padding holding the original's exact stale bytes. */
    struct ConfigParams *params;

    fx_tube_sys_init();
    skidmark_sys_init();
    fx_lists_reset();
    fx_spark_sys_init();
    fx_trail_sys_init();
    fx_ring_sys_init();
    debris_sys_init();
    fx_burst_sys_init();
    fx_orbit_sys_init();
    fx_wave_sys_init();
    phys_world_clear_flag();

    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); params = (__typeof__(params))(sb_ + 16); }   /* opaque $sp + 16 */
    params->ptr = &D_001C0440;
    *(u32 *)&params->f14 = 0x3E400000u;
    params->f18 = 0.0f;
    *(u32 *)&params->f1C = 0x40490FDBu;
    params->f20 = 0.0f;
    *(u32 *)&params->f24 = 0x40C90FDBu;
    params->val28 = 10;
    params->val2C = 19;
    *(u32 *)&params->f30 = 0x3F7DF3B6u;
    *(u32 *)&params->f34 = 0x3F4F5C29u;
    params->f38 = 0.0f;
    *(u32 *)&params->f3C = 0x3DCCCCCDu;
    params->f40 = 0.0f;
    *(u32 *)&params->f44 = 0x3F800000u;
    params->val64 = 2;
    params->val68 = -1;
    params->val60 = 1;

    D_001F0F18 = fx_mesh_grid_create(params);
}
