/* @orig func_0010DD30 0x0010DD30 */
#include "ps2types.h"

extern s32 sceSifCallRpc(void *client, s32 rpc_num, s32 mode, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, void *end_func, s32);
extern s32 _lf_bind(void);
extern s32 sceSif_check_loadfile_ver(void);
extern void *memcpy(void *dest, const void *src, u32 n);
extern char *strncpy(char *dest, const char *src, u32 n);

extern s32 D_001F9D80;
extern u8 D_001F9D88[];
extern u8 D_001F9F80[];

/*
 * func_0010DD30 (_sceSifLoadModule)
 * Loads an IOP module via SIF RPC with the provided argument buffer.
 */
s32 _sceSifLoadModule(const char *filename, s32 args, const char *argp, s32 mode) {
    s32 res;

    if (_lf_bind() < 0) {
        return (s32)0xffff0000;
    }

    if (sceSif_check_loadfile_ver() != 0) {
        return (s32)0xfffefffc;
    }

    strncpy((char *)D_001F9D88, filename, 0xfc);
    D_001F9D88[0xfb] = 0;

    if (argp == NULL) {
        D_001F9D88[0xfc] = 0;
        D_001F9D80 = 0;
    } else if (args < 0xfd) {
        memcpy(&D_001F9D88[0xfc], argp, args);
        D_001F9D80 = args;
    } else {
        memcpy(&D_001F9D88[0xfc], argp, 0xfc);
        D_001F9D80 = 0xfc;
    }

    res = sceSifCallRpc(D_001F9F80, mode, 0, &D_001F9D80, 0x200, &D_001F9D80, 4, NULL, 0);
    if (res < 0) {
        return (s32)0xfffeffff;
    }

    return D_001F9D80;
}
