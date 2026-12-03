/* @orig func_001CBB00 0x001CBB00 */
#include "ps2types.h"

struct Blit4bppParams {
    u8 *src;        /* 0x00 */
    s32 src_stride; /* 0x04 */
    s32 unk08;      /* 0x08 */
    u8 *dst;        /* 0x0C */
    s32 dst_stride; /* 0x10 */
    s32 unk14;      /* 0x14 */
    s32 src_x;      /* 0x18 */
    s32 src_y;      /* 0x1C */
    s32 width;      /* 0x20 */
    s32 height;     /* 0x24 */
    s32 dst_x;      /* 0x28 */
    s32 dst_y;      /* 0x2C */
};

void gfx_blit_4bpp_rect(struct Blit4bppParams *params) {
    s32 src_y_step;
    s32 dst_y_step;
    u8 *src_row;
    u8 *dst_row;
    s32 h;
    s32 src_x_nibble;
    s32 dst_x_nibble;

    src_y_step = params->src_stride;
    if (src_y_step < 0) {
        src_y_step++;
    }
    src_y_step >>= 1;

    s32 src_x = params->src_x;
    s32 src_x_off = src_x;
    if (src_x_off < 0) {
        src_x_off++;
    }
    src_x_off >>= 1;

    src_row = params->src + params->src_y * src_y_step + src_x_off;
    src_x_nibble = src_x & 1;

    dst_y_step = params->dst_stride;
    if (dst_y_step < 0) {
        dst_y_step++;
    }
    dst_y_step >>= 1;

    s32 dst_x = params->dst_x;
    s32 dst_x_off = dst_x;
    if (dst_x_off < 0) {
        dst_x_off++;
    }
    dst_x_off >>= 1;

    dst_row = params->dst + params->dst_y * dst_y_step + dst_x_off;
    dst_x_nibble = dst_x & 1;

    for (h = params->height; h > 0; h--) {
        u8 *src = src_row;
        u8 *dst = dst_row;
        s32 snib = src_x_nibble;
        s32 dnib = dst_x_nibble;
        s32 w;

        for (w = params->width; w > 0; w--) {
            u8 val;
            if (snib != 0) {
                val = (*src >> 4) & 0x0F;
            } else {
                val = *src & 0x0F;
            }

            if (dnib != 0) {
                *dst = (*dst & 0x0F) | (u8)(val << 4);
            } else {
                *dst = (*dst & 0xF0) | val;
            }

            if (snib != 0) {
                src++;
                snib = 0;
            } else {
                snib = 1;
            }

            if (dnib != 0) {
                dst++;
                dnib = 0;
            } else {
                dnib = 1;
            }
        }

        src_row += src_y_step;
        dst_row += dst_y_step;
    }
}
