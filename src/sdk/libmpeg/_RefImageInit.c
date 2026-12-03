/* @orig func_00108050 0x00108050 */
#include "ps2types.h"

typedef struct {
    u8 unk00[4];
    s32 width;
    s32 height;
    s32 scaledWidth;
    s32 scaledHeight;
} RefImage;

/* Initializes a RefImage's dimensions and 1/16th scaled dimensions, returning 1. */
s32 _RefImageInit(RefImage *img, s32 width, s32 height)
{
    img->scaledWidth = width >> 4;
    img->scaledHeight = height >> 4;
    img->width = width;
    img->height = height;
    return 1;
}
