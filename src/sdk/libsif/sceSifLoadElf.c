/* @orig func_0010E078 0x0010E078 */
#include "ps2types.h"

/* Forward declarations */
s32 sceSifLoadElf(const char *path, void *data);
extern s32 _sceSifLoadElfPart(const char *path, const char *arg1, void *data, s32 arg3);
extern char D_001E6558[];

/**
 * sceSifLoadElf
 * Loads an ELF file by forwarding the path and data arguments to func_0010DF50,
 * passing a default string address (0x001E6558) as the second argument and 1 as the fourth argument.
 */
s32 sceSifLoadElf(const char *path, void *data) {
    return _sceSifLoadElfPart(path, D_001E6558, data, 1);
}
