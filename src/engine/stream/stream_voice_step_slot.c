/* @orig func_00125870 0x00125870 */
#include "ps2types.h"

/*
 * Struct representing an entry in the table indexed by D_001EF9DC * 0xd8.
 * Size of entry: 0xd8 (216) bytes.
 * Base address relative to GP: -0x1d10
 */
struct RaceEntry {
    /* 0x00 */ u8 pad00[0x08];
    /* 0x08 */ s32 unk_08;
    /* 0x0c */ s32 unk_0c;
    /* 0x10 */ u8 unk_10;
    /* 0x11 */ u8 unk_11;
    /* 0x12 */ u16 unk_12;
    /* 0x14 */ u8 pad14[0x06];
    /* 0x1a */ s16 unk_1a;
    /* 0x1c */ u8 pad1c[0x08];
    /* 0x24 */ s32 unk_24;
    /* 0x28 */ u8 pad28[0x04];
    /* 0x2c */ u8 *unk_2c;
    /* 0x30 */ u8 pad30[0xa4];
    /* 0xd4 */ u8 state;
};

/* Global variables */
extern s32 D_001EF9DC;
extern struct RaceEntry D_001EF9E0[];
extern u8 D_001EF774;
extern u32 D_001EF9B8;
extern u8 D_001EF9C4;
extern u8 D_001EF9BC;
extern u8 D_001EF9D4;

/* Callees */
extern void stream_voice_release_all_bufs(void);
extern s32 stream_music_can_interrupt(void);
extern void stream_music_ring_flush(void);
extern void stream_chunk_release_drain(void);

/*
 * func_00125870
 *
 * Checks entry state and global flags, conditionally transitions state,
 * updates entry timer/counter, and copies waypoint/sub-entry attributes.
 */
s32 stream_voice_step_slot(s32 param_1, s32 param_2) {
    struct RaceEntry *entry;
    u8 state;
    u8 *subEntry;

    /* Index calculation: D_001EF9DC * 0xd8 (216) */
    entry = &D_001EF9E0[D_001EF9DC];
    state = entry->state;

    if (state != 4 && state != 5) {
        return 0;
    }

    if (D_001EF774 == 3) {
        return 0;
    }

    if (stream_music_can_interrupt() == 0) {
        return 0;
    }

    if (D_001EF774 != 2 && D_001EF774 != 0) {
        entry->unk_10 = 1;
        stream_music_ring_flush();
        stream_chunk_release_drain();
        D_001EF774 = 2;
    }

    D_001EF9B8 = 0x7fffffff;
    D_001EF9C4 = 0x40;
    D_001EF9BC = 0;
    stream_voice_release_all_bufs();
    D_001EF9D4 = 0;

    entry->state = (param_2 != 0) ? 1 : 0;
    entry->unk_1a++;
    entry->unk_11 = 0;
    entry->unk_10 = 0;

    subEntry = entry->unk_2c + param_1 * 12;
    entry->unk_0c = param_1;
    entry->unk_08 = entry->unk_24 + *(s32 *)(subEntry + 4);
    entry->unk_12 = *(u16 *)(subEntry + 8);

    return 1;
}
