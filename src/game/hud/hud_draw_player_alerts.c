/* @orig func_001AFC70 0x001AFC70 */
#include "ps2types.h"

/*
 * func_001AFC70:
 * Renders HUD alerts/notifications, car telemetry, position markers, and warning prompts.
 * Uses VU0/MMI vector math for orientation checks and coordinates.
 */

struct CarData {
    u8 pad0[0xb4];
    void *trackNodeInfo;      /* +0xb4 */
    u8 padb8[0xec - 0xb8];
    u8 *pStateFlags;          /* +0xec */
    u8 padf0[0x10c - 0xf0];
    s32 flag10c;              /* +0x10c */
    u8 pad110[0x11c - 0x110];
    f32 rotationY;            /* +0x11c */
    u8 pad120[0x158 - 0x120];
    struct CarSub *sub;       /* +0x158 */
};

struct CarSub {
    u8 byte0;                 /* +0x00 */
    u8 pad1[0x0b];
    u32 maskC;                /* +0x0c */
    u8 pad10[0x08];
    s32 timer18;              /* +0x18 */
    s32 timer1C;              /* +0x1c */
    s32 val20;                /* +0x20 */
    s16 val24;                /* +0x24 */
    s16 val26;                /* +0x26 */
    s32 timer28;              /* +0x28 */
    s16 val2C;                /* +0x2c */
    s16 val2E;                /* +0x2e */
};

struct TrackNode {
    u8 pad0[8];
    u16 nodeIndex;            /* +0x08 */
};

struct GameContext {
    u8 pad0[0x28];
    s32 mode28;               /* +0x28 */
    s32 mode2C;               /* +0x2c */
};

struct HudContext {
    u8 pad0[0x3c];
    u8 colorBuf[0x200];       /* +0x3c */
    /* dc is 0x3c + 0xa0: color state flag */
    /* f0 is 0x3c + 0xb4 */
    /* f8, fc are parameters */
};

extern u8 D_FFFF83C0; /* gp - 0x7c40 (HudContext pointer) */
extern s8 D_00000A55; /* gp + 0xa55 */
extern struct GameContext *D_00000AD0; /* gp + 0xad0 */
extern s32 D_00000AE0; /* gp + 0xae0 */
extern s32 D_00000AEC; /* gp + 0xaec */
extern u8 D_00000AF4;  /* gp + 0xaf4 */
extern u8 D_00000AC1;  /* gp + 0xac1 */
extern struct CarData *D_00000BB0[]; /* gp + 0xbb0 */
extern s32 D_00000BB8; /* gp + 0xbb8 */
extern u32 D_00000BD0; /* gp + 0xbd0 */
extern s32 D_00000BC4; /* gp + 0xbc4 */
extern u32 D_00001134[]; /* gp + 0x1134 */

extern f32 *D_FFFFB9B0[]; /* gp - 0x4650 */
extern u32 D_FFFFB850[];  /* gp - 0x47b0 */
extern u32 D_FFFFB740;    /* gp - 0x48c0 */
extern u32 D_FFFFB73C;    /* gp - 0x48c4 */
extern u32 D_FFFFB738;    /* gp - 0x48c8 */
extern u32 D_FFFFB734;    /* gp - 0x48cc */
extern u32 D_FFFFB730;    /* gp - 0x48d0 */
extern u32 D_FFFFB758;    /* gp - 0x48a8 */
extern u32 D_FFFFB75C;    /* gp - 0x48a4 */
extern u32 D_FFFFB760;    /* gp - 0x48a0 */
extern u32 D_FFFFB764;    /* gp - 0x489c */
extern u32 D_FFFFB768;    /* gp - 0x4898 */
extern u32 D_FFFFB76C;    /* gp - 0x4894 */
extern u32 D_FFFFB770;    /* gp - 0x4890 */

extern f32 D_FFFFB8F0;    /* gp - 0x4710 */
extern f32 D_FFFFB8E0;    /* gp - 0x4720 */
extern f32 D_FFFFB8B0[];  /* gp - 0x4750 */
extern f32 D_FFFFB930[];  /* gp - 0x46d0 */
extern f32 D_FFFFB8D0[];  /* gp - 0x4730 */

extern void sprintf(void *dest, u32 formatId, s32 arg1, u32 arg2);
extern void strcpy(void *dest, u32 strId);
extern u8 fptoui(f32 val);
extern void stream_voice_enqueue(s32 handle, struct CarData *car, s32 flag);
extern s32 ctos_pick_cue(s32 arg0, s32 arg1);
extern void text_set_font(u32 value);
extern void text_set_immediate_mode(u32 value);
extern void text_draw(f32 arg_f21, f32 arg_f20, const char *text);
extern void text_set_advance_scale(f32 scale);
extern void text_set_scale_xy(f32 scaleX, f32 scaleY);
extern void text_set_flags(u32 flags);
struct Vec4 { f32 x, y, z, w; };
extern u8 track_curve_get_point(s32 index, struct Vec4 *dest);
extern s32 track_curve_get_count(void);
extern f32 math_atanf(f32 val);
extern f32 math_angle_diff(f32 angle1, f32 angle2);

void hud_draw_player_alerts(f32 yOffset, s32 carIndex) {
    u8 *hud = *(u8 **)&D_FFFF83C0;
    struct CarData *car;
    struct CarSub *sub;
    char textA[32];
    char textB[32];
    struct Vec4 color;
    f32 alpha1;
    f32 scaleX;

    hud[0xf0] = 0;
    text_set_immediate_mode(1);
    text_set_advance_scale(1.0f);

    car = D_00000BB0[carIndex];
    sub = car->sub;

    *(u32 *)(hud + 0xf8) = 0x3b83126f;
    *(u32 *)(hud + 0xfc) = 0x3b83126f;

    if (D_00000A55 < 0 && sub->timer1C >= 0 && (sub->maskC & D_00001134[sub->byte0 * 13]) == 0) {
        s32 idx = sub->val24 + 1;
        if (idx >= 5) {
            idx = 4;
        }
        color = *(struct Vec4 *)D_FFFFB9B0[idx];
        strcpy(textA, D_FFFFB850[idx * 4 + sub->val26]);

        if (D_00000AD0->mode28 == 1 && sub->val20 > 0) {
            sprintf(textB, 0x1e9378, sub->val20, D_FFFFB740);
        } else {
            textB[0] = '\0';
        }

        if (sub->timer1C < 0x5b3) {
            if (sub->timer1C < 0x4b1) {
                alpha1 = (f32)sub->timer1C * 0.5f * 0.00083333335f;
            } else {
                alpha1 = 0.5f;
            }
        } else {
            alpha1 = 0.5f - (f32)(sub->timer1C - 0x5b2) * 0.4f * 0.0029239766f;
        }

        scaleX = 1.0f;
        if (sub->timer1C > 0x65d) {
            scaleX = (f32)(sub->timer1C - 0x65d) * 0.0058479533f + 1.0f;
        }

        color.w = alpha1;
        hud[0xdc] = 0x12;
        hud[0x94] = fptoui(color.x * 255.0f);
        hud[0x95] = fptoui(color.y * 255.0f);
        hud[0x96] = fptoui(color.z * 255.0f);
        hud[0x97] = fptoui(color.w * 255.0f);

        color.x = 0.0f;
        color.y = 0.0f;
        color.z = 0.0f;
        color.w = alpha1;
        hud[0xf0] = 0x12;
        hud[0xf4] = fptoui(0.0f);
        hud[0xf5] = fptoui(0.0f);
        hud[0xf6] = fptoui(0.0f);
        hud[0xf7] = fptoui(color.w * 255.0f);

        text_set_scale_xy(scaleX, scaleX);
        text_set_font(2);
        text_set_flags(0x10002);
        text_draw(0.5f, yOffset + 0.1f, textA);

        if (textB[0] != '\0') {
            text_draw(0.5f, yOffset + 0.16f, textB);
        }

        hud[0xf0] = 0;
        text_set_scale_xy(1.0f, 1.0f);
    }

    if (D_00000A55 < 0 && sub->timer28 >= 0) {
        if (sub->val2E == 0) {
            color = *(struct Vec4 *)&D_FFFFB8F0;
            strcpy(textA, D_FFFFB758);
        } else {
            color = *(struct Vec4 *)&D_FFFFB8E0;
            strcpy(textA, D_FFFFB75C);
        }

        sprintf(textB, 0x1e9380, sub->val2C, D_FFFFB760);

        if (sub->timer28 < 0x4b1) {
            alpha1 = (f32)sub->timer28 * 0.5f * 0.00083333335f;
        } else {
            alpha1 = 0.5f;
        }

        color.w = alpha1;
        hud[0xdc] = 0x12;
        hud[0x94] = fptoui(color.x * 255.0f);
        hud[0x95] = fptoui(color.y * 255.0f);
        hud[0x96] = fptoui(color.z * 255.0f);
        hud[0x97] = fptoui(color.w * 255.0f);

        color.x = 0.0f;
        color.y = 0.0f;
        color.z = 0.0f;
        color.w = alpha1;
        hud[0xf0] = 0x12;
        hud[0xf4] = fptoui(0.0f);
        hud[0xf5] = fptoui(0.0f);
        hud[0xf6] = fptoui(0.0f);
        hud[0xf7] = fptoui(color.w * 255.0f);

        text_set_scale_xy(1.0f, 1.0f);
        text_set_font(2);
        text_set_flags(0x10002);
        text_draw(0.5f, yOffset + 0.24f, textA);
        text_draw(0.5f, yOffset + 0.3f, textB);

        hud[0xf0] = 0;
        text_set_scale_xy(1.0f, 1.0f);
    }

    text_set_font(0);

    if (D_00000A55 < 0 && D_00000AD0->mode2C != 0 && carIndex == 0 &&
        (D_00000BD0 & 0x800) != 0 && D_00000AF4 != 13) {
        hud[0xdc] = 0x12;
        hud[0x94] = fptoui(D_FFFFB8B0[0] * 255.0f);
        hud[0x95] = fptoui(D_FFFFB8B0[1] * 255.0f);
        hud[0x96] = fptoui(D_FFFFB8B0[2] * 255.0f);
        hud[0x97] = fptoui(D_FFFFB8B0[3] * 255.0f);
        text_set_flags(2);
        text_draw(0.5f, yOffset + 0.023f, (void *)D_FFFFB73C);
    }

    if (D_00000A55 < 0 && D_00000AC1 == 1 && D_00000AF4 != 13 && D_00000AEC <= 0) {
        hud[0xdc] = 0x12;
        hud[0x94] = fptoui(D_FFFFB930[0] * 255.0f);
        hud[0x95] = fptoui(D_FFFFB930[1] * 255.0f);
        hud[0x96] = fptoui(D_FFFFB930[2] * 255.0f);
        hud[0x97] = fptoui(D_FFFFB930[3] * 255.0f);
        text_set_flags(0x10002);
        text_draw(0.5f, yOffset + 0.16f, (void *)D_FFFFB764);
        text_draw(0.5f, yOffset + 0.24f, (void *)D_FFFFB768);
        return;
    }

    if (D_00000A55 < 0 && D_00000AD0->mode2C == 0 && D_00000BB8 > 0x15f900 && car->flag10c == 0) {
        hud[0xdc] = 0x12;
        hud[0x94] = fptoui(D_FFFFB930[0] * 255.0f);
        hud[0x95] = fptoui(D_FFFFB930[1] * 255.0f);
        hud[0x96] = fptoui(D_FFFFB930[2] * 255.0f);
        hud[0x97] = fptoui(D_FFFFB930[3] * 255.0f);
        text_set_flags(0x10002);
        text_draw(0.5f, yOffset + 0.16f, (void *)D_FFFFB76C);
        text_draw(0.5f, yOffset + 0.24f, (void *)D_FFFFB770);
        return;
    }

    if (D_00000A55 >= 0 || D_00000AD0->mode2C != 0 || car->flag10c != 0 || D_00000AD0->mode28 == 1) {
        u32 textId;

        if (D_00000A55 >= 0 || car->flag10c == 0 || D_00000AE0 < 2 ||
            D_00000AF4 == 13 || (D_00000BD0 & 0x400) == 0) {
            return;
        }

        hud[0xdc] = 0x12;
        hud[0x94] = fptoui(D_FFFFB8D0[0] * 255.0f);
        hud[0x95] = fptoui(D_FFFFB8D0[1] * 255.0f);
        hud[0x96] = fptoui(D_FFFFB8D0[2] * 255.0f);
        hud[0x97] = fptoui(D_FFFFB8D0[3] * 255.0f);
        text_set_flags(0x10002);

        textId = (D_00000AD0->mode28 == 1) ? D_FFFFB730 : D_FFFFB734;
        text_draw(0.5f, yOffset + 0.2f, (void *)textId);
        return;
    }

    if (car->pStateFlags[0x6b0] != 0) {
        s32 totalNodes = track_curve_get_count();
        struct TrackNode *tn = (struct TrackNode *)car->trackNodeInfo;
        s32 currNode = tn->nodeIndex;
        s32 nextNode;
        struct Vec4 posCurr;
        struct Vec4 posNext;
        struct Vec4 dir;
        f32 lenSq;
        f32 invLen;
        f32 angle;
        f32 diff;

        track_curve_get_point(currNode, &posCurr);
        nextNode = currNode + 1;
        if (nextNode >= totalNodes) {
            nextNode = 0;
        }
        track_curve_get_point(nextNode, &posNext);

        dir.x = posNext.x - posCurr.x;
        dir.y = posNext.y - posCurr.y;
        dir.z = posNext.z - posCurr.z;

        lenSq = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
        if (lenSq > 0.0f) {
            invLen = 1.0f / sqrtf(lenSq);
        }

        if (dir.z == 0.0f) {
            if (dir.x >= 0.0f) {
                angle = 1.5707964f; /* pi/2 */
            } else {
                angle = -1.5707964f;
            }
        } else {
            f32 ratio = dir.x / dir.z;
            if (dir.z < 0.0f) {
                if (dir.x < 0.0f) {
                    angle = math_atanf(ratio) - 3.1415927f;
                } else {
                    angle = math_atanf(ratio) + 3.1415927f;
                }
            } else {
                angle = math_atanf(ratio);
            }
        }

        diff = math_angle_diff(-angle, car->rotationY);
        if (diff < 0.0f) {
            diff = -diff;
        }

        if (diff > 2.3561945f) {
            s32 timer = sub->timer18 + D_00000BC4;
            s32 handle;

            sub->timer18 = timer;
            if (timer < 0x4b0) {
                return;
            }
            if ((timer & 0x200) != 0) {
                return;
            }
            if (timer > 11999 && (timer & 0x400) == 0) {
                return;
            }

            hud[0xdc] = 0x12;
            hud[0x94] = fptoui(D_FFFFB8B0[0] * 255.0f);
            hud[0x95] = fptoui(D_FFFFB8B0[1] * 255.0f);
            hud[0x96] = fptoui(D_FFFFB8B0[2] * 255.0f);
            hud[0x97] = fptoui(D_FFFFB8B0[3] * 255.0f);
            text_set_flags(0x10002);
            text_draw(0.5f, yOffset + 0.2f, (void *)D_FFFFB738);

            handle = ctos_pick_cue(0x4c, 8);
            if (handle < 0) {
                return;
            }
            stream_voice_enqueue(handle, car, 1);
            return;
        }
    }

    sub->timer18 = -1;
}
