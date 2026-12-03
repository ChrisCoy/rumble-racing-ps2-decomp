/* @orig func_00125620 0x00125620 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void stream_voice_release_all_bufs(void); /* func_00124820 */
extern void stream_speech_poll_start(u32 *out_val); /* func_00125150 */
extern u8 stream_music_can_interrupt(void); /* func_00125580 */
extern void stream_speech_abort(void); /* func_001259C0 */
extern void stream_music_ring_flush(void); /* func_00126560 */
extern void stream_chunk_release_drain(void); /* func_00126830 */
extern void audio_set_speech_emitter(s32, s32); /* func_001AC8D0 */
extern void audio_cmd_speech_cue(s32, s32); /* func_001AC9C0 */

/*
 * Struct definitions matching memory layout
 */
struct SubItem {
    s16 id;        /* 0x34 */
    s8 flag;       /* 0x36 */
    s8 pad37;
    s32 param1;    /* 0x38 */
    s32 param2;    /* 0x3C */
};

struct Entry {
    s32 field_0;
    s32 field_4;
    u16 field_8;
    u16 padA;
};

struct Channel {
    u8 pad0[8];
    s32 field_8;             /* 0x08 */
    s32 field_C;             /* 0x0C */
    u8 flag10;               /* 0x10 */
    u8 flag11;               /* 0x11 */
    u16 field_12;            /* 0x12 */
    u8 pad14[0x10];
    s32 basePtr1;            /* 0x24 */
    u8 pad28[4];
    struct Entry *entries;   /* 0x2C */
    s16 count;               /* 0x30 */
    s16 head;                /* 0x32 */
    struct SubItem items[8]; /* 0x34.. each is 12 bytes: s16, s8, pad, s32, s32 */
    u8 pad94[0xD8 - 0x94];
};
_Static_assert(sizeof(struct Channel) == 0xD8, "Channel size");

/*
 * Global variables at specific gp-relative offsets
 */
extern u8 D_001F21E4;  /* 0xaf4($gp) */
extern u8 D_001F21BE;  /* 0xace($gp) */
extern s32 D_001F22B8; /* 0xbc8($gp) */
extern s32 D_001EF648; /* -0x20a8($gp) */
extern s32 D_001EF9DC; /* -0x1d14($gp) */
extern struct Channel D_001EF9E0[]; /* -0x1d10($gp) */
extern u8 D_001EF9C4;  /* -0x1d2c($gp) */
extern s32 D_001EF9C0; /* -0x1d30($gp) */
extern u8 D_001EF774;  /* -0x1f7c($gp) */
extern s32 D_001F22C0; /* 0xbd0($gp) */
extern u8 D_001EF9BC;  /* -0x1d34($gp) */
extern s32 D_001EF9B8; /* -0x1d38($gp) */
extern u8 D_001EF9D4;  /* -0x1d1c($gp) */

/*
 * func_00125620: Process channel queue and trigger audio/event sequences.
 */
void stream_voice_update(void) {
    struct Channel *chan;
    struct SubItem *item;
    s32 id;

    if (D_001F21E4 != 4) {
        return;
    }

    if (D_001F21BE != 0 && D_001F22B8 < 300) {
        return;
    }

    if (D_001EF648 != 0 && D_001EF648 < D_001F22B8) {
        stream_speech_abort();
        return;
    }

    chan = &D_001EF9E0[D_001EF9DC];
    if (chan->count <= 0) {
        return;
    }

    if ((D_001EF9C4 & 0x70) != 0) {
        return;
    }

    item = &chan->items[chan->head];
    id = item->id;

    if (item->flag != 0) {
        audio_set_speech_emitter(id, item->param1);
        audio_cmd_speech_cue(id, chan->items[chan->head].param2);
    } else {
        audio_set_speech_emitter(-1, item->param1);
        audio_cmd_speech_cue(id, chan->items[chan->head].param2);
    }

    if (id == D_001EF9C0) {
        D_001EF9C4 &= 0xF7;
    } else {
        if (D_001EF774 == 3) {
            return;
        }

        if (stream_music_can_interrupt() != 1) {
            return;
        }

        if (D_001EF774 != 2 && D_001EF774 != 0) {
            chan->flag10 = 1;
            stream_music_ring_flush();
            stream_chunk_release_drain();
            D_001EF774 = 2;
        }

        D_001EF9C4 = 0x40;
        D_001EF9C0 = id;
        D_001EF9BC = 0;
        D_001EF9B8 = D_001F22C0 + 0x20d0;
        stream_voice_release_all_bufs();
    }

    chan->head = (chan->head + 1) & 7;
    chan->count--;

    D_001EF9D4 = 0;
    if (D_001EF9C4 == 0x40) {
        struct Entry *entry;
        chan->flag11 = 0;
        chan->flag10 = 0;
        entry = &chan->entries[id];
        chan->field_C = id;
        chan->field_8 = chan->basePtr1 + entry->field_4;
        chan->field_12 = entry->field_8;
    } else {
        stream_speech_poll_start(NULL);
    }
}
