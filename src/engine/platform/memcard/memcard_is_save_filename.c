/* @orig func_0018CE10 0x0018CE10 */
#include "ps2types.h"

extern s32 strcmp(void *s1, void *s2);

/**
 * Returns 1 if `filename` matches any of the 5 Rumble Racing save/icon
 * filenames (0x001E8AA0, 0x001E8A00, 0x001E89F0, 0x001E89E0, 0x001E8AB8).
 *
 * @orig func_0018CE10
 */
s32 memcard_is_save_filename(void *filename)
{
    if (strcmp(filename, (void *)0x001E8AA0) == 0) {
        return 1;
    }
    if (strcmp(filename, (void *)0x001E8A00) == 0) {
        return 1;
    }
    if (strcmp(filename, (void *)0x001E89F0) == 0) {
        return 1;
    }
    if (strcmp(filename, (void *)0x001E89E0) == 0) {
        return 1;
    }
    if (strcmp(filename, (void *)0x001E8AB8) != 0) {
        return 0;
    }
    return 1;
}
