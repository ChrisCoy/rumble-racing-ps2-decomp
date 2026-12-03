/* @orig func_001463D0 0x001463D0 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void util_mem_copy(void *, void *, s32);
extern u32  math_rand_next_b(void);
extern void obf_node_set_texturing(void *node, s32 setFlag);
extern void *fx_spawn_timed_burst(void *);
extern void car_apply_boost_impulse(void *, f32, f32, f32);
extern void fx_burst_spawn(void *);
extern u32  fx_orbit_create(void *);

/*
 * Jumptable and global data references
 */
extern void *D_001E7CA0[];
extern u8 D_001E12A0[];

/*
 * func_001463D0:
 * State/event handler dispatching on action_id (param_2).
 * Operates on context object passed in param_1 ($s3 / $a0).
 */
void car_powerup_dispatch_effect(void *ctx, u32 action_id) {
    u8 *p = (u8 *)ctx;

    switch (action_id) {
    case 8: {
        u8 *obj = *(u8 **)(p + 0xEC);
        if (*(u32 *)(obj + 0xA34) == 0) {
            u32 sp_struct[8] __attribute__((aligned(16)));
            sp_struct[0] = 0;
            sp_struct[1] = (u32)(*(u8 **)(obj + 0xC) + 0xA0);
            sp_struct[2] = (u32)(*(u8 **)(obj + 0x10) + 0x10);
            sp_struct[3] = 3;
            sp_struct[4] = 0x3F000000; /* 0.5f */
            sp_struct[5] = 0x3E99999A; /* 0.3f */
            sp_struct[6] = 0;
            sp_struct[7] = 0x3CB33333; /* 0.021875f */

            *(u32 *)(obj + 0xA34) = fx_orbit_create(sp_struct);
        }
        *(u32 *)(obj + 0x9F4) |= 0x2000;
        *(u32 *)(obj + 0x1C) |= 0x10000;
        break;
    }

    case 10: {
        u8 *obj = *(u8 **)(p + 0xEC);
        *(u32 *)(obj + 0x9F4) |= 4;
        break;
    }

    case 2: {
        u8 *obj = *(u8 **)(p + 0xEC);
        u8 *target = *(u8 **)(obj + 0xC);
        void *res = fx_spawn_timed_burst(target + 0xA0);
        obj = *(u8 **)(p + 0xEC);
        *(void **)(obj + 0x914) = res;
        *(f32 *)(obj + 0xB14) = 3.0f; /* 0x40400000 */
        *(u32 *)(obj + 0x9F4) |= 0x80;

        u8 *sub = **(u8 ***)(obj + 0x14);
        u8 *arr = *(u8 **)(sub + 0x70);
        s32 i;
        for (i = 0; i < 4; i++) {
            u8 *item = *(u8 **)(arr + 0x10 + i * 4);
            if (item != NULL) {
                s16 count = *(s16 *)(*(u8 **)(item + 0x10));
                while (count > 0) {
                    void *ptr = ((void **)(*(u8 **)(item + 0x18)))[count - 1];
                    obf_node_set_texturing(ptr, 0);
                    count--;
                }
            }
        }
        *(u32 *)(*(u8 **)(*(u8 **)(obj + 0x14)) + 0x78) |= 8;
        break;
    }

    case 7: /* falls through into the 0x6B0 block below (original has no branch) */ {
        u8 *obj = *(u8 **)(p + 0xEC);
        s32 i;
        for (i = 0; i < 4; i++) {
            u8 *item = *(u8 **)(obj + 0x8F4 + i * 4);
            if (item != NULL) {
                *(u32 *)(item + 0x628) |= 1;
                *(f32 *)(*(u8 **)(obj + 0x8F4 + i * 4) + 0x3C) = 1.0f; /* 0x3F800000 */
            }
        }
        *(u32 *)(obj + 0x9F4) |= 0x10;
        /* no break */
    }

    /* (no case of its own) */ {
        u8 *obj = *(u8 **)(p + 0xEC);
        if (*(u8 *)(obj + 0x6B0) != 0) {
            f32 fval;
            if ((math_rand_next_b() & 1) == 0) {
                fval = -1.5707964f; /* 0xBFC90FDB */
            } else {
                fval = 1.5707964f;  /* 0x3FC90FDB */
            }
            *(f32 *)(*(u8 **)(obj + 0xC) + 0x84) = fval;
            *(f32 *)(obj + 0x9F0) = -1.0f; /* 0xBF800000 */
            *(u32 *)(obj + 0x9F4) |= 0x400;
            *(u32 *)(obj + 0x1C) |= 0x20000000;
        }
        break;
    }

    case 6: {
        u8 *obj = *(u8 **)(p + 0xEC);
        *(u32 *)(obj + 0x9F4) |= 0x20;
        *(f32 *)(obj + 0x9E0) = 1.0f; /* 0x3F800000 */

        u8 *info = *(u8 **)(obj + 0xA08);
        u8 idx = *(u8 *)(info + 0x137);
        /* Address calculation relative to global table */
        extern u8 D_00000A82[];
        if (D_00000A82[idx * 8] == 0x1E || *(s32 *)(obj + 0x74) == 1) {
            s32 i = 0;
            while (i < *(s32 *)(obj + 0x960)) {
                u8 *sub = *(u8 **)(obj + 0x974 + i * 48);
                if (sub != NULL) {
                    util_mem_copy(sub + 0x10, D_001E12A0, 0x80);
                }
                i++;
            }
        }
        break;
    }

    case 0: {
        u8 *obj = *(u8 **)(p + 0xEC);
        *(u32 *)(obj + 0x9F4) |= 0x40;

        s32 i = 0;
        while (i < *(s32 *)(obj + 0x960)) {
            u8 *entry = *(u8 **)(obj + 0x970 + i * 48);
            if (entry != NULL) {
                *(u32 *)(entry + 0x94) = 0x3D1374BC;
                *(u32 *)(entry + 0x90) = 0x3D1374BC;
                *(u32 *)(entry + 0x98) = 0x3D;
                *(u32 *)(entry + 0x9C) = 2;
            }
            i++;
        }
        break;
    }

    case 9: {
        u8 sp_data[0x50] __attribute__((aligned(16)));
        *(u32 *)(sp_data + 0x00) = 3;
        /* sqc2 vf0: (0, 0, 0, 1.0) */
        *(u32 *)(sp_data + 0x10) = 0;
        *(u32 *)(sp_data + 0x14) = 0;
        *(u32 *)(sp_data + 0x18) = 0;
        *(f32 *)(sp_data + 0x1C) = 1.0f;
        *(u32 *)(sp_data + 0x04) = *(u32 *)(p + 0xA8);
        *(u16 *)(sp_data + 0x08) = *(u16 *)(p + 0xC0);
        *(u8  *)(sp_data + 0x0A) = *(u8  *)(p + 0xC8);

        *(f32 *)(sp_data + 0x20) = 2.0f;        /* 0x40000000 */
        *(s32 *)(sp_data + 0x24) = -1;
        *(f32 *)(sp_data + 0x28) = 0.375f;      /* 0x3EC00000 */
        *(f32 *)(sp_data + 0x2C) = 0.375f;      /* 0x3EC00000 */
        *(f32 *)(sp_data + 0x30) = 11.25f;      /* 0x41340000 */
        *(f32 *)(sp_data + 0x34) = 0.1875f;     /* 0x3E400000 */
        *(u32 *)(sp_data + 0x38) = 0;
        *(f32 *)(sp_data + 0x3C) = 7.1875f;     /* 0x40E60000 */
        *(f32 *)(sp_data + 0x40) = 0.5f;        /* 0x3F000000 */
        *(f32 *)(sp_data + 0x44) = 0.5f;        /* 0x3F000000 */
        *(u32 *)(sp_data + 0x48) = 0x3F333333;  /* 0.7f */
        *(f32 *)(sp_data + 0x4C) = 0.5f;        /* 0x3F000000 */

        fx_burst_spawn(sp_data);

        u8 *obj = *(u8 **)(p + 0xEC);
        car_apply_boost_impulse(obj, 0.5f, 0.0f, 0x1.e098d4p+0f); /* 0x3F000000, 0x0, 0x3FF04C6A */
        break;
    }

    case 1: {
        u8 *obj = *(u8 **)(p + 0xEC);
        *(u32 *)(obj + 0x9F4) |= 8;
        *(u32 *)(obj + 0x1C) |= 0x10000;
        car_apply_boost_impulse(obj, 0.5f, 0.0f, 0x1.e098d4p+0f); /* 0x3F000000, 0x0, 0x3FF04C6A */
        break;
    }

    default:
        break;
    }
}
