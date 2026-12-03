/* @orig func_0012F530 0x0012F530 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u8 *res_chunk_data(u8 *base, u32 size, u32 id, u32 type);
extern void heap_free(void *param_1);

/*
 * Global variables
 */
extern u8 D_001F21BF;
extern u8 D_00228880;
extern u8 D_001E0420[];

/*
 * func_0012F530
 *
 * Checks state flags, processes and scales telemetry/transform data retrieved
 * from func_00127D30 (tag 'TACT' / 0x74414354), stores it into a fixed-stride table
 * at 0x001E0420 (stride 0x80 bytes per entry indexed by offset 0x14), then tail-calls
 * or forwards to func_00121230.
 */
void res_load_tact_emitter(void *param_1)
{
    u32 *args = (u32 *)param_1;
    u8 *ptr = res_chunk_data((u8 *)args[0], args[9], 0x74414354, args[8]);
    u8 *entry = ptr - 4;

    if ((D_001F21BF == 0 || (*(u32 *)(entry + 0x1C) & 0x4000) == 0) && D_00228880 == 1) {
        s32 index = *(s32 *)(entry + 0x14);
        u8 *dst = &D_001E0420[index << 7];

        *(u32 *)(dst + 0x00) = *(u32 *)(entry + 0x18);
        *(u32 *)(dst + 0x04) = *(u32 *)(entry + 0x1C);
        *(f32 *)(dst + 0x08) = *(f32 *)(entry + 0x20);
        *(f32 *)(dst + 0x0C) = *(f32 *)(entry + 0x24);

        *(f32 *)(dst + 0x10) = (*(f32 *)(entry + 0x28) * 64.0f) * 0.0009765625f;
        *(f32 *)(dst + 0x14) = (*(f32 *)(entry + 0x2C) * 64.0f) * 0.0009765625f;
        *(f32 *)(dst + 0x18) = (*(f32 *)(entry + 0x30) * 64.0f) * 0.0009765625f;

        *(f32 *)(dst + 0x1C) = ((f32)*(s32 *)(entry + 0x34) * 3.1415927f) / 2048.0f;
        *(f32 *)(dst + 0x20) = ((f32)*(s32 *)(entry + 0x38) * 3.1415927f) / 2048.0f;

        *(f32 *)(dst + 0x24) = *(f32 *)(entry + 0x3C);
        *(f32 *)(dst + 0x28) = *(f32 *)(entry + 0x40);

        *(f32 *)(dst + 0x30) = *(f32 *)(entry + 0x44);
        *(f32 *)(dst + 0x34) = *(f32 *)(entry + 0x48);
        *(f32 *)(dst + 0x38) = *(f32 *)(entry + 0x4C);
        *(f32 *)(dst + 0x3C) = *(f32 *)(entry + 0x50);
        *(f32 *)(dst + 0x40) = *(f32 *)(entry + 0x54);
        *(f32 *)(dst + 0x44) = *(f32 *)(entry + 0x58);
        *(f32 *)(dst + 0x48) = *(f32 *)(entry + 0x5C);
        *(f32 *)(dst + 0x4C) = *(f32 *)(entry + 0x60);
        *(f32 *)(dst + 0x50) = *(f32 *)(entry + 0x64);
        *(f32 *)(dst + 0x54) = *(f32 *)(entry + 0x68);
        *(f32 *)(dst + 0x58) = *(f32 *)(entry + 0x6C);
        *(f32 *)(dst + 0x5C) = *(f32 *)(entry + 0x70);
    }

    heap_free(param_1);
}
