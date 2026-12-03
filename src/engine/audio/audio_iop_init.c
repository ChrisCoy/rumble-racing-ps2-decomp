/* @orig func_001B6100 0x001B6100 */
#include "ps2types.h"

extern u32 sceSif_get_cmd_handler(s32 reg_index);
extern u32 heap_sys_alloc(s32 size, s32 align);
extern void iop_sif_add_cmd_handler(s32 id, void *handler, s32 data);
extern void iop_sif_send_init_cmd(s32 reg_index, s32 value, s32 flags);
extern void audio_iop_shutdown(void);
extern void audio_iop_queue_reset(void);

extern u32 D_001F401C; /* SIF handler registered flag */
extern u32 D_001F4020; /* raw EE transfer buffer allocation */
extern u32 D_001F4024; /* audio IOP bridge ready flag */
extern u32 D_001F4054; /* IOP audio heap base address */
extern s32 D_001F4058; /* IOP audio heap byte size */
extern u32 D_001F405C; /* 64-byte-aligned EE transfer buffer */

/* Initializes the EE<->IOP audio SIF bridge, allocates the EE buffer, and handshakes IOP heap bounds. */
s32 audio_iop_init(s32 buf_size, void *sif_handler) {
    s32 status = -1;
    u32 raw_buf;
    u32 misalign;
    u32 pad;

    audio_iop_queue_reset();
    iop_sif_add_cmd_handler(0, sif_handler, 0);

    D_001F401C = 1;
    raw_buf = heap_sys_alloc(buf_size + 0x40, 0x40);
    D_001F4020 = raw_buf;

    if (raw_buf == 0) {
        iop_sif_send_init_cmd(0x1F, 1, 0);
    } else {
        D_001F405C = raw_buf;
        misalign = raw_buf & 0x3F;
        if (misalign != 0) {
            pad = 0x40 - misalign;
            D_001F405C += pad;
            buf_size -= (D_001F405C - raw_buf);
        }
        iop_sif_send_init_cmd(0x1E, D_001F405C, 0);
        iop_sif_send_init_cmd(0x1F, buf_size, 0);
    }

    while (sceSif_get_cmd_handler(0x1F) == 0) {
        /* wait for IOP handshake */
    }

    D_001F4058 = sceSif_get_cmd_handler(0x1F);
    if (D_001F4058 != 1) {
        D_001F4054 = sceSif_get_cmd_handler(0x1E);
        D_001F4024 = 1;
        status = 0;
    }

    if (status != 0) {
        audio_iop_shutdown();
    }

    return status;
}
