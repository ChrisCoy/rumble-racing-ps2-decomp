/* @orig func_0010DF30 0x0010DF30 */
#include "ps2types.h"

extern s32 _sceSifLoadModule(const char *path, s32 argLen, const char *args, void *result); /* func_0010DD30 */

/* sceSifLoadModule-style wrapper: forwards (path, argLen, args) to
 * _sceSifLoadModule with a NULL 4th argument ($a3 = 0) and returns its result. */
s32 sceSifLoadModule(const char *path, s32 argLen, const char *args)
{
    return _sceSifLoadModule(path, argLen, args, NULL);
}
