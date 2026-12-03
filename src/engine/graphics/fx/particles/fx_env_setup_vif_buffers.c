/* @orig func_001CEEB0 0x001CEEB0 */
#include "ps2types.h"

/*
 * Decoded R5900 instructions notes:
 * 001CEEB4: 7fbf0020 -> sd $ra, 0x20($sp)
 * 001CEEB8: 7fb10010 -> sd $s1, 0x10($sp)
 * 001CEEBC: 7fb00000 -> sd $s0, 0x00($sp)
 * 001CEEFC: 72002628 -> mflo $a0, $s0  (or move $a0, $s0; in delay slot of jalr)
 * 001CEF3C: 7bbf0020 -> ld $ra, 0x20($sp)
 * 001CEF40: 7bb10010 -> ld $s1, 0x10($sp)
 * 001CEF44: 7bb00000 -> ld $s0, 0x00($sp)
 *
 * $gp relative offsets:
 * -0x3bc8($gp): D_001EDB28 (pointer/buffer base)
 * -0x3da0($gp): D_001ED950 (context struct pointer)
 *
 * 0x001ed900: D_001ED900 (vtable pointer)
 */

extern void spr_vif_flush(void);

extern u8 *D_001EDB28; /* resolved GP-relative pointer at -0x3bc8($gp) */
extern struct Context *D_001ED950; /* resolved GP-relative pointer at -0x3da0($gp) */
extern void (*D_001ED900[])(void);

struct VTable {
    void (*init)(void);
    void (*unused1)(void);
    void (*unused2)(void);
    void (*setup)(void *arg);
};

struct Context {
    u8 pad[12];
    struct VTable *vtable;
    u8 active;
};

struct BufferConfig {
    u32 field_00;
    u32 field_04;
    u32 pad08;
    u32 field_0c;
    u32 pad10;
    u32 field_14;
    u32 pad18;
    u8 *ptr_1c;
    u8 *ptr_20;
    u8 *ptr_24;
};

/*
 * func_001CEEB0
 * Initializes context subsystem, sets up vtable callbacks, and configures buffer offsets.
 */
void fx_env_setup_vif_buffers(void) {
    struct BufferConfig *buf = (struct BufferConfig *)D_001EDB28;
    struct Context *ctx = D_001ED950;

    spr_vif_flush();

    ctx->active = 1;
    ctx->vtable = (struct VTable *)D_001ED900;
    ctx->vtable->init();
    ctx->vtable->setup(buf);

    buf->field_00 = 0x18;
    buf->field_14 = 0x17;
    buf->field_0c = 0x17;
    buf->field_04 = 0x17;

    buf->ptr_1c = (u8 *)D_001EDB28 + 0x30;
    buf->ptr_24 = (u8 *)D_001EDB28 + 0x1230;
    buf->ptr_20 = (u8 *)D_001EDB28 + 0x16b0;
}
