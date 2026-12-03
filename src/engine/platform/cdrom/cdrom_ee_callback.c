#include "ps2types.h"

extern s32 sceCdGetError(void);

extern s32 D_001EEFA4;                  /* CD read-in-progress flag */
extern void (*D_001EF044)(s32, s32);    /* user read-completion callback */
extern s32 D_001EF040;                  /* requested bytes for current read */

/*
 * EE CDVD callback (registered with sceCdCallback in cdrom_init).
 * On SCECdFuncRead (1) completion, clears the busy flag, checks sceCdGetError(),
 * and invokes the registered user callback with (bytes_read_or_m1, cd_error).
 */
void cdrom_ee_callback(u32 mode)
{
    /* 001220F4: andi $a0, $a0, 0xff -- widen param from u8 so dirty upper bits are masked */
    if (D_001EEFA4 != 0 && (mode & 0xff) == 1) {
        D_001EEFA4 = 0;
        if (D_001EF044 != NULL) {
            s32 err = sceCdGetError();
            if (err != 0) {
                D_001EF040 = -1;
            }
            D_001EF044(D_001EF040, err);
        }
    }
}
