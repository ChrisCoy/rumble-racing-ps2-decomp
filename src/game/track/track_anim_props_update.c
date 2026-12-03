/* @orig func_001AE820 0x001AE820 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern f32 fmodf(f32, f32);
extern void math_euler_to_matrix(f32 rx, f32 ry, f32 rz, void *out);
extern void track_anim_props_update_audio(void);

/*
 * Globals accessed via $gp
 * 0xbc8($gp): D_001AE820_bc8 (or timer / delta time)
 * 0xbcc($gp): D_001AE820_bcc (or frame count / limit)
 * 0x1ff0($gp): head pointer to entity list
 */
extern s32 D_0025D8B8; /* Example GP base resolution or generic symbol */
/* Using address-named globals directly matching the offsets if known, or extern symbols */
#define D_001AE820_bc8  (*(s32 *)(ps2_gp + 0xBC8))
#define D_001AE820_bcc  (*(s32 *)(ps2_gp + 0xBCC))
#define D_001AE820_1ff0 (*(void **)(ps2_gp + 0x1FF0))

/*
 * VU0 / COP2 vector scale helper:
 * Scales the 4-vector at `addr` by scalar float `scale` using VU0 / macro instructions.
 * The disassembly uses:
 *   mfc1   $t0, scale
 *   dmtc2  $t0, $t3, 0
 *   vaddx / vmulx / ... (0x4beb4b18: vmulbc.xyzw vf18, vf18, vf09[x] or similar COP2 op)
 */
struct SubEntity {
    u8 pad0[0x8];
    s32 count;        /* 0x08 */
    u8 padC[0x8];
    void *data;       /* 0x14 */
};

struct Entity {
    u8 pad0[0xa0];
    f32 vec0[4];      /* 0xa0 */
    f32 vec1[4];      /* 0xb0 */
    f32 vec2[4];      /* 0xc0 */
    u8 padD0[0x40];
    void *ptr110;     /* 0x110 */
    u8 pad114[0x2c];
    f32 pos_x;        /* 0x140 */
    f32 pos_z;        /* 0x144 */
    f32 pos_y;        /* 0x148 */
    f32 scale_x;      /* 0x14c */
    f32 scale_y;      /* 0x150 */
    f32 scale_z;      /* 0x154 */
    f32 rate;         /* 0x158 */
    f32 limit;        /* 0x15c */
    u8 mode;          /* 0x160 */
    u8 flags;         /* 0x161 */
    u8 pad162[0x6];
    f32 step;         /* 0x168 */
    f32 anim_time;    /* 0x16c */
    struct SubEntity *sub; /* 0x170 */
    u8 pad174[0x8];
    struct Entity *next;   /* 0x17c */
};

/*
 * func_001AE820:
 * Updates animations, transforms, and keyframe state for an active entity list.
 */
void track_anim_props_update(void) {
    f32 f20_dt;
    f32 f21_limit;
    struct Entity *cur;
    s32 raw_bcc;

    /* Read gp-relative inputs */
    f20_dt = (f32)*(s32 *)&D_001AE820_bc8;
    raw_bcc = *(s32 *)&D_001AE820_bcc;
    f21_limit = (f32)raw_bcc;
    cur = (struct Entity *)D_001AE820_1ff0;

    if (raw_bcc >= 121) {
        f21_limit = 120.0f;
    } else if (raw_bcc < 0) {
        f21_limit = 0.0f;
    }

    for (; cur != NULL; cur = cur->next) {
        if (cur->mode != 0) {
            f32 offset_x = 0.0f;
            f32 offset_y = 0.0f;
            f32 offset_z = 0.0f;
            f32 scaled_dt = f20_dt * cur->rate;

            switch (cur->mode) {
            case 1:
                offset_y = scaled_dt;
                break;
            case 2:
                offset_x = scaled_dt;
                break;
            case 3:
                offset_z = scaled_dt;
                break;
            case 4: {
                f32 lim = cur->limit;
                f32 val = fmodf(scaled_dt, lim * 2.0f);
                if (val > lim) {
                    val = (lim * 2.0f) - val;
                }
                offset_y = val;
                break;
            }
            case 5: {
                f32 lim = cur->limit;
                f32 val = fmodf(scaled_dt, lim * 2.0f);
                if (val > lim) {
                    val = (lim * 2.0f) - val;
                }
                offset_x = val;
                break;
            }
            case 6: {
                f32 lim = cur->limit;
                f32 val = fmodf(scaled_dt, lim * 2.0f);
                if (val > lim) {
                    val = (lim * 2.0f) - val;
                }
                offset_z = val;
                break;
            }
            default:
                break;
            }

            /* Transform position with offsets into vector buffer */
            math_euler_to_matrix(cur->pos_x + offset_x, cur->pos_y + offset_y, cur->pos_z + offset_z, &cur->vec0);

            /* Scale vector rows by scale_x, scale_y, scale_z */
            cur->vec0[0] *= cur->scale_x;
            cur->vec0[1] *= cur->scale_x;
            cur->vec0[2] *= cur->scale_x;
            cur->vec0[3] *= cur->scale_x;

            cur->vec1[0] *= cur->scale_y;
            cur->vec1[1] *= cur->scale_y;
            cur->vec1[2] *= cur->scale_y;
            cur->vec1[3] *= cur->scale_y;

            cur->vec2[0] *= cur->scale_z;
            cur->vec2[1] *= cur->scale_z;
            cur->vec2[2] *= cur->scale_z;
            cur->vec2[3] *= cur->scale_z;
        }

        if (cur->sub != NULL) {
            s32 count = cur->sub->count;
            f32 anim = (cur->step * f21_limit) + cur->anim_time;
            s32 idx = (s32)anim;

            if ((cur->flags & 8) != 0) {
                s32 span = (count * 2) - 1;
                if (idx >= span) {
                    idx -= span;
                    anim -= (f32)span;
                }
                if (idx >= count) {
                    idx = span - idx;
                }
            } else {
                if (idx >= count) {
                    idx -= count;
                    anim -= (f32)count;
                }
            }

            cur->anim_time = anim;
            cur->ptr110 = *(void **)((u8 *)cur->sub + (idx * 8) + 0x14);
        }
    }

    track_anim_props_update_audio();
}
