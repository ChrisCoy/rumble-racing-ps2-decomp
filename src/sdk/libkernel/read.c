/* @orig func_00109940 0x00109940 */
#include "ps2types.h"

/* Forward declarations */
s32 read(s32 fd, void *buf, s32 count);
extern s32 sceTtyInit(void *buf);
extern s32 sceTtyRead(void *buf, s32 count);

extern s32 D_001DBF60;

/*
 * read (func_00109940)
 *
 * Reads data into a buffer for file descriptor / stream 0.
 * Initializes the stream via func_0010AB00 if not yet initialized,
 * then delegates reading to func_0010AA30.
 * Returns -1 on error (non-zero fd or initialization failure).
 */
s32 read(s32 fd, void *buf, s32 count) {
    if (fd != 0) {
        return -1;
    }

    if (!D_001DBF60) {
        if (!sceTtyInit(buf)) {
            return -1;
        }
        D_001DBF60 = 1;
    }

    return sceTtyRead(buf, count);
}
