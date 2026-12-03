/* @orig func_001076E8 0x001076E8 */
#include "ps2types.h"

extern s32 _dispatchMpegCallback(void *mp, void *cbData); /* func_00107698 */

/* _dispatchMpegCbNodata: builds a 0x20-byte callback record on the stack whose
 * type field is 1 (no-data) and dispatches it through _dispatchMpegCallback. */
s32 _dispatchMpegCbNodata(void *mp)
{
    u32 cbData[8];

    cbData[0] = 1;
    return _dispatchMpegCallback(mp, cbData);
}
