/* @orig func_0018C120 0x0018C120 */
#include "ps2types.h"

/* Forward declarations of external functions */
extern void sprintf(void *dst, const void *src1, const void *src2, const void *src3); /* func_0011AA40 */
extern void strcpy(void *dst, const void *src); /* func_0011AF44 */
extern s16 strlen(const void *src); /* func_0011B058 */
extern void util_mem_copy(void *dst, const void *src, s32 size); /* func_00120330 */
extern void heap_free(u32 val); /* func_00121230 */
extern void memcard_pack_save_data(void); /* func_0018BB10 */
extern void memcard_encode_title_sjis(void); /* func_0018C050 */
extern u8 memcard_delete(u32 ctx, u32 unused, const void *param); /* func_001C4440 */
extern u8 memcard_mkdir(u32 ctx, u32 unused, const void *param); /* func_001C4520 */
extern u32 memcard_chdir(u32 param1, u32 param2, u32 param3, u32 param4); /* func_001C4600 */

/* External data definitions (resolved at link time by original addresses) */
extern u8 *D_001F28FC;
extern u8 D_001E89C8[];
extern u8 D_001E89D8[];
extern u8 D_001E89E0[];
extern u8 D_001E89F0[];
extern u8 D_001E8A00[];
extern u8 D_001E8A10[];
extern u8 D_001E8A24[];
extern u8 D_001E8A28[];

extern u8 D_001ECA10[];
extern u8 D_001ECA50[];
extern u8 D_001ECA80[];
extern u8 D_001ECAB0[];

extern u32 D_0022AC80;
extern u8 D_0022ACE0[];
extern s32 D_0022B1C0;
extern s8 D_0022B1CD;
extern s8 D_0022B1D8;
extern u32 D_0022D744;

/*
 * func_0018C120:
 * Initializes and copies configuration/state buffers into the main context,
 * then checks game/race mode status to execute corresponding handler and
 * update state flags.
 */
s32 memcard_prepare_save_dir(void) {
    u8 *ctx = D_001F28FC;
    u8 *buf = *(u8 **)(ctx + 0x998);

    strcpy(buf, D_001E89D8);
    *(s16 *)(buf + 0x06) = (s16)(strlen(D_001E89C8) << 1);
    *(u32 *)(buf + 0x0C) = 0x60;

    util_mem_copy(buf + 0x10, D_001ECA10, 0x40);
    util_mem_copy(buf + 0x50, D_001ECA50, 0x30);
    util_mem_copy(buf + 0x80, D_001ECA80, 0x30);
    util_mem_copy(buf + 0xB0, D_001ECAB0, 0x10);

    memcard_encode_title_sjis();

    strcpy(buf + 0xC0, (void *)D_0022D744);
    strcpy(buf + 0x104, D_001E89E0);
    strcpy(buf + 0x144, D_001E89F0);
    strcpy(buf + 0x184, D_001E8A00);

    heap_free(D_0022D744);
    memcard_pack_save_data();

    if (D_0022B1D8 < -1) {
        if (D_0022B1C0 < 3) {
            memcard_delete(D_0022AC80, 0, D_001E8A10);
            D_0022B1CD = 0x11;
        } else {
            void *param4 = (void *)(D_0022ACE0 + (D_0022B1C0 - 1) * 0x40);
            sprintf(ctx + 0x99C, D_001E8A28, D_001E8A10, param4);
            memcard_delete(D_0022AC80, 0, ctx + 0x99C);
            D_0022B1CD = (s8)(D_0022B1C0 + 0x0F);
        }
    } else {
        if (D_0022B1D8 == -1) {
            if (memcard_mkdir(D_0022AC80, 0, D_001E8A10) != 0) {
                return 0;
            }
        } else {
            if ((u8)memcard_chdir(D_0022AC80, 0, (u32)D_001E8A24, 0) != 0) {
                return 0;
            }
        }
        D_0022B1CD = 0x10;
    }

    *(s32 *)(ctx + 0xCC) = (s32)D_0022B1CD;
    return 1;
}
