/* @orig func_0015CA70 0x0015CA70 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void cam_director_push_override_slot(s32 arg0);
extern void cam_director_pop_override_slot(s32 arg0);
extern s32 cam_director_find_best_zone(s32 index, void *item);
extern void cam_ctrl_update(f32 dt, void *obj, s32 slot);

/*
 * Global variables at $gp offsets
 */
extern s32 D_001F1B90[];
extern s32 D_001F1BD0[];
extern u8  D_001F1BE0[];
extern void *D_001F1CA0[];
extern void *D_001F1CA4[];
extern s32 D_001F22A0[];

typedef struct SubObj {
    u8 pad0[0x1C];
    u32 flags;
} SubObj;

typedef struct EntryA {
    u8 pad0[0xA8];
    SubObj *sub;
    u8 padAC[0x1A];
    u8 state; /* offset 0xC6 */
} EntryA;

typedef struct Actor {
    struct ActorData *data; /* 0x00 */
    u8 pad04[0x20];
    void (*callback)(struct Actor *, s32); /* 0x24 */
    u8 pad28[0x18];
    s32 index; /* 0x40 */
} Actor;

typedef struct ActorData {
    u8 pad000[0x2F0];
    u128 transform; /* 0x2F0 */
    u8 pad300[0x2BC];
    u32 unk5BC;     /* 0x5BC */
    u8 pad5C0[0x14];
    struct TargetData *target; /* 0x5D4 */
} ActorData;

typedef struct TargetData {
    u8 pad00[0x40];
    u128 trans1; /* 0x40 */
    u128 trans2; /* 0x50 */
    u8 pad60[0x54];
    u32 valB4;   /* 0xB4 */
    u8 padB8[0x38];
    u32 valF0;   /* 0xF0 */
} TargetData;

typedef struct SlotGroup {
    u8 pad00[0x28];
    s32 count; /* 0x28 */
    s32 active_index; /* 0x2C */
} SlotGroup;

/*
 * func_0015CA70:
 * Processes per-slot state updates, updates transforms via 128-bit quadword copies,
 * and executes optional actor callbacks based on state/flags.
 */
void cam_director_update_slot(f32 f12_val, s32 slot_idx) {
    if (D_001F1B90[slot_idx] == 0) {
        EntryA *entry = (EntryA *)D_001F1CA0[slot_idx * 5];
        if (entry != NULL) {
            u8 state = entry->state;
            if (state == 1 || state == 7) {
                SubObj *sub = entry->sub;
                u32 flags = sub->flags;

                if ((flags & 0x02000000) != 0) {
                    if (D_001F1BD0[slot_idx] == -1) {
                        if ((flags & 0x40000000) != 0) {
                            cam_director_push_override_slot(slot_idx);
                        } else {
                            sub->flags = flags | 0x04000000;
                        }
                    }
                } else {
                    if (D_001F1BD0[slot_idx] != -1) {
                        cam_director_pop_override_slot(slot_idx);
                    }
                }
            }
        }
        cam_director_find_best_zone(slot_idx, D_001F1CA4[slot_idx * 5]);
    }

    (void)D_001F22A0[slot_idx];

    SlotGroup *group = (SlotGroup *)&D_001F1BE0[slot_idx * 0x30];
    if (group->count > 0) {
        Actor *actor = *(Actor **)((u8 *)group + group->active_index * 4);
        SubObj *actorObj = (SubObj *)D_001F1CA4[actor->index * 5];

        if (actorObj != NULL && (actorObj->flags & 0x00040000) != 0) {
            if (actor->callback != NULL) {
                actor->callback(actor, slot_idx);
            }
        }

        cam_ctrl_update(f12_val, actor, slot_idx);

        ActorData *actData = actor->data;
        TargetData *tgtData = actData->target;
        if (tgtData != NULL) {
            tgtData->trans1 = actData->transform;
            tgtData->trans2 = actData->transform;
            tgtData->valB4 = actData->unk5BC;
            tgtData->valF0 = 0;
        }
    }
}
