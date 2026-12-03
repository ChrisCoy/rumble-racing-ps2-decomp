/* @orig func_001BD620 0x001BD620 */
#include "ps2types.h"

/* Tests whether target actor matches a trigger zone's filter op (1/8=state, 2=tag_id, 3=group_a, 4/5=group_b). */
s32 actor_trigger_match_filter(u32 filter_op, s32 expected_in, const u8 *actor) {
    s16 expected = (s16)expected_in;
    u32 actual = filter_op;

    switch ((u8)filter_op) {
    case 1:
    case 8:
        actual = actor[0xC6];
        break;
    case 2:
        actual = *(const u16 *)(actor + 0xC0);
        break;
    case 3:
        actual = actor[0xC7];
        break;
    case 4:
        actual = actor[0xC8];
        break;
    case 5:
        actual = actor[0xC8];
        expected = (s16)(expected & (1 << (actor[0xC8] & 0x1F)));
        break;
    case 0:
    case 6:
    case 7:
    default:
        break;
    }

    return actual == (s32)expected;
}
