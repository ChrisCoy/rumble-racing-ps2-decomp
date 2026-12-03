/* @orig func_0010DB40 0x0010DB40 */
#include "ps2types.h"

/*
 * sceSifLoadModuleBuffer:
 * Loads an IOP module from a memory buffer.
 * Copies module arguments / path into a static buffer (handling alignment and truncation up to 0xFC bytes),
 * and dispatches the RPC call to the SIF loader service.
 */

extern s32 sceSifCallRpc(void *rpc_client, s32 rpc_num, s32 mode, void *send_buf, s32 send_size, void *recv_buf, s32 recv_size, s32 end_func, s32);
extern s32 _lf_bind(void);
extern s32 sceSif_check_loadfile_ver(void);
extern void *memcpy(void *dest, const void *src, s32 n);

extern void *D_001F9D80;
extern s32 D_001F9D84;
extern u8 D_001F9E84[];
extern u8 D_001F9F80[];

s32 sceSifLoadModuleBuffer(void *ptr, s32 args_len, const char *args) {
    if (_lf_bind() < 0) {
        return (s32)0xFFFF0000;
    }

    if (sceSif_check_loadfile_ver() != 0) {
        return (s32)0xFFFEFFFC;
    }

    D_001F9D80 = ptr;

    if (args == NULL) {
        D_001F9D84 = 0;
    } else if (args_len < 0xFD) {
        memcpy(D_001F9E84, args, args_len);
        D_001F9D84 = args_len;
    } else {
        memcpy(D_001F9E84, args, 0xFC);
        D_001F9D84 = 0xFC;
    }

    if (sceSifCallRpc(D_001F9F80, 6, 0, &D_001F9D80, 0x200, &D_001F9D80, 4, 0, 0) < 0) {
        return (s32)0xFFFEFFFF;
    }

    return (s32)D_001F9D80;
}
