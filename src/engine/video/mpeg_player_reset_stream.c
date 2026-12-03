/* @orig func_001B8840 0x001B8840 */
#include "ps2types.h"

void mpeg_player_reset_stream(s32 slot_offset);

extern void mpeg_bs_ring_init(u32 *ring); /* func_001B7C10 */
extern void sceMpegReset(void *mpeg); /* func_001075C8 */
extern s64 timer_elapsed(s32 index); /* func_00163E60 */
extern void mpeg_wait_bs_buffered(s32 slot_offset); /* func_001B7BA0 */

extern u8 D_001DC800[];
extern u32 D_001DD858[];
extern u8 D_001DD870[];
extern u8 D_001DD871[];
extern u8 D_001DD872[];
extern u32 D_001DD8A4[];
extern u8 D_001DD810[];
extern u64 D_001DD898[];

/**
 * Resets an MPEG stream slot: initializes its bitstream ring, resets playback
 * flags/frame counter, calls sceMpegReset, records the start timestamp, and
 * waits for initial bitstream buffering.
 *
 * @param slot_offset Byte offset into the MPEG stream state tables.
 * @orig func_001B8840
 */
void mpeg_player_reset_stream(s32 slot_offset)
{
    mpeg_bs_ring_init((u32 *)(D_001DC800 + slot_offset));
    *(u32 *)((u8 *)D_001DD858 + slot_offset) = 0;
    *((u8 *)D_001DD870 + slot_offset) = 1;
    *(s32 *)((u8 *)D_001DD8A4 + slot_offset) = -1;
    *((u8 *)D_001DD871 + slot_offset) = 0;
    *((u8 *)D_001DD872 + slot_offset) = 0;
    sceMpegReset(D_001DD810 + slot_offset);
    *(u64 *)((u8 *)D_001DD898 + slot_offset) = timer_elapsed(0);
    mpeg_wait_bs_buffered(slot_offset);
}
