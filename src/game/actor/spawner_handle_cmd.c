/* @orig func_001277F0 0x001277F0 */
#include "ps2types.h"

struct TargetInner {
    u8 pad0[0x10];
    s32 field_10;   /* 0x10 */
    s16 field_14;   /* 0x14 */
    s16 flags;      /* 0x16 */
    s16 field_18;   /* 0x18 */
    s16 field_1a;   /* 0x1a */
};

struct TargetContext {
    u8 pad0[4];
    struct TargetInner *inner; /* 0x04 */
};

/*
 * func_001277F0
 * Handles status updates/counters based on command ID (0x46 or 0x47).
 */
void spawner_handle_cmd(struct TargetContext *ctx, s32 cmd, s32 param)
{
    struct TargetInner *inner = ctx->inner;

    if (cmd == 0x47) {
        if (inner->field_1a < inner->field_14 && inner->field_18 != 0) {
            if (param != 0) {
                s16 val = inner->flags;
                s32 nibble = (val >> 8) & 0xf;
                inner->flags = (s16)(val & 0xf0ff);
                inner->flags |= (s16)((nibble + 1) << 8);
            } else {
                s16 val = inner->flags;
                s32 nibble = (val >> 12) & 0xf;
                inner->flags = (s16)(val & 0x0fff);
                inner->flags |= (s16)((nibble + 1) << 12);
            }
        }
    } else if (cmd == 0x46) {
        if (param != 0) {
            s16 flags = inner->flags;
            if (flags & 1) {
                inner->flags = (s16)(flags & ~1);
                inner->field_10 = 0;
            }
        } else {
            inner->flags |= 1;
        }
    }
}
