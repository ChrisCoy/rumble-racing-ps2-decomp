/* @orig func_00126AD0 0x00126AD0 */
#include "ps2types.h"

/*
 * Evaluates bytecode/script commands for Rumble Racing game logic.
 * Emulates a stack machine interpreter.
 */

/* Callee prototypes */
extern s32 math_rand_next_a(void);
extern s32 stream_voice_enqueue(u16 a0, u32 a1, s32 a2);
extern void stream_voice_enqueue_interrupt(s16 a0, s32 a1);
extern s32 stream_voice_enqueue_priority(s32 a0, void *a1, s32 a2);
extern void script_set_focus_pos(void *a0);
extern void spawner_send_cmd_by_id(s32 a0, s32 a1, s32 a2);
extern void spawner_send_cmd_by_type(s32 a0, s32 a1, s32 a2);
extern s32 math_rand_next_b(void);
extern void actor_broadcast_msg(s32 a0, s32 a1, s32 a2);
extern void actor_broadcast_by_group_a(s32 a0, s32 a1, s32 a2);
extern void actor_broadcast_by_group_b(s32 a0, s32 a1, s32 a2);
extern s32 actor_query_by_tag(s32 a0, s32 a1);
extern void ai_cnet_set_node_blocked(s32 a0, s32 a1, s32 a2);

/* Global variables referenced relative to $gp */
extern u8 D_001F015C;         /* -0x1594($gp) */
extern s32 D_001F0160[];      /* -0x1590($gp): evaluation stack */
extern s32 *D_001F21C0;       /* 0x0ad0($gp) */
extern s32 *D_001F21C4;       /* 0x0ad4($gp) */
extern s32 *D_001F21C8;       /* 0x0ad8($gp) */
extern s32 *D_001F21CC;       /* 0x0adc($gp) */
extern s8 D_001F21F0[];       /* 0x0b00($gp) */

struct Context {
    u8 pad[0xAC];
    s32 (*callback)(s32, struct Context *, s32, s32);
    u8 pad2[0x10];
    u16 field_C0;
};

s32 script_eval(u8 *code, s32 param2, s32 param3, struct Context *ctx) {
    s32 sp;
    s32 s2;
    s32 s3;
    s32 s1;
    u8 op;

    if (*code == 0) {
        return 1;
    }

    if (D_001F015C != 0) {
        return 0;   /* 00126B2C: delay slot por $v0,$zero,$zero */
    }

    sp = 1;
    D_001F0160[0] = 1;
    if (param3 >= 0) {
        D_001F0160[1] = param3;
        sp = 2;
    }

    while ((op = *code) != 0) {
        code++;                     /* operands (if any) follow the opcode byte */
        if ((op & 0x80) != 0) {
            s2 = op & 0x7F;
            D_001F0160[sp++] = s2;
            continue;
        }

        if (op >= 9) {
            sp--;
            s2 = D_001F0160[sp];
            if (op >= 0x1D) {
                sp--;
                s3 = D_001F0160[sp];
                if (op >= 0x38) {
                    sp--;
                    s1 = D_001F0160[sp];
                }
            }
        }

        switch (op) {
            case 1: {
                u8 val = code[0];
                code += 1;
                s2 = -(s32)(val + 1);
                D_001F0160[sp++] = s2;
                break;
            }
            case 2: {
                u8 val = code[0];
                code += 1;
                s2 = val + 0x80;
                D_001F0160[sp++] = s2;
                break;
            }
            case 3: {
                s8 b0 = (s8)code[0];
                u8 b1 = code[1];
                code += 2;
                s2 = (b0 << 8) | b1;
                D_001F0160[sp++] = s2;
                break;
            }
            case 4: {
                s8 b0 = (s8)code[0];
                u8 b1 = code[1];
                u8 b2 = code[2];
                u8 b3 = code[3];
                code += 4;
                s2 = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
                D_001F0160[sp++] = s2;
                break;
            }
            case 5:
                s2 = param2;
                D_001F0160[sp++] = s2;
                break;
            case 8: {
                u8 offset = code[0];
                code = code + offset;
                break;
            }
            case 9:
                s2 = (s2 == 0);
                D_001F0160[sp++] = s2;
                break;
            case 10:
                s2 = D_001F21F0[s2];
                D_001F0160[sp++] = s2;
                break;
            case 11:
                if (s2 < 0) {
                    s32 rnd = math_rand_next_b();
                    s32 abs_rnd = (rnd < 0) ? -rnd : rnd;
                    s2 = abs_rnd % -s2;
                } else {
                    s32 idx = s2 & 0x1F;
                    s2 = D_001F21C4[idx];
                }
                D_001F0160[sp++] = s2;
                break;
            case 12: {
                s32 mode = math_rand_next_a() & 0xFF;
                s32 v1 = D_001F21C0[13]; /* 0x34 offset = 13th int */
                s32 diff;
                if (v1 == 2) {
                    diff = mode - 0x34;
                } else if (v1 == 1) {
                    diff = mode - 0x80;
                } else if (v1 == 0) {
                    diff = mode - 0xCC;
                } else {
                    diff = 0;
                }
                if (diff > 0) {
                    stream_voice_enqueue(s2, 0, 0);
                }
                break;
            }
            case 13:
                stream_voice_enqueue_interrupt(s2, 0);
                break;
            case 14:
                s2 = stream_voice_enqueue_priority(s2, ctx, 0);
                D_001F0160[sp++] = s2;
                break;
            case 15:
                s2 = stream_voice_enqueue_priority(s2, ctx, 1);
                D_001F0160[sp++] = s2;
                break;
            case 16:
                s2 = D_001F21C0[s2];
                D_001F0160[sp++] = s2;
                break;
            case 17:
                s2 = **(s32 **)((u8 *)D_001F21C0 + s2 * 4 + 0x44);
                D_001F0160[sp++] = s2;
                break;
            case 18:
                s2 = D_001F21C8[s2] / 5;
                D_001F0160[sp++] = s2;
                break;
            case 19:
                s2 = D_001F21CC[s2];
                D_001F0160[sp++] = s2;
                break;
            case 20:
                if (s2 != 0) {
                    code++;                 /* skip the branch offset */
                } else {
                    code = code + code[0];  /* jump */
                }
                break;
            case 21:
                D_001F21C0[s2]++;
                s2 = D_001F21C0[s2];
                D_001F0160[sp++] = s2;
                break;
            case 22: {
                s32 *ptr = (s32 *)((u8 *)D_001F21C0 + s2 * 4 + 0x44);
                (*ptr)++;
                s2 = *ptr;
                D_001F0160[sp++] = s2;
                break;
            }
            case 23:
                D_001F21C8[s2] += 5;
                s2 = D_001F21C8[s2];
                D_001F0160[sp++] = s2;
                break;
            case 24:
                D_001F21CC[s2]++;
                s2 = D_001F21CC[s2];
                D_001F0160[sp++] = s2;
                break;
            case 25:
                D_001F21C0[s2]--;
                s2 = D_001F21C0[s2];
                D_001F0160[sp++] = s2;
                break;
            case 26: {
                s32 *ptr = (s32 *)((u8 *)D_001F21C0 + s2 * 4 + 0x44);
                (*ptr)--;
                s2 = *ptr;
                D_001F0160[sp++] = s2;
                break;
            }
            case 27:
                D_001F21C8[s2] -= 5;
                s2 = D_001F21C8[s2];
                D_001F0160[sp++] = s2;
                break;
            case 28:
                D_001F21CC[s2]--;
                s2 = D_001F21CC[s2];
                D_001F0160[sp++] = s2;
                break;
            case 29:
                D_001F21C0[s2] = s3;
                break;
            case 30:
                **(s32 **)((u8 *)D_001F21C0 + s2 * 4 + 0x44) = s3;
                break;
            case 31:
                D_001F21C8[s2] = s3 * 5;
                break;
            case 32:
                D_001F21CC[s2] = s3;
                break;
            case 33:
                s2 = (s3 == s2);
                D_001F0160[sp++] = s2;
                break;
            case 34:
                s2 = (s3 != s2);
                D_001F0160[sp++] = s2;
                break;
            case 35:
                s2 = (s2 < s3);
                D_001F0160[sp++] = s2;
                break;
            case 36:
                s2 = (s3 <= s2);
                D_001F0160[sp++] = s2;
                break;
            case 37:
                s2 = (s3 < s2);
                D_001F0160[sp++] = s2;
                break;
            case 38:
                s2 = (s2 <= s3);
                D_001F0160[sp++] = s2;
                break;
            case 39:
                s2 = s2 + s3;
                D_001F0160[sp++] = s2;
                break;
            case 40:
                s2 = s3 - s2;
                D_001F0160[sp++] = s2;
                break;
            case 41:
                s2 = s2 * s3;
                D_001F0160[sp++] = s2;
                break;
            case 42:
                s2 = s3 / s2;
                D_001F0160[sp++] = s2;
                break;
            case 43:
                if (s2 <= 0) {
                    s2 = s3 & -s2;
                } else {
                    s2 = s3 % s2;
                }
                D_001F0160[sp++] = s2;
                break;
            case 44:
                s2 = (s3 != 0 && s2 != 0);
                D_001F0160[sp++] = s2;
                break;
            case 45:
                s2 = (s3 != 0 || s2 != 0);
                D_001F0160[sp++] = s2;
                break;
            case 46:
                if (s3 == 0) {
                    script_set_focus_pos(ctx);
                    return s2;
                }
                break;
            case 47:
                if (s3 == 0) {
                    s2 = ctx->callback(9, ctx, s2, 0);
                } else if (s3 >= 0) {
                    s2 = actor_query_by_tag(s3, s2);
                }
                D_001F0160[sp++] = s2;
                break;
            case 48:
                D_001F21C0[s2] += s3;
                s2 = D_001F21C0[s2];
                D_001F0160[sp++] = s2;
                break;
            case 49: {
                s32 *ptr = (s32 *)((u8 *)D_001F21C0 + s2 * 4 + 0x44);
                *ptr += s3;
                s2 = *ptr;
                D_001F0160[sp++] = s2;
                break;
            }
            case 50:
                D_001F21C8[s2] += s3 * 5;
                s2 = D_001F21C8[s2];
                D_001F0160[sp++] = s2;
                break;
            case 51:
                D_001F21CC[s2] += s3;
                s2 = D_001F21CC[s2];
                D_001F0160[sp++] = s2;
                break;
            case 52:
                D_001F21C0[s2] -= s3;
                s2 = D_001F21C0[s2];
                D_001F0160[sp++] = s2;
                break;
            case 53: {
                s32 *ptr = (s32 *)((u8 *)D_001F21C0 + s2 * 4 + 0x44);
                *ptr -= s3;
                s2 = *ptr;
                D_001F0160[sp++] = s2;
                break;
            }
            case 54:
                D_001F21C8[s2] -= s3 * 5;
                s2 = D_001F21C8[s2];
                D_001F0160[sp++] = s2;
                break;
            case 55:
                D_001F21CC[s2] -= s3;
                s2 = D_001F21CC[s2];
                D_001F0160[sp++] = s2;
                break;
            case 56:
                if (s1 == 0) {
                    actor_broadcast_msg(ctx->field_C0, s3, s2);
                } else {
                    actor_broadcast_msg(s1, s3, s2);
                }
                break;
            case 57:
                actor_broadcast_by_group_a(s1, s3, s2);
                break;
            case 58:
                actor_broadcast_by_group_b(s1, s3, s2);
                break;
            case 59:
                ai_cnet_set_node_blocked(s1, s3, s2);
                break;
            case 60:
                spawner_send_cmd_by_id(s1, s3, s2);
                break;
            case 61:
                spawner_send_cmd_by_type(s1, s3, s2);
                break;
            default:
                break;
        }
    }

    script_set_focus_pos(ctx);
    return D_001F0160[sp - 1];
}
