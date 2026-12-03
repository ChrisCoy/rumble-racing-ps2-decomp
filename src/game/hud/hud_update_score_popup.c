/* @orig func_001D0620 0x001D0620 */
#include "ps2types.h"

/* Unknown callees */
extern void hud_format_score(void *dst, s32 val);
extern void hud_label_init(void *dst, void *src, s32 count);
extern void hud_text_pool_spawn(void *a0, void *a1);

/* Global data / constants */
extern f32 D_001EDC4C[];
extern f32 D_001EDC50[];

typedef struct ColorRgba {
    f32 r;
    f32 g;
    f32 b;
    f32 a;
} ColorRgba;

typedef struct SubState {
    u8 state;
    u8 pad1[3];
    f32 scale;
    f32 timer;
    u8 pad2[4];
    ColorRgba color;
    s32 currentPoints;
    s32 pendingPoints;
    f32 flashTimer;
} SubState;

typedef struct PlayerEntity {
    u8 pad0[0xB80];
    SubState sub;
    u8 padB80[0xC46 - (0xB80 + sizeof(SubState))];
    u8 carIndex;
    u8 dataBF0[0x9B];
    u8 nameString[1];
} PlayerEntity;

typedef struct SpawnParams {
    f32 unk00;
    f32 unk04;
    f32 unk08;
    f32 unk0C;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
    void *namePtr;
} SpawnParams;

/*
 * func_001D0620
 * Updates player entity UI score / flashing counter animation state.
 */
void hud_update_score_popup(f32 dt, PlayerEntity *player)
{
    ColorRgba tempColor;
    /* Same absolute stack addresses as the original (frame 0x140: text buffer sp+0x20, spawn buffer sp+0xA0; GCC's
     * two saved registers sit on top at 0x130). 001D63E0 copies the whole 0x90-byte spawn buffer, including header
     * bytes nobody wrote this call, so its stale contents must come from the same addresses as in the original. */
    struct {
        u8 pad0[0x20];
        u8 buf120[128];
        struct {
            u8 header[0x50];
            SpawnParams params;
            u8 pad88[8];
        } spawnBuf;
    } fr;
#define buf120 (fr.buf120)
#define spawnBuf (fr.spawnBuf)
    SubState *sub;

    player->sub.timer += dt;
    sub = &player->sub;

    if (sub->pendingPoints != 0) {
        if (sub->pendingPoints < 100) {
            sub->currentPoints += sub->pendingPoints;
            sub->pendingPoints = 0;
        } else {
            sub->currentPoints += 100;
            sub->pendingPoints -= 100;
        }
    }

    if (sub->flashTimer == 0.0f) {
        if ((sub->currentPoints / 25000) != ((sub->currentPoints + sub->pendingPoints) / 25000)) {
            sub->flashTimer = 0.2f;
        }
    }

    if (sub->flashTimer > 0.0f) {
        sub->flashTimer -= dt;
        if (sub->flashTimer < 0.0f) {
            sub->flashTimer = 0.0f;
        }
        tempColor.g = 0.45f;
    } else {
        tempColor.g = 0.95f;
    }

    tempColor.r = 0.95f;
    tempColor.b = 0.95f;
    tempColor.a = 0.5f;

    switch (sub->state) {
    case 4: {
        f32 t = sub->timer;
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 0.25f) {
            t = 0.25f;
        }
        sub->timer = t;
        sub->color = tempColor;
        sub->color.b = sub->timer * 4.0f;
        sub->scale = 1.5f - (sub->timer * 2.0f);
        if (sub->timer == 0.25f) {
            sub->timer = 0.0f;
            sub->state = 0;
        }
        break;
    }

    case 3: {
        f32 t = sub->timer;
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 0.1f) {
            t = 0.1f;
        }
        sub->timer = t;
        sub->color = tempColor;
        sub->color.b = 1.0f - (sub->timer * 10.0f);
        sub->scale = 1.0f + (sub->timer * 5.0f);
        if (sub->timer == 0.1f) {
            u32 carIdx;
            sub->timer = 0.0f;
            sub->state = 4;

            hud_format_score(buf120, sub->currentPoints + sub->pendingPoints);
            hud_label_init(&spawnBuf, buf120, 1);

            carIdx = player->carIndex;
            spawnBuf.params.unk28 = *(f32 *)((u8 *)D_001EDC4C + (carIdx * 0x100));
            spawnBuf.params.unk2C = *(f32 *)((u8 *)D_001EDC50 + (carIdx * 0x100));
            spawnBuf.params.unk00 = 1.0f;
            spawnBuf.params.unk04 = 1.0f;
            spawnBuf.params.unk08 = 0.0f;
            spawnBuf.params.unk0C = 0.2f;
            spawnBuf.params.unk10 = 0.0f;
            spawnBuf.params.unk14 = 0.0f;
            spawnBuf.params.unk18 = 1.0f;
            spawnBuf.params.unk1C = 0.0f;
            spawnBuf.params.unk20 = 1.5f;
            spawnBuf.params.unk24 = 4.0f;
            spawnBuf.params.unk30 = 1.0f;
            spawnBuf.params.namePtr = (void *)((u8 *)player + 0xC8B);

            hud_text_pool_spawn((u8 *)player + 0xBF0, &spawnBuf);
        }
        break;
    }

    case 2: {
        f32 t = sub->timer;
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 0.4f) {
            t = 0.4f;
        }
        sub->timer = t;
        sub->color = tempColor;
        sub->scale = 1.0f;
        if (sub->timer == 0.4f) {
            sub->timer = 0.0f;
            sub->state = 3;
        }
        break;
    }

    case 1:
        sub->scale = 1.0f;
        sub->color = tempColor;
        sub->timer = 0.0f;
        sub->state = 3;
        break;

    case 0:
        sub->scale = 1.0f;
        sub->color = tempColor;
        break;

    default:
        break;
    }
}
