/* @orig func_00147430 0x00147430 */
#include "ps2types.h"

/* Callee prototypes */
extern void fx_burst_spawn(void *param);
extern void fx_emitter_desc_init_preset(void *obj, s32 unused_a1, u32 param_a2, f32 param_f12, f32 param_f13);
extern s32  fx_obj_spawn(void *obj);
extern void fx_emitter_spawn_particles(s32 handle, s32 param_a1, void *vec, s32 unused_a3, s32 param_t0);
extern void audio_play_3d_sfx(u32 id, void *dest, f32 scaleX, f32 scaleY);

typedef struct Vector4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vector4;

typedef struct ParticleEffectParams {
    u32 type;           /* 0x20 */
    u32 flags;          /* 0x24 */
    u16 param_c0;       /* 0x28 */
    u8  param_c8;       /* 0x2a */
    u8  pad[5];
    Vector4 position;   /* 0x30 */
    f32 initial_f12;    /* 0x40 */
    s32 duration;       /* 0x44 (-1) */
    f32 scale_div_num;  /* 0x48 (0.75f) */
    f32 scale;          /* 0x4c (0.75f / 2.0f = 0.375f) */
    f32 speed;          /* 0x50 (15.018656f) */
    f32 angle_pitch;    /* 0x54 (0.375f) */
    f32 angle_yaw;      /* 0x58 (-0.375f) */
    f32 initial_f13;    /* 0x5c */
    f32 drag;           /* 0x60 (0.5f) */
    f32 gravity;        /* 0x64 (0.3f) */
    u32 unk68;          /* 0x68 (0) */
    f32 spread;         /* 0x6c (0.6f) */
} ParticleEffectParams;

typedef struct TargetObj {
    u8 pad_00[0xc0];
    u16 val_c0;
    u8 pad_c2[6];
    u8 val_c8;
} TargetObj;

/*
 * func_00147430
 *
 * Spawns a vehicle particle/collision effect and audio cue at a given position.
 * Takes source position vector ($a0), target entity pointer ($a1), and float parameters in $f12, $f13.
 */
void fx_spawn_impact_burst(const Vector4 *pos, const TargetObj *target, f32 param_f12, f32 param_f13)
{
    /* One block mirroring the original frame from sp+0x20: effect params at +0x00 (sp+0x20), the
     * func_0012FB80 output buffer at +0x50 (sp+0x70, the callee fills well past 0x60 bytes), position copy
     * at +0xB0 (sp+0xD0). Keeping the layout makes callees see the same stale stack contents. */
    /* GCC: an aligned(16) local forces a realigned 0x190 frame. One plain local at sp+0 instead (sp is 16-aligned:
     * frames are rounded), so the frame is 0x170 + 2 saved regs = 0x180 like the original. GCC saves its registers
     * at the TOP of the frame (the original at the bottom), and func_0012FB80 writes far past its buffer: keep the
     * block at the bottom so that overflow stays inside the local. */
    u8 area[0x170] __attribute__((aligned(8)));
    u8 *frame = area;
    ParticleEffectParams *eff = (ParticleEffectParams *)frame;
    u8 *buffer = frame + 0x50;
    s32 handle;

    eff->type = 3;
    eff->flags = 0;

    if (target == NULL) {
        eff->param_c0 = 0xffff;
        eff->param_c8 = 0xff;
    } else {
        eff->param_c0 = target->val_c0;
        eff->param_c8 = target->val_c8;
    }

    eff->position = *pos;
    eff->initial_f12 = param_f12;
    eff->duration = -1;
    eff->scale_div_num = 0.75f;
    eff->scale = 0.75f / 2.0f;
    eff->speed = 15.018656f;
    eff->angle_pitch = 0.375f;
    eff->angle_yaw = -0.375f;
    eff->initial_f13 = param_f13;
    eff->drag = 0.5f;
    eff->gravity = 0.3f;
    eff->unk68 = 0;
    eff->spread = 0.6f;

    fx_burst_spawn(eff);
    fx_emitter_desc_init_preset(buffer, 0x31, 0x14, 13.125f, 0.0f);

    /* original stack: local_pos (sp+0xD0) is buffer+0x60, i.e. part of the block func_00134230 reads */
    *(Vector4 *)(buffer + 0x60) = *pos;
    handle = fx_obj_spawn(buffer);
    if (handle != 0) {
        fx_emitter_spawn_particles(handle, -1, buffer + 0x60, 0, 0x14);
    }

    audio_play_3d_sfx(0x2b, (void *)pos, 1.5f, 1.0f);
}
