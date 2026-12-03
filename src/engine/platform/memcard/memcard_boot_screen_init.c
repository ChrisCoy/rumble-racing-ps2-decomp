/* @orig func_00167730 0x00167730 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void scene_init(s32, s32, s32);
extern void particle_sys_init(void);
extern void frontend_sys_init(void);
extern void memcard_boot_init_strings(void);
extern void strcat(void *, const void *);
extern void *cdrom_load_file(const char *, u32 *);
extern void *ipu_decode_image(void *, u32);
extern void *heap_alloc(s32, s32, s32);
extern void memcard_request_rescan(void);

/*
 * External data / variables
 */
extern u32 D_001F4A90;
extern u8 D_00228874;
extern u8 D_001E83E8[];
extern void *D_001F2054;
extern void *D_001F2058;
extern void *D_001F2084;
extern u32 D_001F2088;
extern void *D_001F2B1C;
extern void *D_001F207C;
extern s32 D_0022AC80;
extern u8 D_0022AC7E;
extern void *D_001F2080;
extern u8 D_0022B1DB;
extern u8 D_0022B1DA;
extern u8 D_0022B1D9;
extern u8 D_0022B1CC;
typedef struct ContextNode {
    u8 pad0[0xC8];
    u32 unk_C8;
    u32 unk_CC;
    u8 pad1[0x978 - 0xD0];
    u8 unk_978;
} ContextNode;
extern ContextNode *D_001F28FC;
extern u32 D_001F22B8;

struct TempData {
    f32 f;
    s16 h;
    u8 b;
    u8 pad;
};

/**
 * func_00167730 - Initializes game/race state, temporary buffer, and context parameters.
 */
void memcard_boot_screen_init(void) {
    char temp[64];
    s32 i;

    scene_init(2, 2, 0);
    particle_sys_init();

    D_001F4A90 = 0x00241A40;
    D_00228874 = 0;

    frontend_sys_init();
    memcard_boot_init_strings();

    for (i = 0; i < 7; i++) {
        temp[i] = (char)D_001E83E8[i];
    }

    strcat(temp, (const void *)0x001E83F0);
    strcat(temp, D_001F2054);

    D_001F2084 = cdrom_load_file(temp, &D_001F2088);
    if (D_001F2084 == NULL) {
        D_001F2B1C = NULL;
    }
    D_001F2B1C = ipu_decode_image(D_001F2084, D_001F2088);

    D_001F207C = heap_alloc(300, 2, 16);

    D_0022AC80 = -1;
    D_0022AC7E = 2;
    D_0022B1DB = 0;
    D_0022B1DA = 0;
    D_0022B1D9 = 0;
    D_001F2080 = D_001F2058;
    D_0022B1CC = 0;

    D_001F28FC->unk_978 = 0;
    D_001F28FC->unk_C8 = 1;
    D_001F28FC->unk_CC = 1;

    memcard_request_rescan();

    D_001F22B8 = 0;
}
