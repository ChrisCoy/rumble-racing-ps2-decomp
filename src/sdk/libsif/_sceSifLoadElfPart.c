/* @orig func_0010DF50 0x0010DF50 */
#include "ps2types.h"

/* Forward declarations */
s32 _lf_bind(void);
s32 sceSif_check_loadfile_ver(void);
void strncpy(void *dst, const void *src, u32 size);
s32 sceSifCallRpc(void *arg0, const void *arg1, s32 arg2, void *arg3, s32 arg4, void *arg5, s32 arg6, s32 arg7, s32);

/* Data buffer accessed at 0x001F9D80 (0x200000 - 0x6280) */
extern u8 D_001F9D80[];

/**
 * _sceSifLoadElfPart
 *
 * Loads an ELF partition/module via SIF RPC.
 *
 * @param path      ELF file path
 * @param args      Command line / arguments string
 * @param result    Output buffer for execution results (2 words)
 * @param extra     Additional SIF parameter / data pointer
 * @return 0 on success, or a negative error code on failure.
 */
s32 _sceSifLoadElfPart(const char *path, const char *args, s32 *result, const void *extra) {
    u8 *buf = &D_001F9D80[8]; /* 0x001F9D88 */
    s32 status;

    status = _lf_bind();
    if (status < 0) {
        return (s32)0xFFFF0000;
    }

    status = sceSif_check_loadfile_ver();
    if (status != 0) {
        return (s32)0xFFFEFFFC;
    }

    strncpy(buf, path, 0xFC);
    D_001F9D80[0x103] = 0;

    strncpy(buf + 0xFC, args, 0xFC);
    D_001F9D80[0x1FF] = 0;

    status = sceSifCallRpc((void *)0x001F9F80, extra, 0, D_001F9D80, 0x200, D_001F9D80, 0x10, 0, 0);
    if (status < 0) {
        return (s32)0xFFFEFFFF;
    }

    status = *(s32 *)D_001F9D80;
    if (status == 0) {
        return (s32)0xFFFEFFFD;
    }

    result[0] = status;
    result[1] = *(s32 *)&D_001F9D80[4];

    return 0;
}
