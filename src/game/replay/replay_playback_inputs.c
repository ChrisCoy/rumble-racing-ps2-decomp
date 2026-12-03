/* @orig func_001C7C80 0x001C7C80 */
#include "ps2types.h"

/*
 * func_001C7C80:
 * Processes controller/input packet streams and button state mappings for active players.
 * Updates per-player input structures, sets bitmasks and analog values, and consumes
 * variable-length replay/demo/input playback packets.
 */

// External declarations for linker symbols
extern u8* D_001F4D30; // Base pointer to input management structure (offset 0x3640 from gp)
extern void* D_001F22A0[]; // Array of player/controller contexts (offset 0x0bb0 from gp)
extern u8 D_001F2800[]; // Input mapping table (stride 0x34, offset 0x1110 from gp)

s32 replay_playback_inputs(void) {
    u8* mgr = D_001F4D30;
    u8 flag = mgr[2];
    s32 totalPlayers = (s8)mgr[0];
    s32 i;
    u8* v0_ptr = NULL;
    u16 inputBits;

    for (i = 0; i < totalPlayers; i++) {
        u8* player = (u8*)D_001F22A0[i];
        u8* map = &D_001F2800[i * 0x34];

        if (*(s32*)(player + 0x10C) == 0) {
            if (flag == 0) {
                v0_ptr = *(u8**)(mgr + 0x18 + i * 4);
                if (*(u16*)(mgr + 8 + i * 2) == 0) {
                    u8* nextPacket = v0_ptr + 6;
                    if (*nextPacket == 0) {
                        mgr[2] = 1;
                        flag = 1;
                    } else {
                        *(u16*)(mgr + 8 + i * 2) = (u16)*nextPacket;
                        v0_ptr = nextPacket;
                        *(u8**)(mgr + 0x18 + i * 4) = nextPacket;
                    }
                }
            }

            if (flag == 0) {
                *(u16*)(mgr + 8 + i * 2) -= 1;
                inputBits = *(u16*)(v0_ptr + 4);
            }

            u8* sub = *(u8**)(player + 0x158);
            u32* maskDest = (u32*)(sub + 0xC);
            u32 t3 = *(u32*)(map + 4);
            u32 t4 = *(u32*)(map + 8);
            u32 t8 = *(u32*)(map + 0x18);
            u32 t5 = *(u32*)(map + 0xC);
            u32 t6 = *(u32*)(map + 0x10);
            u32 s0 = *(u32*)(map + 0x24);
            u32 s1 = *(u32*)(map + 0x28);
            u32 t9 = *(u32*)(map + 0x1C);
            u32 ra = *(u32*)(map + 0x20);
            u32 t7 = *(u32*)(map + 0x14);

            u32 clearMask = ~(t3 | t4 | t8 | 0x5000 | t5 | t6 | s0 | s1 | t7 | t9 | ra);
            u32 result = *maskDest & clearMask;

            if (inputBits & 0x0001) result |= (t3 & 0xFFFF);
            if (inputBits & 0x0002) result |= (t4 & 0xFFFF);
            if (inputBits & 0x0004) result |= (t5 & 0xFFFF);
            if (inputBits & 0x0008) result |= (t6 & 0xFFFF);
            if (inputBits & 0x0010) result |= (t7 & 0xFFFF);
            if (inputBits & 0x0020) result |= (t8 & 0xFFFF);
            if (inputBits & 0x0040) result |= (t9 & 0xFFFF);
            if (inputBits & 0x0080) result |= (ra & 0xFFFF);
            if (inputBits & 0x0100) result |= 0x1000;
            if (inputBits & 0x0200) result |= 0x4000;
            if (inputBits & 0x0400) result |= (s0 & 0xFFFF);
            if (inputBits & 0x0800) result |= (s1 & 0xFFFF);

            *maskDest = result;

            if (flag == 0) {
                sub[3] = 0;
                if (v0_ptr[2] & 0x80) {
                    sub[3] |= 1;
                    sub[4] = v0_ptr[1];
                    sub[5] = v0_ptr[2] & 0x7F;
                } else {
                    sub[4] = 0x80;
                    sub[5] = 0x40;
                }

                if (v0_ptr[3] & 0x80) {
                    sub[3] |= 2;
                    sub[6] = 0x80;
                    sub[7] = v0_ptr[3] & 0x7F;
                } else {
                    sub[6] = 0x80;
                    sub[7] = 0x40;
                }
            } else {
                sub[3] = 0;
                sub[4] = 0x80;
                sub[5] = 0x40;
                sub[6] = 0x80;
                sub[7] = 0x40;
            }
        }
    }

    if (flag != 0) {
        return -2;
    }

    u8* stream = *(u8**)(mgr + 0x24);
    if (*(s32*)(mgr + 0xC) == 0) {
        stream += 3;
        *(u8**)(mgr + 0x24) = stream;
        u32 count = stream[0] | ((stream[1] & 0xF0) << 4);
        *(s32*)(mgr + 0xC) = count;
        if (count == 0) {
            mgr[2] = 1;
            return -2;
        }
    }

    *(s32*)(mgr + 0xC) -= 1;
    return (s32)((stream[2] | ((stream[1] & 0x0F) << 8)) & 0xFFFF);
}
