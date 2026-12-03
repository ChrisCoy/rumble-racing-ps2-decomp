#ifndef READABLE_ACTOR_H
#define READABLE_ACTOR_H
/*
 * Actor base object header (0xF0 bytes; linked via +0xA0 into global list head D_001F25F8 /
 * tail D_001F25F4; unique IDs from ++D_001F25F0).
 * TYPES ONLY (headers are not alias-mapped, see include/engine/graphics/text.h).
 */
#include "ps2types.h"

typedef void *(*ActorClassFn)(s32 op, void *actor, void *arg2, void *arg3);

typedef struct ActorMsgSlot {
    u8 msg_a;
    u8 msg_b;
} ActorMsgSlot;

typedef struct Actor {
    u8 _unk_00[0xA0];             /* 0x00 */
    struct Actor *next;           /* 0xA0: global actor list link */
    u8 _unk_A4[0x04];             /* 0xA4 */
    void *physics_obj;            /* 0xA8: attached physics/behavior sub-object */
    ActorClassFn class_fn;        /* 0xAC: class dispatch callback (op 1 = size, op 2 = init, op 9 = query) */
    s32 id;                       /* 0xB0: unique actor ID (0 = dead/destroyed) */
    s32 sector_id;                /* 0xB4: track collision sector from track_query_ground */
    ActorMsgSlot inbox[4];        /* 0xB8..0xBF: 4-slot message inbox */
    u16 tag_id;                   /* 0xC0: broadcast target group ID */
    s16 damage;                   /* 0xC2: impact damage value */
    s16 hp;                       /* 0xC4: hit points */
    u8 state;                     /* 0xC6 */
    u8 group_a;                   /* 0xC7: broadcast group A */
    u8 group_b;                   /* 0xC8: broadcast group B */
    u8 _unk_C9[0x05];             /* 0xC9 */
    s16 aux_id;                   /* 0xCE: resource ID freed on destroy when flags & 0x01000000 */
    u8 _unk_D0[0x04];             /* 0xD0 */
    u32 flags;                    /* 0xD4: 0x01000000 aux, 0x04000000 dead, 0x08000000 hit, 0x40000000 flagged */
    f32 _unk_D8;                  /* 0xD8 */
    u32 on_hit_script;            /* 0xDC: script pointer invoked by actor_apply_damage */
    u32 on_destroy_script;        /* 0xE0: script pointer invoked by actor_destroy */
    u8 _unk_E4[0x0C];             /* 0xE4..0xEF */
} Actor;

#define ACTOR_ASSERT_OFFSET(field, off) \
    _Static_assert(__builtin_offsetof(Actor, field) == (off), "Actor." #field " is not at " #off)

_Static_assert(sizeof(Actor) == 0xF0, "Actor base size is not 0xF0");
ACTOR_ASSERT_OFFSET(next, 0xA0);
ACTOR_ASSERT_OFFSET(physics_obj, 0xA8);
ACTOR_ASSERT_OFFSET(class_fn, 0xAC);
ACTOR_ASSERT_OFFSET(id, 0xB0);
ACTOR_ASSERT_OFFSET(sector_id, 0xB4);
ACTOR_ASSERT_OFFSET(inbox, 0xB8);
ACTOR_ASSERT_OFFSET(tag_id, 0xC0);
ACTOR_ASSERT_OFFSET(damage, 0xC2);
ACTOR_ASSERT_OFFSET(hp, 0xC4);
ACTOR_ASSERT_OFFSET(group_a, 0xC7);
ACTOR_ASSERT_OFFSET(group_b, 0xC8);
ACTOR_ASSERT_OFFSET(aux_id, 0xCE);
ACTOR_ASSERT_OFFSET(flags, 0xD4);
ACTOR_ASSERT_OFFSET(on_hit_script, 0xDC);
ACTOR_ASSERT_OFFSET(on_destroy_script, 0xE0);

#endif /* READABLE_ACTOR_H */
