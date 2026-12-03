/* @orig func_0010FD58 0x0010FD58 */
#include "ps2types.h"

typedef struct sceCdRPos {
    u8 minute;
    u8 second;
    u8 sector;
    u8 track;
} sceCdRPos;

/*
 * sceCdIntToPos: Convert integer LSN/sector number to CD-ROM MSF (Minute, Second, Frame/Sector)
 * formatted in BCD (Binary-Coded Decimal) into a sceCdRPos struct.
 * Formula:
 *   total_frames = lsn + 150 (0x96)
 *   frame = total_frames % 75
 *   total_seconds = total_frames / 75
 *   second = total_seconds % 60
 *   minute = total_seconds / 60
 *
 * Each component is stored as BCD: (val / 10) << 4 | (val % 10).
 * Return value is the destination pointer (a1).
 */
sceCdRPos *sceCdIntToPos(s32 lsn, sceCdRPos *p) {
    s32 total_frames = lsn + 150;
    s32 frame = total_frames % 75;
    s32 total_sec = total_frames / 75;
    s32 sec = total_sec % 60;
    s32 min = total_sec / 60;

    p->sector = (u8)(((frame / 10) << 4) + (frame % 10));
    p->second = (u8)(((sec / 10) << 4) + (sec % 10));
    p->minute = (u8)(((min / 10) << 4) + (min % 10));

    return p;
}
