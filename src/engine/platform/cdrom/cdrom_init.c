/* @orig func_001224D0 0x001224D0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern s32 ChangeThreadPriority(s32 thread_id, s32 priority); /* ChangeThreadPriority */
extern s32 GetThreadId(void);                        /* GetThreadId */
extern void sceFsReset(void); /* func_0010CEF8 */
extern void sceCdCallback(void *arg); /* func_0010F928 */
extern void sceCdInitEeCB(s32 r, void *buf, s32 size); /* func_0010FAE0 */
extern s32 sceCdInit(s32 mode); /* func_001112D0 */
extern s32 sceCdDiskReady(s32 mode); /* func_001115B8 */
extern void sceCdGetDiskType(void); /* func_00111868 */
extern void sceCdMmode(s32 arg); /* func_00111C10 */
extern void *heap_sys_alloc(s32 size, s32 align); /* func_001201F0 */
extern void cdrom_ee_callback(u8 mode); /* func_001220E0 */

/*
 * Global variables at specific gp-relative/data addresses:
 *   -0x274c($gp) -> 0x001EEFA4
 *   -0x2748($gp) -> 0x001EEFA8
 *   -0x26ac($gp) -> 0x001EF044
 *   -0x2740($gp) -> 0x001EEFB0
 */
extern u32 D_001EEFA4;
extern void *D_001EEFA8;
extern u32 D_001EF044;
extern u8 D_001EEFB0[];

/*
 * Initializes audio / streaming thread subsystem.
 * Clears flags in a 2-element / 4-entry table, checks readiness via func_001112D0,
 * allocates a 0x2000-byte buffer aligned to 0x10, configures DMA/thread priority,
 * and starts audio processing.
 */
s32 cdrom_init(void) {
    s32 i;
    u8 *ptr;

    D_001EEFA4 = 0;
    D_001EF044 = 0;

    ptr = D_001EEFB0;
    for (i = 0; i < 4; i += 2) {
        ptr[0x20] = 0;
        ptr[0x44] = 0;
        ptr += 0x48;
    }

    if (sceCdInit(0) == 0) {
        return -1;
    }

    sceCdMmode(1);
    sceFsReset();

    D_001EEFA8 = heap_sys_alloc(0x2000, 0x10);
    sceCdInitEeCB(0, D_001EEFA8, 0x2000);

    ChangeThreadPriority(GetThreadId(), 1);
    sceCdCallback((void *)cdrom_ee_callback);
    sceCdDiskReady(0);
    sceCdGetDiskType();

    return 0;
}
