/* @orig func_001099E0 0x001099E0 */
#include "ps2types.h"
/**
 * _close_stub - newlib's `_close(fd)` backend: always fails with -1 and never touches errno.
 * Only caller is _close_r, which resets errno, passes fd in $a0 (ignored here, so the prototype
 * stays `void`) and copies errno out when the result is -1.
 * Named _close_stub because plain `_close` is already the FILE struct member in 00118318.
 * @orig func_001099E0
 */
s32 _close_stub(void) { return -1; }
