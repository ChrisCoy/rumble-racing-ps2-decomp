#include "ps2types.h"

extern s32 sceSifLoadModule(void *path, s32 arg_len, s32 args); /* func_0010DF30 */
extern void strcat(void *dst, const char *src);
extern const char D_001E8DC0[]; /* "cdrom0:\MODULES\" */

/*
 * Loads an IOP IRX module from "cdrom0:\MODULES\<module_name>".
 * Returns 0 on success, -1 if sceSifLoadModule fails.
 */
s32 iop_load_module(const char *module_name)
{
    union {
        u128 qword;
        u8 bytes[0x70];
    } path;

    path.qword = *(const u128 *)D_001E8DC0;
    path.bytes[16] = (u8)D_001E8DC0[16];

    strcat(&path, module_name);

    if (sceSifLoadModule(&path, 0, 0) < 0) {
        return -1;
    }

    return 0;
}
