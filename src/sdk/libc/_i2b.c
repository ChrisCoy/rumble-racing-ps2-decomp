/* @orig func_00119CE8 0x00119CE8 */
#include "ps2types.h"

struct Block {
    u8 pad[0x10];
    s32 state;
    s32 value;
};

extern struct Block *_Balloc(void *arg0, s32 arg1);

/*
 * func_00119CE8 (_i2b)
 *
 * Allocates or initializes an object via func_00119868(arg0, 1),
 * stores the given value at offset 0x14, and sets flag/state at offset 0x10 to 1.
 */
struct Block *_i2b(void *arg0, s32 value) {
    struct Block *blk = _Balloc(arg0, 1);
    blk->value = value;
    blk->state = 1;
    return blk;
}
