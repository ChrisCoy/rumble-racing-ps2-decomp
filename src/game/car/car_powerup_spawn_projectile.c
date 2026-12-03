/* @orig func_0017F1A0 0x0017F1A0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern struct Node *res_find(s32 key1, s32 key2); /* func_00127C90 */
extern void actor_create(void *arg0); /* func_0016C150 */
extern u32 actor_projectile_dispatch(u32 msg, void *self, void *sender, u32 param); /* func_00182B10 */

struct Context0017F1A0 {
    void (*handler)(void);  /* 0x00 (sp+0x40) */
    void *ret_buffer;       /* 0x04 (sp+0x44) */
    void *packet_ptr;       /* 0x08 (sp+0x48) */
    u32 pad_4c;             /* 0x0C (sp+0x4c) */
    u32 flags;              /* 0x10 (sp+0x50) */
    u8 type;                /* 0x14 (sp+0x54) */
    u8 pad_55[3];           /* 0x15 (sp+0x55) */
    f32 posX;               /* 0x18 (sp+0x58) */
    f32 posY;               /* 0x1C (sp+0x5c) */
    f32 posZ;               /* 0x20 (sp+0x60) */
    u32 zero_64;            /* 0x24 (sp+0x64) */
    u16 scaleX;             /* 0x28 (sp+0x68) */
    u16 scaleY;             /* 0x2A (sp+0x6a) */
    u8 byte_6c;             /* 0x2C (sp+0x6c) */
    u8 byte_6d;             /* 0x2D (sp+0x6d) */
    u8 zero_6e;             /* 0x2E (sp+0x6e) */
    u8 zero_6f;             /* 0x2F (sp+0x6f) */
    u8 zero_70;             /* 0x30 (sp+0x70) */
    u8 zero_71;             /* 0x31 (sp+0x71) */
    u16 zero_72;            /* 0x32 (sp+0x72) */
    u32 pad_74;             /* 0x34 (sp+0x74) */
    u8 *entity;             /* 0x38 (sp+0x78) */
    u8 event_type;          /* 0x3C (sp+0x7c) */
    u8 pad_7d[3];           /* 0x3D (sp+0x7d) */
    u32 user_data;          /* 0x40 (sp+0x80) */
    u32 pad_84[3];          /* 0x44 (sp+0x84) */
    void *extra[4];         /* 0x50 (sp+0x90), extra[2] = sp+0x98 */
};

_Static_assert(__builtin_offsetof(struct Context0017F1A0, flags) == 0x10, "flags");
_Static_assert(__builtin_offsetof(struct Context0017F1A0, posX) == 0x18, "posX");
_Static_assert(__builtin_offsetof(struct Context0017F1A0, byte_6c) == 0x2C, "byte_6c");
_Static_assert(__builtin_offsetof(struct Context0017F1A0, entity) == 0x38, "entity");
_Static_assert(__builtin_offsetof(struct Context0017F1A0, user_data) == 0x40, "user_data");
_Static_assert(__builtin_offsetof(struct Context0017F1A0, extra) == 0x50, "extra");

/*
 * func_0017F1A0:
 * Dispatches an event / callback setup for an entity. Based on event type (param_2),
 * maps it to an ID (0x138D..0x1392), looks up a node via func_00127C90, builds an
 * argument packet on the stack containing entity coordinates, flags, and references,
 * and calls func_0016C150 with a callback structure pointer.
 */
void car_powerup_spawn_projectile(u8 *param_1, s32 param_2, u32 param_3)
{
    s32 key2;
    struct Context0017F1A0 ctx;

    ctx.handler = (void (*)(void))actor_projectile_dispatch;
    ctx.ret_buffer = &ctx.extra[0];

    switch (param_2) {
    case 2:
        key2 = 0x1391;
        break;
    case 3:
        key2 = 0x1392;
        break;
    case 7:
        key2 = 0x138E;
        break;
    case 0:
        key2 = 0x138D;
        break;
    default:
        return;
    }

    ctx.extra[2] = res_find(0x6F336420, key2);

    ctx.packet_ptr = &ctx.flags;
    ctx.pad_4c = 0;
    ctx.type = 5;

    ctx.flags = *(u16 *)(param_1 + 0xC0) | 0x8000;
    ctx.posX = *(f32 *)(param_1 + 0x40);
    ctx.posY = *(f32 *)(param_1 + 0x44);
    ctx.posZ = *(f32 *)(param_1 + 0x48);

    ctx.zero_64 = 0;
    ctx.scaleX = 1;
    ctx.scaleY = 1;

    ctx.byte_6c = *(param_1 + 0xC8);
    ctx.byte_6d = *(param_1 + 0xC7);
    ctx.zero_6e = 0;
    ctx.zero_6f = 0;
    ctx.zero_70 = 0;
    ctx.zero_71 = 0;
    ctx.zero_72 = 0;

    ctx.entity = param_1;
    ctx.event_type = (u8)param_2;
    ctx.user_data = param_3;

    actor_create(&ctx);
}
