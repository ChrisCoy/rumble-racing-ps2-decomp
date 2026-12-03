#include "ps2types.h"

extern void sceGsResetPath(void);
extern void sceGsResetGraph(s32 mode, s32 interlace, s32 omode, s32 ffmode);
extern void sceGsSetDefDBuffDc(void *db, s32 psm, s32 w, s32 h, s32 ztest, s32 zpsm, s32 clear);
extern s32  sceGsSyncV(void);
extern void gs_clear_framebuffers(void); /* func_00122590 */

extern u8  D_001EF050[]; /* sceGsDBuffDc */
extern u64 D_001EF1D0;   /* clear color/z for buffer 0 */
extern u64 D_001EF340;   /* clear color/z for buffer 1 */
extern u32 D_001EF384;   /* frame counter */
extern u16 D_001EF380;   /* interlace field parity */

/* Initializes the GS for 512x224 NTSC interlaced double-buffered rendering and clears VRAM. */
void gs_display_init(void)
{
    s32 field;

    sceGsResetPath();
    sceGsResetGraph(0, 1, 2, 1);
    sceGsSetDefDBuffDc(D_001EF050, 1, 0x200, 0xE0, 2, 0x31, 0);

    D_001EF1D0 = 0x3F80000080201010ULL;
    D_001EF340 = 0x3F80000080201010ULL;
    D_001EF384 = 0;

    field = sceGsSyncV();
    D_001EF380 = (u16)(field == 0);

    gs_clear_framebuffers();
}
