/* @orig func_0018BB10 0x0018BB10 */
#include "ps2types.h"

// Forward declaration of external functions and data
extern void util_mem_set(void *dst, s32 val, u32 size);

extern u8 D_00228640[];
extern u8 D_0022B200[];

/*
 * func_0018BB10
 * Initializes and copies configuration/game data tables into D_0022B200,
 * then computes and writes two 16-bit checksums over the 0x2544-byte structure.
 */
void memcard_pack_save_data(void)
{
    u8 *dst_base;
    u8 *src_base;
    s32 i, j, k;
    u16 sum1;
    u16 sum2;

    dst_base = (u8 *)D_0022B200;
    src_base = (u8 *)D_00228640;

    util_mem_set(dst_base, 0, 0x2544);

    *(u16 *)dst_base = 8;

    // Block 1: 2 x 11 bytes
    for (i = 0; i < 2; i++) {
        u8 *src = &src_base[0xc4 + i * 11];
        u8 *dst = &dst_base[2 + i * 11];
        for (j = 11; j > 0; j--) {
            *dst++ = *src++;
        }
    }

    // Block 2: 1 byte + 0x99 halfwords
    dst_base[0x18] = *(u8 *)(0x00228723);
    {
        u16 *src = (u16 *)(0x00228742);
        u16 *dst = (u16 *)&dst_base[0x1a];
        for (i = 0x99; i > 0; i--) {
            *dst++ = *src++;
        }
    }

    // Block 3: single byte assignments
    dst_base[0x14c] = *(u8 *)(0x00228875);
    dst_base[0x14d] = *(u8 *)(0x00228876);
    dst_base[0x154] = *(u8 *)(0x00228877);
    dst_base[0x155] = *(u8 *)(0x00228878);
    dst_base[0x156] = *(u8 *)(0x00228879);
    dst_base[0x157] = *(u8 *)(0x00228880);

    // Block 4: small byte loops
    for (i = 0; i < 3; i++) {
        dst_base[0x151 + i] = src_base[0x23a + i];
        dst_base[0x14e + i] = src_base[0x23d + i];
    }

    for (i = 0; i < 2; i++) {
        dst_base[0x158 + i] = src_base[0x241 + i];
        dst_base[0x15a + i] = src_base[0x243 + i];
    }

    for (i = 0; i < 3; i++) {
        dst_base[0x15c + i] = src_base[0x251 + i];
    }

    for (i = 0; i < 4; i++) {
        dst_base[0x15f + i] = src_base[0x255 + i];
    }

    for (i = 0; i < 2; i++) {
        dst_base[0x163 + i] = src_base[0x25a + i];
        dst_base[0x165 + i] = src_base[0x25c + i];
        dst_base[0x167 + i] = src_base[0x25e + i];
        dst_base[0x169 + i] = src_base[0x260 + i];
    }

    for (i = 0; i < 7; i++) {
        dst_base[0x16b + i] = src_base[0x262 + i];
        dst_base[0x172 + i] = src_base[0x269 + i];
    }

    // Block 5: single byte assignments
    dst_base[0x179] = *(u8 *)(0x002288b0);
    dst_base[0x17a] = *(u8 *)(0x002288b1);
    dst_base[0x17b] = *(u8 *)(0x002288b2);
    dst_base[0x17c] = *(u8 *)(0x002288b5);
    dst_base[0x17d] = *(u8 *)(0x002288b6);
    dst_base[0x17e] = *(u8 *)(0x002288b7);
    dst_base[0x17f] = *(u8 *)(0x002288b8);

    // Block 6: 8 x 2 x 11 x 4 floats (0x10 bytes)
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 2; j++) {
            f32 *src = (f32 *)&src_base[0x27c + i * 0x160 + j * 0xb0];
            f32 *dst = (f32 *)&dst_base[0x180 + i * 0x160 + j * 0xb0];
            for (k = 0; k < 11; k++) {
                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
                dst[3] = src[3];
                src += 4;
                dst += 4;
            }
        }
    }

    // Block 7: 8 x 2 x 10 x 5 floats (0x14 bytes)
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 2; j++) {
            f32 *src = (f32 *)&src_base[0xd7c + i * 400 + j * 200];
            f32 *dst = (f32 *)&dst_base[0xc80 + i * 400 + j * 200];
            for (k = 0; k < 10; k++) {
                dst[0] = src[0];
                dst[1] = src[1];
                dst[2] = src[2];
                dst[3] = src[3];
                dst[4] = src[4];
                src += 5;
                dst += 5;
            }
        }
    }

    // Block 8: byte copies
    for (i = 0; i < 7; i++) {
        dst_base[0x1900 + i] = src_base[0x19fc + i];
    }

    dst_base[0x1905] = *(u8 *)(0x0022a041);
    dst_base[0x1904] = *(u8 *)(0x0022a040);

    for (i = 0; i < 2; i++) {
        dst_base[0x1906 + i] = src_base[0x1a02 + i];
        dst_base[0x1908 + i] = src_base[0x1a04 + i];
        dst_base[0x190a + i] = src_base[0x1a06 + i];
    }

    dst_base[0x190c] = *(u8 *)(0x0022a048);
    dst_base[0x190d] = *(u8 *)(0x0022a049);

    // Block 9: 13 iterations x 5 float groups
    for (i = 0; i < 13; i++) {
        f32 *src1 = (f32 *)&src_base[0x1a0c + i * 100];
        f32 *dst1 = (f32 *)&dst_base[0x1910 + i * 100];
        f32 *src2 = (f32 *)&src_base[0x1f20 + i * 0x8c];
        f32 *dst2 = (f32 *)&dst_base[0x1e24 + i * 0x8c];

        for (j = 0; j < 5; j++) {
            dst1[0] = src1[0];
            dst1[1] = src1[1];
            dst1[2] = src1[2];
            dst1[3] = src1[3];
            dst1[4] = src1[4];
            src1 += 5;
            dst1 += 5;

            dst2[0] = src2[0];
            dst2[1] = src2[1];
            dst2[2] = src2[2];
            dst2[3] = src2[3];
            dst2[4] = src2[4];
            dst2[5] = src2[5];
            dst2[6] = src2[6];
            src2 += 7;
            dst2 += 7;
        }
    }

    *(u16 *)&dst_base[0x2542] = 0;
    *(u16 *)&dst_base[0x2540] = 0;

    // Checksum calculation over 0x2544 bytes
    sum1 = 0;
    sum2 = 0;
    for (i = 0; i < 0x2544; i++) {
        u8 val = dst_base[i];
        sum2 = (u16)(sum2 + val);
        sum1 = (u16)(sum1 + (u16)(i * val));
    }

    *(u16 *)&dst_base[0x2540] = sum1;
    *(u16 *)&dst_base[0x2542] = sum2;
}
