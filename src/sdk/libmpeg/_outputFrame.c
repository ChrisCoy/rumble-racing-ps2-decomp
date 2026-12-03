/* @orig func_001060F0 0x001060F0 */
#include "ps2types.h"

/* Forward declarations */
void _outputFrame(s32 frameIndex, s32 isVisible);
extern void _dispRefImage(void *arg0); /* func_001069E8 */
extern void _dispRefImageField(void *arg0, void *arg1); /* func_00106B00 */

/*
 * Global variables at addresses:
 * 0x1E0000 - 0x4A1C = 0x001DB5E4
 * 0x1E0000 - 0x4854 = 0x001DB7AC
 * 0x1E0000 - 0x4884 = 0x001DB77C
 * 0x1E0000 - 0x4A00 = 0x001DB600
 * 0x1E0000 - 0x49F8 = 0x001DB608
 * 0x1E0000 - 0x49EC = 0x001DB614
 * 0x1E0000 - 0x49E0 = 0x001DB620
 * 0x1E0000 - 0x49F4 = 0x001DB60C
 * 0x1E0000 - 0x49E8 = 0x001DB618
 */
extern u8 *D_001DB5E4;
extern s32 D_001DB7AC;
extern s32 D_001DB77C;
extern void *D_001DB600;
extern void *D_001DB608;
extern void *D_001DB60C;
extern void *D_001DB614;
extern void *D_001DB618;
extern void *D_001DB620;

/**
 * _outputFrame (0x001060F0)
 * Outputs/renders a frame according to system display mode and configuration.
 */
void _outputFrame(s32 frameIndex, s32 isVisible)
{
    u8 *state = *(u8 **)(D_001DB5E4 + 0x40);

    if (isVisible != 0) {
        if (D_001DB7AC == 3) {
            void *buf;
            if (D_001DB77C == 3) {
                buf = D_001DB608;
            } else {
                buf = D_001DB600;
            }
            _dispRefImage(buf); /* original also leaves frameIndex-1 in $a1; callee ignores it */
        } else {
            void *buf0;
            void *buf1;
            if (D_001DB77C == 3) {
                buf0 = D_001DB614;
                buf1 = D_001DB620;
            } else {
                buf0 = D_001DB60C;
                buf1 = D_001DB618;
            }
            _dispRefImageField(buf0, buf1); /* frameIndex-1 left in $a2, unused by callee */
        }
    }

    if (*(s32 *)(state + 0xF8) == 1) {
        *(s32 *)(state + 0xF8) = 2;
    }
}
