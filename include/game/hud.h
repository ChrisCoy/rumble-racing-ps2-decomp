#ifndef READABLE_HUD_H
#define READABLE_HUD_H

#include "ps2types.h"

/*
 * HUD 2D sprite & text animation manager (0x001D5780..0x001D67A0).
 *
 * Types only: headers under include/ are not alias-mapped by
 * ps2tr/names.py, so extern declarations stay in each .c file.
 */

#define HUD_TEXT_POOL_CAPACITY    50
#define HUD_TEXT_NODE_SIZE        0xC0
#define HUD_SPRITE_POOL_CAPACITY  40
#define HUD_SPRITE_NODE_SIZE      0x1840
#define HUD_SPRITE_TWEEN_OFFSET   0x60
#define HUD_SPRITE_SUB_OFFSET     0x11F0
#define HUD_TWEEN_RING_CAPACITY   20
#define HUD_TWEEN_SLOT_SIZE       0xE0
#define HUD_TWEEN_SRC_SIZE        0xB0

typedef struct HudPool {
    void *buffer;        /* +0x00: backing array (capacity * node_size) */
    void *active;        /* +0x04: circular doubly-linked active list head */
    void *free_list;     /* +0x08: circular doubly-linked free list head */
    s32   capacity;      /* +0x0C: 50 (text) or 40 (sprite) */
    s32   active_count;  /* +0x10 */
    s32   free_count;    /* +0x14 */
    f32   origin_x;      /* +0x18 */
    f32   origin_y;      /* +0x1C */
    f32   scale_z;       /* +0x20 */
} HudPool;

typedef struct HudAnimMgr {
    HudPool text_pool;    /* +0x00 */
    HudPool sprite_pool;  /* +0x24 */
    f32     timer;        /* +0x48 */
} HudAnimMgr;

typedef struct HudTweenRing {
    u8  slots[HUD_TWEEN_RING_CAPACITY * HUD_TWEEN_SLOT_SIZE]; /* +0x0000 */
    s32 write_idx;                                            /* +0x1180 */
    s32 read_idx;                                             /* +0x1184 */
    s32 count;                                                /* +0x1188 */
} HudTweenRing;

typedef struct HudSpriteSub {
    u8  pad_000[0x608];
    u32 param_a;         /* +0x608 */
    u8  pad_60C[0x04];
    s8  blink_active;    /* +0x610 */
    u8  blink_flag;      /* +0x611 */
    u8  pad_612[0x02];
    f32 blink_rate;      /* +0x614 */
    f32 blink_phase;     /* +0x618 */
    f32 blink_scale;     /* +0x61C */
    u32 blink_timer;     /* +0x620 */
    u8  pad_624[0x04];
    s32 blink_cycles;    /* +0x628 */
    u8  pad_62C[0x0C];
    u32 param_b;         /* +0x638 */
} HudSpriteSub;

typedef struct HudVisualDesc {
    u8  kind;            /* +0x00: 0 = text label, 1 = texture sprite */
    u8  pad_01[0x03];
    union {
        struct {
            char text[0x40];  /* +0x04 */
            u32  style;       /* +0x44 */
        } label;
        struct {
            u8 *tex_entry;    /* +0x04: pointer to 0x48-byte TexBank entry */
            f32 half_w;       /* +0x08: 0.5 * width / 512.0 */
            f32 half_h;       /* +0x0C: 0.5 * height / 448.0 */
        } sprite;
    } u;
} HudVisualDesc;

_Static_assert(sizeof(HudPool) == 0x24, "HudPool size");
_Static_assert(__builtin_offsetof(HudPool, active) == 0x04, "HudPool.active");
_Static_assert(__builtin_offsetof(HudPool, free_list) == 0x08, "HudPool.free_list");
_Static_assert(__builtin_offsetof(HudPool, active_count) == 0x10, "HudPool.active_count");
_Static_assert(__builtin_offsetof(HudPool, origin_x) == 0x18, "HudPool.origin_x");
_Static_assert(__builtin_offsetof(HudPool, scale_z) == 0x20, "HudPool.scale_z");

_Static_assert(__builtin_offsetof(HudAnimMgr, sprite_pool) == 0x24, "HudAnimMgr.sprite_pool");
_Static_assert(__builtin_offsetof(HudAnimMgr, timer) == 0x48, "HudAnimMgr.timer");

_Static_assert(__builtin_offsetof(HudTweenRing, write_idx) == 0x1180, "HudTweenRing.write_idx");
_Static_assert(__builtin_offsetof(HudTweenRing, read_idx) == 0x1184, "HudTweenRing.read_idx");
_Static_assert(__builtin_offsetof(HudTweenRing, count) == 0x1188, "HudTweenRing.count");

_Static_assert(__builtin_offsetof(HudSpriteSub, param_a) == 0x608, "HudSpriteSub.param_a");
_Static_assert(__builtin_offsetof(HudSpriteSub, blink_active) == 0x610, "HudSpriteSub.blink_active");
_Static_assert(__builtin_offsetof(HudSpriteSub, blink_flag) == 0x611, "HudSpriteSub.blink_flag");
_Static_assert(__builtin_offsetof(HudSpriteSub, blink_rate) == 0x614, "HudSpriteSub.blink_rate");
_Static_assert(__builtin_offsetof(HudSpriteSub, blink_phase) == 0x618, "HudSpriteSub.blink_phase");
_Static_assert(__builtin_offsetof(HudSpriteSub, blink_scale) == 0x61C, "HudSpriteSub.blink_scale");
_Static_assert(__builtin_offsetof(HudSpriteSub, blink_timer) == 0x620, "HudSpriteSub.blink_timer");
_Static_assert(__builtin_offsetof(HudSpriteSub, blink_cycles) == 0x628, "HudSpriteSub.blink_cycles");
_Static_assert(__builtin_offsetof(HudSpriteSub, param_b) == 0x638, "HudSpriteSub.param_b");

_Static_assert(__builtin_offsetof(HudVisualDesc, u.label.text) == 0x04, "HudVisualDesc.label.text");
_Static_assert(__builtin_offsetof(HudVisualDesc, u.label.style) == 0x44, "HudVisualDesc.label.style");
_Static_assert(__builtin_offsetof(HudVisualDesc, u.sprite.tex_entry) == 0x04, "HudVisualDesc.sprite.tex_entry");
_Static_assert(__builtin_offsetof(HudVisualDesc, u.sprite.half_w) == 0x08, "HudVisualDesc.sprite.half_w");
_Static_assert(__builtin_offsetof(HudVisualDesc, u.sprite.half_h) == 0x0C, "HudVisualDesc.sprite.half_h");

#endif /* READABLE_HUD_H */
