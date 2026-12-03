#ifndef READABLE_PAD_H
#define READABLE_PAD_H
/*
 * DualShock / DualShock 2 pad state (D_001EF390[2], 0x2C bytes per port) and raw scePadRead
 * output buffer (D_001EF600[2], 0x20 bytes per port).
 * TYPES ONLY (headers are not alias-mapped, see include/engine/graphics/text.h).
 */
#include "ps2types.h"

#define PAD_PORT_COUNT      2
#define PAD_VIB_TIMEOUT_TICKS 0x4B

typedef struct PadState {
    u8 _unk_00[2];          /* 0x00 */
    u8 connected;           /* 0x02 (D_001EF392) */
    u8 act_dirty;           /* 0x03: 1 = flush act_data via scePadSetActDirect */
    s32 vib_enabled;        /* 0x04 (D_001EF394) */
    u8 _unk_08[4];          /* 0x08 */
    u8 pad_type;            /* 0x0C (D_001EF39C): 3/4 = DualShock / DualShock 2 */
    u8 _unk_0D[0x0B];       /* 0x0D */
    u8 act_data[2];         /* 0x18: motor command bytes (small/large by slot index) */
    u8 small_motor_idx;     /* 0x1A: actuator index for small motor (0xFF = none) */
    u8 large_motor_idx;     /* 0x1B: actuator index for large motor (0xFF = none) */
    s32 small_timeout;      /* 0x1C: tick deadline for small motor */
    s32 large_timeout;      /* 0x20: tick deadline for large motor */
    u8 _unk_24[6];          /* 0x24 */
    u8 has_act;             /* 0x2A (D_001EF3BA): non-zero if controller supports actuators */
    u8 _pad_2B;             /* 0x2B */
} PadState;                 /* 0x2C */

typedef struct PadReadBuf {
    u16 status;             /* 0x00 */
    u16 buttons;            /* 0x02 */
    u8 analog[0x1C];        /* 0x04..0x1F: right/left stick axes + pressure bytes */
} PadReadBuf;               /* 0x20 */

#define PAD_ASSERT_OFFSET(type, field, off) \
    _Static_assert(__builtin_offsetof(type, field) == (off), #type "." #field " is not at " #off)

_Static_assert(sizeof(PadState) == 0x2C, "PadState size is not 0x2C");
_Static_assert(sizeof(PadReadBuf) == 0x20, "PadReadBuf size is not 0x20");
PAD_ASSERT_OFFSET(PadState, connected, 0x02);
PAD_ASSERT_OFFSET(PadState, act_dirty, 0x03);
PAD_ASSERT_OFFSET(PadState, vib_enabled, 0x04);
PAD_ASSERT_OFFSET(PadState, pad_type, 0x0C);
PAD_ASSERT_OFFSET(PadState, act_data, 0x18);
PAD_ASSERT_OFFSET(PadState, small_motor_idx, 0x1A);
PAD_ASSERT_OFFSET(PadState, large_motor_idx, 0x1B);
PAD_ASSERT_OFFSET(PadState, small_timeout, 0x1C);
PAD_ASSERT_OFFSET(PadState, large_timeout, 0x20);
PAD_ASSERT_OFFSET(PadState, has_act, 0x2A);

#endif /* READABLE_PAD_H */
