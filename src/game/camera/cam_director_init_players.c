/* @orig func_0015CCB0 0x0015CCB0 */
#include "ps2types.h"

// Forward declaration of callee types
typedef struct State_0015C960 State_0015C960;
typedef struct FixedList10 FixedList10;

// Callees
extern void cam_slot_list_clear(u8 *state);
extern void cam_slot_list_add(u8 *list, u32 value);
extern void cam_rig_set_camera(u8 *base, u32 value);
extern u32  cam_rig_free_create(void *param);
extern u32  cam_rig_fixed_create(void *param);
extern u32  cam_hover_rig_create(void *param);
extern u32  cam_rig_mount_create(void *param);
extern u32  cam_chase_rig_create(void *param);
extern u32  cam_orbit_rig_create(void *param);

// Globals accessed via gp offset in original MIPS binary
#define D_0015CCB0_gp_4f0 ((u8 *)(ps2_gp + 0x4F0))
#define D_0015CCB0_gp_4a8 ((u32 *)(ps2_gp + 0x4A8))
#define D_0015CCB0_gp_9c8 ((s32)GP32(0x9C8))

/*
 * func_0015CCB0:
 * Iterates through a set of items, initializing various parameter structures
 * on the stack and registering each with func_00157BA0 and func_0015C970.
 */
void cam_director_init_players(void) {
    u8 *state_ptr = D_0015CCB0_gp_4f0;
    u32 *val_ptr = D_0015CCB0_gp_4a8;
    s32 i;

    for (i = 0; i < D_0015CCB0_gp_9c8; i++) {
        cam_slot_list_clear(state_ptr);

        // Subtask 1: func_00158530
        {
            struct {
                u32 f0;
                u32 f4;
                u32 f8;  // unused/pad
                u32 fc;
                u32 f10; // unused/pad
                u32 f14;
                u32 id;
                u32 f1c;
                u32 ret;
            } s1;
            s1.f0 = 0x3fb2b8c3;
            s1.f4 = 0;
            s1.fc = 0;
            s1.f14 = (u32)i;
            s1.id = 0;
            s1.f1c = 0x10000;
            s1.ret = 0;
            u32 res = cam_rig_free_create(&s1);
            cam_rig_set_camera((u8 *)res, *val_ptr);
            cam_slot_list_add(state_ptr, res);
        }

        // Subtask 2: func_0015AA00
        {
            struct {
                u32 f0;
                u32 f4;
                u32 f8;  // pad
                u32 fc;
                u32 f10; // pad
                u32 id;
                u32 f18;
                u32 pad1c;
                u32 f20;
                u32 f24;
                u32 f28;
                u32 f2c;
                u32 f30;
                u32 f34;
                u32 f38;
                u32 f3c;
                u32 f40;
                u32 f44;
                u32 f48;
                u32 f4c;
                u32 f50;
                u32 pad54[3];
                u32 f60;
                u32 f64;
            } s2 __attribute__((aligned(16)));
            s2.f0 = 0x3fb2b8c3;
            s2.f4 = 0x3ecccccd;
            s2.fc = 0x3cf5c28f;
            s2.id = (u32)i;
            s2.f18 = 0;
            s2.f20 = 0x3ea00000;
            s2.f24 = 0;
            s2.f28 = 0x3f480000;
            s2.f2c = 0x3f800000;
            s2.f30 = 0x3ee00000;
            s2.f34 = 0x3e800000;
            s2.f38 = 0x3f200000;
            s2.f3c = 0x3f800000;
            s2.f40 = 0x40490fdb;
            s2.f44 = 0x406a9280;
            s2.f48 = 0;
            s2.f4c = 0x3ea0d97c;
            s2.f50 = 0;
            s2.f60 = 2;
            s2.f64 = 0;
            u32 res = cam_rig_mount_create(&s2);
            cam_rig_set_camera((u8 *)res, *val_ptr);
            cam_slot_list_add(state_ptr, res);
        }

        // Subtask 3: func_0015A310
        {
            struct {
                u32 f0;
                u32 f4;
                u32 f8; // pad
                u32 fc;
                u32 f10; // pad
                u32 id;
                u32 f18;
                u32 f1c;
                u32 f20;
                u32 f24;
                u32 f28;
                u32 f2c;
                u32 f30;
                u32 f34;
                u32 f38;
                u32 f3c;
                u32 f40;
                u32 f44;
                u32 f48;
                u32 f4c;
            } s3;
            s3.f0 = 0x3fb2b8c3;
            s3.f4 = 0x3e19999a;
            s3.fc = 0x3c23d70a;
            s3.id = (u32)i;
            s3.f18 = 0;
            s3.f1c = 0x3fc80000;
            s3.f20 = 0x400c0000;
            s3.f24 = 0;
            s3.f28 = 0x3ee00000;
            s3.f2c = 0x3f700000;
            s3.f30 = 0x461c4000;
            s3.f34 = 0x461c4000;
            s3.f38 = 0x469c4000;
            s3.f3c = 0x469c4000;
            s3.f40 = 0x46406317;
            s3.f44 = 0x45c06317;
            s3.f48 = 0x455ac000;
            s3.f4c = 0x41200000;
            u32 res = cam_hover_rig_create(&s3);
            cam_rig_set_camera((u8 *)res, *val_ptr);
            cam_slot_list_add(state_ptr, res);
        }

        // Subtask 4: func_0015BEC0
        {
            struct {
                u32 f0;
                u32 f4;
                u32 f8; // pad
                u32 fc;
                u32 f10; // pad
                u32 id;
                u32 f18;
                u32 f1c;
                u32 f20;
                u32 f24;
                u32 f28;
            } s4;
            s4.f0 = 0x3fb2b8c3;
            s4.f4 = 0;
            s4.fc = 0;
            s4.id = (u32)i;
            s4.f18 = 0;
            s4.f1c = 0x3fc80000;
            s4.f20 = 0;
            s4.f24 = 0;
            s4.f28 = 0x3e490fdb;
            u32 res = cam_orbit_rig_create(&s4);
            cam_rig_set_camera((u8 *)res, *val_ptr);
            cam_slot_list_add(state_ptr, res);
        }

        // Subtask 5: func_0015BB90
        {
            struct {
                u32 f0;
                u32 f4;
                u32 f8; // pad
                u32 fc;
                u32 f10; // pad
                u32 id;
                u32 f18;
                u32 f1c;
                u32 f20;
                u32 f24;
                u32 f28;
                u32 f2c;
                u16 f30;
                u16 f32;
            } s5;
            s5.f0 = 0x3fb2b8c3;
            s5.f4 = 0;
            s5.fc = 0;
            s5.id = (u32)i;
            s5.f18 = 0;
            s5.f1c = 0xbf960000;
            s5.f20 = 0x3f0c0000;
            s5.f24 = 0;
            s5.f28 = 0x42b40000;
            s5.f2c = 0x41a00000;
            s5.f30 = 2;
            s5.f32 = 3;
            u32 res = cam_chase_rig_create(&s5);
            cam_rig_set_camera((u8 *)res, *val_ptr);
            cam_slot_list_add(state_ptr, res);
        }

        // Subtask 6: func_00158820
        {
            struct {
                u32 f0;
                u32 f4;
                u32 f8; // pad
                u32 fc;
                u32 f10; // pad
                u32 id;
                u32 f18;
            } s6;
            s6.f0 = 0x3fb2b8c3;
            s6.f4 = 0;
            s6.fc = 0;
            s6.id = (u32)i;
            s6.f18 = 1;
            u32 res = cam_rig_fixed_create(&s6);
            cam_rig_set_camera((u8 *)res, *val_ptr);
            cam_slot_list_add(state_ptr, res);
        }

        // Subtask 7: func_0015AA00
        {
            struct {
                u32 f0;
                u32 f4;
                u32 f8; // pad
                u32 fc;
                u32 f10; // pad
                u32 id;
                u32 f18;
                u32 pad1c;
                u32 f20;
                u32 f24;
                u32 f28;
                u32 f2c;
                u32 f30;
                u32 f34;
                u32 f38;
                u32 f3c;
                u32 f40;
                u32 f44;
                u32 f48;
                u32 f4c;
                u32 f50;
                u32 f54;
                u32 f58;
                u32 f5c;
                u32 f60;
                u32 f64;
            } s7;
            s7.f0 = 0x3fb2b8c3;
            s7.f4 = 0x3ecccccd;
            s7.fc = 0x3cf5c28f;
            s7.id = (u32)i;
            s7.f18 = 0;
            s7.f20 = 0x3e200000;
            s7.f24 = 0x3d000000;
            s7.f28 = 0xbe900000;
            s7.f2c = 0x3f800000;
            s7.f30 = 0xbe200000;
            s7.f34 = 0x3d000000;
            s7.f38 = 0xbe900000;
            s7.f3c = 0x3f800000;
            s7.f40 = 0;
            s7.f44 = 0;
            s7.f48 = 0;
            s7.f4c = 0;
            s7.f50 = 0;
            s7.f54 = 0;
            s7.f58 = 0;
            s7.f5c = 1;
            s7.f60 = 2;
            s7.f64 = 1;
            u32 res = cam_rig_mount_create(&s7);
            cam_rig_set_camera((u8 *)res, *val_ptr);
            cam_slot_list_add(state_ptr, res);
        }

        // Subtask 8: func_0015AA00
        {
            struct {
                u32 f0;
                u32 f4;
                u32 f8; // pad
                u32 fc;
                u32 f10; // pad
                u32 id;
                u32 f18;
                u32 pad1c;
                u32 f20;
                u32 f24;
                u32 f28;
                u32 f2c;
                u32 pad30[4];
                u32 f40;
                u32 pad44;
                u32 f48;
                u32 pad4c;
                u32 f50;
                u32 pad54[3];
                u32 f60;
                u32 f64;
            } s8;
            s8.f0 = 0x3fb2b8c3;
            s8.f4 = 0x3ecccccd;
            s8.fc = 0x3cf5c28f;
            s8.id = (u32)i;
            s8.f18 = 0;
            s8.f20 = 0;
            s8.f24 = 0xbd4ccccd;
            s8.f28 = 0x3f700000;
            s8.f2c = 0x3f800000;
            s8.f40 = 0x40490fdb;
            s8.f48 = 0xbe860a92;
            s8.f50 = 0;
            s8.f60 = 1;
            s8.f64 = 0;
            u32 res = cam_rig_mount_create(&s8);
            cam_rig_set_camera((u8 *)res, *val_ptr);
            cam_slot_list_add(state_ptr, res);
        }

        // Subtask 9: func_0015A310
        {
            struct {
                u32 f0;
                u32 f4;
                u32 f8; // pad
                u32 fc;
                u32 f10; // pad
                u32 id;
                u32 f18;
                u32 f1c;
                u32 f20;
                u32 f24;
                u32 f28;
                u32 f2c;
                u32 f30;
                u32 f34;
                u32 f38;
                u32 f3c;
                u32 f40;
                u32 f44;
                u32 f48;
                u32 f4c;
            } s9;
            s9.f0 = 0x3fb2b8c3;
            s9.f4 = 0x3e19999a;
            s9.fc = 0x3c23d70a;
            s9.id = (u32)i;
            s9.f18 = 0;
            s9.f1c = 0x40480000;
            s9.f20 = 0x408c0000;
            s9.f24 = 0;
            s9.f28 = 0x3f700000;
            s9.f2c = 0x3f700000;
            s9.f30 = 0x461c4000;
            s9.f34 = 0x461c4000;
            s9.f38 = 0x469c4000;
            s9.f3c = 0x469c4000;
            s9.f40 = 0x46406317;
            s9.f44 = 0x45c06317;
            s9.f48 = 0x455ac000;
            s9.f4c = 0x41200000;
            u32 res = cam_hover_rig_create(&s9);
            cam_rig_set_camera((u8 *)res, *val_ptr);
            cam_slot_list_add(state_ptr, res);
        }

        state_ptr += 0x30;
        val_ptr += 1;
    }
}
