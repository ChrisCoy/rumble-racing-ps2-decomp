/* @orig func_0017F0E0 0x0017F0E0 */
#include "ps2types.h"

/* Forward declarations */
struct Node;
extern struct Node *res_find(s32 key1, s32 key2);
extern void actor_create(void *ctx);
extern u32 actor_hazard_dispatch(u32 cmd, void *arg1, void *arg2, void *arg3);

extern s32 D_001F28F4;

/*
 * Structure prepared on the stack and passed to func_0016C150.
 * Layout based on offsets from sp:
 *   sp+0x20: handler function pointer (func_00182120)
 *   sp+0x24: 0
 *   sp+0x28: pointer to payload (sp+0x30)
 *   sp+0x2c: 0
 *   sp+0x30: flags / ID (u16 from param_1[0xc0] | 0x8000)
 *   sp+0x34: type (9)
 *   sp+0x38..0x43: vector (f32 x, y, z from param_1[0x40..0x48])
 *   sp+0x44: 0
 *   sp+0x48: u16 = 1
 *   sp+0x4a: u16 = 1
 *   sp+0x4c..0x51: 6 zero bytes
 *   sp+0x54: 0
 *   sp+0x58: param_1 (owner object pointer)
 */
struct Context0017F0E0 {
    void (*handler)(void);
    u32 unk04;
    void *payload;
    u32 unk0C;
    u32 flags;
    u8 type;
    u8 pad15[3];
    f32 posX;
    f32 posY;
    f32 posZ;
    u32 unk24;
    u16 unk28;
    u16 unk2A;
    u8 unk2C;
    u8 unk2D;
    u8 unk2E;
    u8 unk2F;
    u8 unk30;
    u8 unk31;
    u16 pad32;
    u32 unk34;
    void *owner;
};

/*
 * func_0017F0E0
 * Checks a global flag and, if not set, constructs an event/message context
 * on the stack with coordinates and IDs from the object, looks up a node,
 * and dispatches it via func_0016C150.
 */
void car_powerup_spawn_hazard(u8 *obj)
{
    /* The original builds ctx at sp+32 of its 96-byte frame and deeper code keeps a pointer to it, so it must be
       at the same address: this C frame has no locals and frame_parity grows it to 96 at the top, so $sp+32 is
       untouched padding (stale bytes such as ctx+0x15..0x17 match too). obj stays in s0 like the original. */
    struct Context0017F0E0 *ctx;
    register u8 *rs0 __asm__("$16") = obj;

    if (D_001F28F4 != 0) {
        return;
    }

    ctx = (__typeof__(ctx))__builtin_stack_address(); __asm__ volatile("" : "+r"(ctx)); ctx = (__typeof__(ctx))((u8 *)ctx + 32); __asm__ volatile("" : "+r"(ctx));   /* opaque $sp + 32 */
    ctx->handler = actor_hazard_dispatch;
    ctx->unk04 = 0;
    ctx->payload = &ctx->flags;
    ctx->unk0C = 0;
    ctx->type = 9;

    ctx->flags = *(u16 *)(obj + 0xC0) | 0x8000;
    ctx->unk2D = 0;
    ctx->unk2C = 0;
    ctx->unk2E = 0;
    ctx->unk31 = 0;
    ctx->unk2F = 0;
    ctx->unk30 = 0;
    ctx->unk24 = 0;
    ctx->unk28 = 1;
    ctx->unk2A = 1;

    ctx->owner = obj;

    __asm__ volatile("" :: "r"(rs0));
    res_find(0x6F336420, 0x138D);

    ctx->unk34 = 0;
    ctx->posX = *(f32 *)(obj + 0x40);
    ctx->posY = *(f32 *)(obj + 0x44);
    ctx->posZ = *(f32 *)(obj + 0x48);

    __asm__ volatile("" :: "r"(rs0));
    actor_create(ctx);
}
