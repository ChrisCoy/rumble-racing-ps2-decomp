/* @orig func_0015C400 0x0015C400 */
#include "ps2types.h"

// Forward declarations of types
typedef struct State_0015C000 State_0015C000;
typedef struct ItemList ItemList;

// Callee prototypes
extern void cam_rig_set_camera(u8 *base, u32 value);
extern void cam_race_slots_clear(State_0015C000 *self);
extern void cam_race_slots_add(ItemList *list, u32 value);
extern u8 *cam_rig_fixed_create(void *param);
extern u8 *cam_hover_rig_create(void *param);
extern u8 *cam_chase_rig_create(void *param);
extern void cam_race_push_intro_slot(s32 index);

// Globals
extern s32 D_001F20B8;
extern u32 D_001F1B98[];
extern u8 D_001F1C40[];
extern u8 D_00228640[];

struct StructA {
    f32 f0;
    f32 f4;
    u32 unk8;
    f32 fc;
    u32 unk10;
    s32 id;
    u32 unk18;
    f32 f1c;
    f32 f20;
    u32 unk24;
    f32 f28;
    f32 f2c;
    f32 f30;
    f32 f34;
    f32 f38;
    f32 f3c;
    f32 f40;
    f32 f44;
    f32 f48;
    f32 f4c;
};

struct StructB {
    f32 f0;     /* 0x00 */
    f32 f4;     /* 0x04 */
    u32 unk8;   /* 0x08 */
    u32 unkc;   /* 0x0c */
    u32 unk10;  /* 0x10 */
    s32 id;     /* 0x14 */
    u32 unk18;  /* 0x18 */
    f32 f1c;    /* 0x1c */
    f32 f20;    /* 0x20 */
    u32 unk14;  /* 0x24 */
    f32 f24;    /* 0x28 */
    f32 f28;    /* 0x2c */
    u16 s2c;    /* 0x30 */
    u16 s2e;    /* 0x32 */
};

struct StructC {
    f32 f0;
    f32 f4;
    u32 unk8;
    u32 unkc;
    u32 unk10;
    s32 id;
    u32 flag;
};

/*
 * func_0015C400:
 * Iterates through active items up to D_001F20B8 count, initializing and configuring
 * multiple sub-components/descriptors per item, then registers each item into a list.
 */
void cam_race_init_players(void) {
    s32 i;
    u8 *statePtr = &D_001F1C40[0];
    u32 *itemPtr = &D_001F1B98[0];
    u8 *sourceData = &D_00228640[0];

    for (i = 0; i < D_001F20B8; i++) {
        struct StructA objA1;
        struct StructA objA2;
        struct StructA objA3;
        struct StructB objB1;
        struct StructC objC1;
        struct StructB objB2;
        u8 *ret;

        cam_race_slots_clear((State_0015C000 *)statePtr);

        // Object 1
        objA1.unk18 = 0;
        objA1.f0 = 1.3962635f;     // 0x3fb2b8c3
        objA1.f4 = 0.1500000f;     // 0x3e19999a
        objA1.fc = 0.0099999998f;  // 0x3c23d70a
        objA1.f1c = 1.5625f;       // 0x3fc80000
        objA1.f20 = 2.1875f;       // 0x400c0000
        objA1.unk24 = 0;
        objA1.f28 = 0.9375f;       // 0x3f700000
        objA1.f2c = 0.9375f;       // 0x3f700000
        objA1.f30 = 10000.0f;      // 0x461c4000
        objA1.f34 = 10000.0f;      // 0x461c4000
        objA1.f38 = 20000.0f;      // 0x469c4000
        objA1.f3c = 20000.0f;      // 0x469c4000
        objA1.f40 = 12312.7725f;   // 0x46406317
        objA1.f44 = 8208.5146f;    // 0x4600420f
        objA1.f48 = 3500.0f;       // 0x455ac000
        objA1.f4c = 10.0f;         // 0x41200000
        objA1.id = i;
        ret = cam_hover_rig_create(&objA1);
        cam_rig_set_camera(ret, *itemPtr);
        cam_race_slots_add((ItemList *)statePtr, (u32)ret);

        // Object 2
        objA2.unk18 = 0;
        objA2.f0 = 1.3962635f;     // 0x3fb2b8c3
        objA2.f4 = 0.1500000f;     // 0x3e19999a
        objA2.fc = 0.0099999998f;  // 0x3c23d70a
        objA2.f1c = 3.125f;        // 0x40480000
        objA2.f20 = 4.375f;        // 0x408c0000
        objA2.unk24 = 0;
        objA2.f28 = 0.9375f;       // 0x3f700000
        objA2.f2c = 0.9375f;       // 0x3f700000
        objA2.f30 = 10000.0f;      // 0x461c4000
        objA2.f34 = 10000.0f;      // 0x461c4000
        objA2.f38 = 20000.0f;      // 0x469c4000
        objA2.f3c = 20000.0f;      // 0x469c4000
        objA2.f40 = 12312.7725f;   // 0x46406317
        objA2.f44 = 8208.5146f;    // 0x4600420f
        objA2.f48 = 3500.0f;       // 0x455ac000
        objA2.f4c = 10.0f;         // 0x41200000
        objA2.id = i;
        ret = cam_hover_rig_create(&objA2);
        cam_rig_set_camera(ret, *itemPtr);
        cam_race_slots_add((ItemList *)statePtr, (u32)ret);

        // Object 3
        objA3.unk18 = 0;
        objA3.f0 = 1.3962635f;     // 0x3fb2b8c3
        objA3.f4 = 0.1500000f;     // 0x3e19999a
        objA3.fc = 0.0099999998f;  // 0x3c23d70a
        objA3.f1c = 1.25f;         // 0x3fa00000
        objA3.f20 = 1.25f;         // 0x3fa00000
        objA3.unk24 = 1;
        objA3.f28 = 0.5f;          // 0x3f000000
        objA3.f2c = 0.9375f;       // 0x3f700000
        objA3.f30 = 12500.0f;      // 0x46435000
        objA3.f34 = 6000.0f;       // 0x45bb8000
        objA3.f38 = 10000.0f;      // 0x461c4000
        objA3.f3c = 5000.0f;       // 0x459c4000
        objA3.f40 = 8208.5146f;    // 0x4600420f
        objA3.f44 = 8208.5146f;    // 0x4600420f
        objA3.f48 = 6250.0f;       // 0x45c35000
        objA3.f4c = 15.0f;         // 0x41700000
        objA3.id = i;
        ret = cam_hover_rig_create(&objA3);
        cam_rig_set_camera(ret, *itemPtr);
        cam_race_slots_add((ItemList *)statePtr, (u32)ret);

        // Object 4 (first call with objB1)
        objB1.unk18 = 0;
        objB1.f4 = 0.1f;         // 0x3dcccccd
        objB1.unkc = 0;
        objB1.f24 = 60.0f;         // 0x42700000
        objB1.f28 = 20.0f;         // 0x41a00000
        objB1.s2c = 2;
        objB1.s2e = 1;
        objB1.f0 = 1.3962635f;     // 0x3fb2b8c3
        objB1.f1c = -1.25f;        // 0xbfa00000
        if (D_001F20B8 < 2) {
            objB1.unk14 = 0x3e700000;
            objB1.f20 = 0.375f;    // 0x3ec00000
        } else {
            objB1.unk14 = 0x3e300000;
            objB1.f20 = 0.3125f;   // 0x3ea00000
        }
        objB1.id = i;
        ret = cam_chase_rig_create(&objB1);
        cam_rig_set_camera(ret, *itemPtr);
        cam_race_slots_add((ItemList *)statePtr, (u32)ret);

        // Object 4 (second call reusing objB1)
        objB1.f1c = -1.0f;         // 0xbf800000
        if (D_001F20B8 < 2) {
            objB1.unk14 = 0x3d800000;
            objB1.f20 = 0.375f;    // 0x3ec00000
        } else {
            objB1.unk14 = 0x3df33333;
            objB1.f20 = 0.3125f;   // 0x3ea00000
        }
        ret = cam_chase_rig_create(&objB1);
        cam_rig_set_camera(ret, *itemPtr);
        cam_race_slots_add((ItemList *)statePtr, (u32)ret);

        // Object 5
        objC1.flag = 1;
        objC1.f0 = 1.3962635f;     // 0x3fb2b8c3
        objC1.f4 = 0.1f;         // 0x3dcccccd
        objC1.unkc = 0;
        objC1.id = i;
        ret = cam_rig_fixed_create(&objC1);
        cam_rig_set_camera(ret, *itemPtr);
        cam_race_slots_add((ItemList *)statePtr, (u32)ret);

        // Object 6
        objB2.unk18 = 0;
        objB2.f0 = 1.3962635f;     // 0x3fb2b8c3
        objB2.f4 = 0.1f;         // 0x3dcccccd
        objB2.unkc = 0;
        objB2.f24 = 120.0f;        // 0x42f00000
        objB2.f28 = 25.0f;         // 0x41c80000
        objB2.s2c = 2;
        objB2.s2e = 0;
        objB2.f1c = -1.25f;        // 0xbfa00000
        objB2.unk14 = 0x3e700000;
        if (D_001F20B8 < 2) {
            objB2.f20 = 0.5f;      // 0x3f000000
        } else {
            objB2.f20 = 0.34375f;  // 0x3eb00000
        }
        objB2.id = i;
        ret = cam_chase_rig_create(&objB2);
        cam_rig_set_camera(ret, *itemPtr);
        cam_race_slots_add((ItemList *)statePtr, (u32)ret);

        if (D_001F20B8 < 2) {
            *(u32 *)(statePtr + 0x2c) = (u32)sourceData[0x23d];
        } else {
            *(u32 *)(statePtr + 0x2c) = (u32)sourceData[0x23e];
        }

        cam_race_push_intro_slot(i);

        statePtr += 0x30;
        itemPtr++;
        sourceData++;
    }
}
