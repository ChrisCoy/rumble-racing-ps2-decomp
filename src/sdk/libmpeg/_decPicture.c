/* @orig func_00106010 0x00106010 */
#include "ps2types.h"

/* Forward declaration / external references */
struct PictureInfo {
    u8 pad[0x28];
    s32 state;
};

extern s32 D_001DB7AC;
extern s32 D_001DB71C;
extern struct PictureInfo *D_001DB844;
extern struct PictureInfo *D_001DB848;
extern struct PictureInfo *D_001DB84C;
extern char D_001E60D8[];
extern char D_001E60F8[];

extern void _Error(const char *msg);
extern s32 _pictureData0(void *param_1);

/*
 * func_00106010 (_decPicture)
 * Decodes picture data and updates picture info state based on current picture mode.
 */
s32 _decPicture(void *param_1) {
    struct PictureInfo *pic;
    s32 result;

    if (D_001DB7AC == 3 && D_001DB71C != 0) {
        _Error(D_001E60D8);
        D_001DB71C = 0;
    }

    switch (D_001DB7AC) {
        case 2:
            pic = D_001DB84C;
            break;
        case 1:
            pic = D_001DB848;
            break;
        case 3:
            pic = D_001DB844;
            break;
        default:
            pic = D_001DB844;
            _Error(D_001E60F8);
            break;
    }

    result = _pictureData0(param_1);
    if (result != 0) {
        pic->state = 1;
    }

    return result;
}
