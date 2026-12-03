/* @orig func_001BDEF0 0x001BDEF0 */
#include "ps2types.h"

/*
 * func_001BDEF0 (address 0x001BDEF0)
 * Builds and packets graphics/DMA data into a buffer.
 * If the input buffer (param_1) is NULL, it allocates memory via func_0012C750
 * and finalizes/sends it with func_0012C770.
 */

extern u32 gs_payload_cursor(void); /* func_0012C750 */
extern void gs_payload_commit(u32); /* func_0012C770 */

u32 gfx_build_quad_batch_vif(u8 *buf, u32 max_qwc, u8 *src_data, s32 count, u8 *color_data) {
    u8 *dst;
    u8 *start;
    s32 is_allocated;
    s32 batch;
    u32 diff;

    is_allocated = (buf == NULL);
    if (is_allocated) {
        max_qwc = 0x2ee0;
        buf = (u8 *)gs_payload_cursor();
    }

    dst = buf;
    start = buf;

    if (count == 0) {
        diff = 0;
    } else {
        do {
            batch = 15;
            if (count < 16) {
                batch = count;
            }

            diff = (u32)(dst - start);
            if (max_qwc < ((diff >> 4) + (batch * 12) + 4)) {
                break;
            }

            count -= batch;

            /* DMA tag (qword 0), GIF tag (qword 1 = 1), GIF regs (qword 2) */
            *(u128 *)dst = (u128){0, 0};
            *(u32 *)(dst + 0x0c) = ((batch * 12 + 2) << 16) | 0x6c008000;
            *(u128 *)(dst + 0x10) = (u128){1, 0};
            *(u64 *)(dst + 0x20) = ((u64)(batch << 2)) | 0x3002400000008000ULL;
            *(u64 *)(dst + 0x28) = 0x412;

            {
                u8 *p_pos = dst + 0x30;                 /* 4 position qwords per quad */
                u8 *p_uv  = dst + 0x30 + (batch << 6);  /* 4 STQ qwords per quad */
                u8 *p_col = dst + 0x30 + (batch << 7);  /* 4 RGBA qwords per quad */
                s32 i;

                for (i = 0; i < batch; i++) {
                    /* corner 0 */
                    *(u128 *)p_pos = *(u128 *)src_data;
                    *(u32 *)p_uv = *(u32 *)(src_data + 0x40);
                    *(u32 *)(p_uv + 4) = *(u32 *)(src_data + 0x48);
                    *(u32 *)(p_uv + 8) = 0x3f800000;
                    *(u128 *)p_col = *(u128 *)color_data;

                    /* corner 1 */
                    *(u128 *)(p_pos + 0x10) = *(u128 *)(src_data + 0x10);
                    *(u32 *)(p_uv + 0x10) = *(u32 *)(src_data + 0x50);
                    *(u32 *)(p_uv + 0x14) = *(u32 *)(src_data + 0x58);
                    *(u32 *)(p_uv + 0x18) = 0x3f800000;
                    *(u128 *)(p_col + 0x10) = *(u128 *)color_data;

                    /* corner 2 (from source corner 3) */
                    *(u128 *)(p_pos + 0x20) = *(u128 *)(src_data + 0x30);
                    *(u32 *)(p_uv + 0x20) = *(u32 *)(src_data + 0x70);
                    *(u32 *)(p_uv + 0x24) = *(u32 *)(src_data + 0x78);
                    *(u32 *)(p_uv + 0x28) = 0x3f800000;
                    *(u128 *)(p_col + 0x20) = *(u128 *)color_data;
                    *(u32 *)(p_col + 0x28) |= 1;

                    /* corner 3 (from source corner 2) */
                    *(u128 *)(p_pos + 0x30) = *(u128 *)(src_data + 0x20);
                    *(u32 *)(p_uv + 0x30) = *(u32 *)(src_data + 0x60);
                    *(u32 *)(p_uv + 0x34) = *(u32 *)(src_data + 0x68);
                    *(u32 *)(p_uv + 0x38) = 0x3f800000;
                    *(u128 *)(p_col + 0x30) = *(u128 *)color_data;

                    if (*(s32 *)(src_data + 0x4c) != 0) {
                        *(u32 *)(p_col + 0x38) |= 1;
                    }

                    p_pos += 0x40;
                    p_uv += 0x40;
                    p_col += 0x40;
                    src_data += 0x80;
                }

                dst = p_col;
            }

            *(u128 *)dst = (u128){0, 0};
            *(u32 *)(dst + 0x0c) = 0x17000000;
            dst += 0x10;
        } while (count != 0);

        diff = (u32)(dst - start);
    }

    if (is_allocated) {
        gs_payload_commit(diff >> 4);
    }

    return diff >> 4;
}
