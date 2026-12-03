/* @orig func_00180240 0x00180240 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void fx_emitter_desc_init_preset(void *obj, s32 unused_a1, u32 param_a2, f32 param_f12, f32 param_f13);
extern s32  fx_emitter_spawn_particles(s32 handle, s32 param_2, void *pos, s32 param_4, s32 param_5);
extern s32  fx_obj_spawn(void *obj);
extern void *track_raycast_walls(f32 *p0, f32 *p1, f32 *out_normal);
extern s32 car_apply_powerup_status(void *obj, s32 type, s32 amount, s32 flag);
extern s32  fx_burst_spawn(void *config);
extern void audio_play_3d_sfx(s32 type, void *target, f32 param_f12, f32 param_f13);
extern void hud_show_banner(u32 id, s32 mode, f32 intensity);

/*
 * Struct definitions matching memory layout
 */
typedef struct SubTargetInfo {
    u8 pad_00[0xc0];
    u16 id;             /* 0xc0 */
    u8 pad_c2[0x6];
    u8 team;            /* 0xc8 */
} SubTargetInfo;

typedef struct TargetContext {
    u8 pad_00[0x3c];
    u32 value_3c;       /* 0x3c */
    u8 pad_40[0x8];
    SubTargetInfo *info;/* 0x48 */
} TargetContext;

typedef struct Entity {
    u8 pad_00[0x30];
    f32 dir[4];         /* 0x30 */
    f32 pos[4];         /* 0x40 */
    u8 pad_50[0x24];
    f32 rot_y;          /* 0x74 */
    u8 pad_78[0x48];
    u16 id;             /* 0xc0 */
    u8 pad_c2[0x4];
    u8 state;           /* 0xc6 */
    u8 pad_c7[0x1];
    u8 team;            /* 0xc8 */
    u8 pad_c9[0x57];
    u32 flags;          /* 0x120 */
    u8 pad_124[0x34];
    u8 *extra_data;     /* 0x158 */
} Entity;

typedef struct GlobalState {
    u8 pad_00[0x2c];
    s32 is_disabled;    /* 0x2c */
} GlobalState;

typedef struct EffectConfig {
    u32 flags;          /* 0xa0 */
    u32 unk_04;         /* 0xa4 */
    u16 target_id;      /* 0xa8 */
    u8 target_team;     /* 0xaa */
    u8 pad_ab[5];       /* 0xab */
    f32 pos[4];         /* 0xb0 */
    u32 unk_20;         /* 0xc0 */
    s32 unk_24;         /* 0xc4 */
    f32 scale;          /* 0xc8 */
    f32 half_scale;     /* 0xcc */
    f32 param_1;        /* 0xd0 */
    f32 param_2;        /* 0xd4 */
    f32 param_3;        /* 0xd8 */
    f32 range;          /* 0xdc */
    f32 color[4];       /* 0xe0 */
} EffectConfig;

/*
 * External Globals
 */
extern s32 D_001EB7E0[];
extern GlobalState *D_001F21C0;
extern s32 D_001F21D0;
extern s32 D_001F2270;
extern Entity *D_001F2280[];
extern Entity *D_001F22A0;
extern Entity *D_001F22A4;
extern u32 D_001F2750[][16];
extern s32 D_001F27D0[];

extern f32 sqrtf(f32);

/*
 * Area-of-effect damage, status application, and visual effect generation for weapons/hazards.
 */
/* The original uses only s0..s6 / $f20: keep GCC off s7, s8 and $f21+ (also keeps this frame small). */
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f21 __asm__("$f21");
register f32 __res_f22 __asm__("$f22");
register f32 __res_f23 __asm__("$f23");
register f32 __res_f24 __asm__("$f24");
register f32 __res_f25 __asm__("$f25");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

void actor_prop_trigger_explosion(f32 *origin, s32 effect_type, TargetContext *ctx) {
    /* The original's locals live at fixed offsets of its 512-byte frame and callees read their unwritten (stale)
       parts / use more than this C code knows about (00134230 uses ~0x110 bytes of effect_buf): check_pos sp+144,
       config sp+160, effect_buf sp+240, temp_pos sp+336. This C frame holds only register saves (< 144 bytes) and
       frame_parity grows it to 512 at the top, so they are built in place in untouched padding. */
    EffectConfig *cfgp;
    u8 *effect_buf;
    f32 *temp_pos;
    f32 *check_pos;
#define config (*cfgp)
    f32 dx, dz, dist_sq, dist, factor;
    s32 amount;
    s32 i;
    u16 filter_id;
    u8 filter_team;
    u8 recorded_flag;

    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); check_pos = (__typeof__(check_pos))(sb_ + 144); }   /* opaque $sp + 144 */
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); cfgp = (__typeof__(cfgp))(sb_ + 160); }   /* opaque $sp + 160 */
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); effect_buf = (__typeof__(effect_buf))(sb_ + 240); }   /* opaque $sp + 240 */
    { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); temp_pos = (__typeof__(temp_pos))(sb_ + 336); }   /* opaque $sp + 336 */
    config.flags = 3;
    config.unk_04 = 0;

    if (ctx->info != NULL) {
        config.target_id = ctx->info->id;
        config.target_team = ctx->info->team;
    } else {
        config.target_id = 0xffff;
        config.target_team = 0xff;
    }

    config.pos[0] = origin[0];
    config.pos[1] = origin[1];
    config.pos[2] = origin[2];
    config.pos[3] = origin[3];
    config.unk_20 = 0;
    config.unk_24 = -1;
    config.scale = 0.75f;
    config.half_scale = config.scale / 2.0f;
    config.param_1 = 15.018656f;
    config.param_2 = 0.375f;
    config.param_3 = -0.375f;
    config.range = 7.5f;

    if (effect_type == 2) {
        /* exact bits from the original (0x3F19999A = 0.6) */
        *(u32 *)&config.color[0] = 0x3F19999Au;
        *(u32 *)&config.color[1] = 0x3F19999Au;
        *(u32 *)&config.color[2] = 0x3F800000u;
        *(u32 *)&config.color[3] = 0x3ECCCCCDu;
        config.flags = 7;
        fx_burst_spawn(&config);
        audio_play_3d_sfx(0x125, origin, 1.0f, 1.0f);
    } else if (effect_type == 7) {
        config.flags |= 0x10;
        *(u32 *)&config.color[0] = 0x3F000000u;
        *(u32 *)&config.color[1] = 0x3F000000u;
        *(u32 *)&config.color[2] = 0x3F000000u;
        *(u32 *)&config.color[3] = 0x3F19999Au;
        fx_burst_spawn(&config);
        fx_emitter_desc_init_preset(effect_buf, 0x3c, 0x14, 9.375f, 0.0f);
        temp_pos[0] = origin[0];
        temp_pos[1] = origin[1];
        temp_pos[2] = origin[2];
        temp_pos[3] = origin[3];
        {
            s32 em = fx_obj_spawn(effect_buf);   /* the original passes this handle on (not 0) */
            if (em != 0) {
                fx_emitter_spawn_particles(em, -1, temp_pos, 0, 0x14);
            }
        }
        audio_play_3d_sfx(0x16, origin, 1.0f, 1.0f);
    } else if (effect_type == 0) {
        *(u32 *)&config.color[0] = 0x3E4CCCCDu;
        *(u32 *)&config.color[1] = 0x3F666666u;
        *(u32 *)&config.color[2] = 0x3E4CCCCDu;
        *(u32 *)&config.color[3] = 0x3F19999Au;
        fx_burst_spawn(&config);
        fx_emitter_desc_init_preset(effect_buf, 0x3b, 0x14, 13.125f, 0.0f);
        temp_pos[0] = origin[0];
        temp_pos[1] = origin[1];
        temp_pos[2] = origin[2];
        temp_pos[3] = origin[3];
        {
            s32 em = fx_obj_spawn(effect_buf);   /* the original passes this handle on (not 0) */
            if (em != 0) {
                fx_emitter_spawn_particles(em, -1, temp_pos, 0, 0x14);
            }
        }
        audio_play_3d_sfx(0x16, origin, 1.0f, 1.0f);
    }

    if (ctx->info != NULL) {
        filter_id = ctx->info->id;
    } else {
        filter_id = 0xffff;
    }

    origin[1] += 0.3125f;
    recorded_flag = 0;

    for (i = 0; i < D_001F2270; i++) {
        Entity *ent = D_001F2280[i];
        if (ent == NULL) {
            continue;
        }

        if (ent->id == filter_id) {
            continue;
        }

        if (ctx->info != NULL && ctx->info->team == ent->team) {
            continue;
        }

        if ((ent->flags & 0x100) != 0) {
            continue;
        }

        dx = origin[0] - ent->pos[0];
        dz = origin[2] - ent->pos[2];
        dist_sq = dx * dx + dz * dz;

        if (dist_sq >= 56.25f) {
            continue;
        }

        dist = sqrtf(dist_sq);

        if (dist > 0.3125f) {
            check_pos[0] = ent->pos[0];
            check_pos[1] = ent->pos[1] + 0.3125f;
            check_pos[2] = ent->pos[2];
            check_pos[3] = ent->pos[3];

            if (track_raycast_walls(check_pos, (f32 *)origin, NULL) != NULL) {
                check_pos[0] = ent->pos[0] + ent->dir[0] * ent->rot_y;
                check_pos[1] = ent->pos[1] + ent->dir[1] * ent->rot_y;
                check_pos[2] = ent->pos[2] + ent->dir[2] * ent->rot_y;
                check_pos[3] = ent->pos[3] + ent->dir[3] * ent->rot_y;

                if (track_raycast_walls(check_pos, (f32 *)origin, NULL) != NULL) {
                    continue;
                }
            }
        }

        factor = (7.5f - dist) * 0.13333334f + 0.25f;
        if (factor < 0.0f) {
            factor = 0.0f;
        } else if (factor > 1.0f) {
            factor = 1.0f;
        }

        if (!recorded_flag && factor > 0.5f && D_001F21C0->is_disabled == 0) {
            Entity *selected = NULL;

            if (D_001F21D0 >= 1 && D_001F22A0->id == filter_id) {
                selected = D_001F22A0;
            } else if (D_001F21D0 > 1 && D_001F22A4->id == filter_id) {
                selected = D_001F22A4;
            }

            if (selected != NULL) {
                u8 index = *selected->extra_data;
                s32 count = D_001F27D0[index];
                recorded_flag = 1;
                if (count < 16) {
                    D_001F2750[index][count] = ctx->value_3c;
                    D_001F27D0[index] = count + 1;
                    recorded_flag = 1;
                }
            }
        }

        amount = (s32)((f32)D_001EB7E0[effect_type * 3] * factor);
        if (amount > 0) {
            car_apply_powerup_status(ent, effect_type, amount, 0);

            if (ent->state == 1) {
                s32 mode = 0xd;
                if (effect_type == 2) {
                    mode = 0xe;
                } else if (effect_type == 7) {
                    mode = 0x10;
                }
                hud_show_banner(*ent->extra_data, mode, factor);
            }
        }
    }
}
