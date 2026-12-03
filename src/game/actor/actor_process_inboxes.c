/* @orig func_0016BE90 0x0016BE90 */
#include "ps2types.h"

struct EntryList;

typedef void (*EntryListCallback)(s32 code, struct EntryList *list, void *data, s32 unused);

struct EntryListCmd {
    u8 cmd;
    u8 val;
};

struct EntryList {
    u8 pad0[0xa0];
    struct EntryList *next;              /* 0xa0 */
    u8 padA4[8];
    EntryListCallback callback;          /* 0xac */
    s32 count;                           /* 0xb0 */
    u8 padB4[4];
    struct EntryListCmd commands[4];     /* 0xb8 */
    u8 padC0[2];
    u16 unk_c2;                          /* 0xc2 */
    s16 unk_c4;                          /* 0xc4 */
    u8 padC6[6];
    u16 unk_cc;                          /* 0xcc */
    s16 unk_ce;                          /* 0xce */
    u8 padD0[4];
    u32 flags;                           /* 0xd4 */
};

struct StackData {
    u32 unk0;                            /* 0x00 */
    s16 unk4;                            /* 0x04 */
    u8  unk6;                            /* 0x06 */
    u8  pad7;
    u32 unk8;                            /* 0x08 */
};

extern struct EntryList *D_00000F08;

extern void actor_inbox_shift(struct EntryList *list, s32 idx); /* func_0016BE50 */
extern void actor_destroy(struct EntryList *list); /* func_0016C5F0 */
extern void audio_3d_channel_stop(s16 arg0); /* func_001ADAF0 */

/*
 * Processes command lists for active entries, updating flags, invoking
 * callbacks or helper functions, and retiring executed commands.
 */
void actor_process_inboxes(void) {
    struct EntryList *list;

    for (list = D_00000F08; list != NULL; list = list->next) {
        if (list->count <= 0) {
            continue;
        }

        /* the removal shifts the next command into slot i: only an unknown command advances */
        for (s32 i = 0; i < 4; ) {
            u8 cmd = list->commands[i].cmd;
            if (cmd == 0) {
                break;
            }

            u8 val = list->commands[i].val;

            switch (cmd) {
                case 0x45: /* 'E' */
                case 0x3b: /* ';' */
                case 0x65: /* 'e' */
                case 0x64: /* 'd' */
                case 0x43: /* 'C' */
                case 0x42: /* 'B' */
                case 0x41: /* 'A' */
                case 0x38: /* '8' */
                case 0x40: /* '@' */
                    actor_inbox_shift(list, i);
                    break;

                case 0x3f: /* '?' */
                    if (val != 0) {
                        list->flags |= 0x04000004;
                    } else {
                        list->flags &= ~0x04000004;
                    }
                    actor_inbox_shift(list, i);
                    break;

                case 0x3d: /* '=' */
                    list->flags |= 0x10000000;
                    if (val == 1) {
                        list->flags |= 0x20000000;
                    }
                    actor_destroy(list);
                    actor_inbox_shift(list, i);
                    break;

                case 0x3c: { /* '<' */
                    struct StackData stackData;

                    list->flags &= ~0x04000004;
                    stackData.unk0 = 0;
                    stackData.unk6 = 0;
                    stackData.unk8 = 0;

                    s16 count = val;
                    if (val < 2) {
                        s32 temp = list->unk_c4 + 1;
                        if (temp <= 0) {
                            temp = 0;
                        }
                        count = (s16)temp;
                    }

                    stackData.unk4 = count;
                    if (stackData.unk4 > 0) {
                        list->callback(10, list, &stackData, 0);
                    }
                    actor_inbox_shift(list, i);
                    break;
                }

                case 0x3a: /* ':' */
                    list->unk_c2 = val;
                    actor_inbox_shift(list, i);
                    break;

                case 0x39: /* '9' */
                    if ((list->flags & 0x01000000) != 0) {
                        audio_3d_channel_stop(list->unk_ce);
                        list->flags &= ~0x01000000;
                    }
                    list->unk_cc = val;
                    actor_inbox_shift(list, i);
                    break;

                default:
                    i++;
                    break;
            }
        }
    }
}
