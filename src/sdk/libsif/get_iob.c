/* @orig func_0010CCF8 0x0010CCF8 */
#include "ps2types.h"

struct Iob {
    u8 data[16];
};

extern struct Iob D_001F9C10[];

/* Returns a pointer to the IOB entry for the given descriptor, or NULL if out of range. */
struct Iob *get_iob(u32 fd) {
    if (fd < 16) {
        return &D_001F9C10[fd];
    }
    return 0;
}
