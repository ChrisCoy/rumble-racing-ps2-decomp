/* @orig func_00128090 0x00128090 */
#include "ps2types.h"

extern u32 heap_alloc(u32 size, s32 mode, u32 alignment); /* func_00120E60 */
extern void *util_mem_copy(void *dest, const void *src, u32 n); /* func_00120330 */
extern s32 gs_vram_alloc(void *alloc, s32 size); /* func_0012A9F0 */
extern s32 sceGsSetDefLoadImage(u64 *packet, s16 dbp, s16 dbw, s16 psm, s16 x, s16 y, s16 w, s16 h); /* func_00100DC8 */
extern void FlushCache(s32 mode); /* func_00109620 */
extern s32 sceGsExecLoadImage(void *image, void *data); /* func_001010F0 */
extern s32 sceGsSyncPath(s32 mode); /* func_00100AB0 */

#define TEX_DROP_TOP_MIP     GP8(-0x14A0)                  /* 1 = drop mip 0 (saves 0x400 GS VRAM blocks) */
#define GS_VRAM_SMALL_ALLOC  ((void *)(ps2_gp - 0x1490))   /* D_001F0260: GsVramAlloc for texture/palette uploads */
#define CLUT_DIM_TABLE       ((const u8 *)(ps2_gp - 0x7F80)) /* 2 bytes (w, h) per CLUT size index */

typedef struct TexBank {
    s16 vram_blocks;  /* 0x00 total GS VRAM blocks needed */
    s16 n_textures;   /* 0x02 number of 0x48-byte texture records */
    s8 n_cluts;       /* 0x04 number of 12-byte CLUT records */
    s8 n_groups;      /* 0x05 number of texture groups in the source stream */
    s8 n_words;       /* 0x06 number of header words */
    s8 pad_07;
    u32 *words;       /* 0x08 */
    u8 *textures;     /* 0x0C: n_textures records of 0x48 bytes (mip table + dimensions) */
    u8 *cluts;        /* 0x10: n_cluts records of 12 bytes */
    s32 vram_base;    /* 0x14 GS VRAM base block (DBP) from gs_vram_alloc, or 0 if secondary */
    void *pixel_copy; /* 0x18 heap copy of pixel blob (when secondary != 0) */
    void *clut_copy;  /* 0x1C heap copy of CLUT blob (when secondary != 0) */
} TexBank;
_Static_assert(sizeof(TexBank) == 0x20, "TexBank");

static void upload_gs_image(u64 *pkt, s16 dbp, s16 dbw, s16 psm, s16 w, s16 h, void *data) {
    sceGsSetDefLoadImage(pkt, dbp, dbw, psm, 0, 0, w, h);
    FlushCache(0);
    sceGsExecLoadImage(pkt, data);
    sceGsSyncPath(0);
}

/**
 * tex_bank_load - unpack a 'txf ' texture bank and upload its textures and CLUTs to GS VRAM.
 *
 * Allocates a TexBank plus its word, texture (0x48 B each), and CLUT (12 B each) tables.
 * When secondary == 0, allocates GS VRAM from GS_VRAM_SMALL_ALLOC, rebases all TBP/CBP fields,
 * and uploads every mip level and CLUT with sceGsExecLoadImage. When secondary != 0, copies the
 * raw pixel and CLUT blobs to the heap instead of uploading. When TEX_DROP_TOP_MIP is set
 * (flagged cars in res_dispatch_chunks), drops mip 0 from every texture and shrinks VRAM by 0x400.
 * 2 callers (txf_load, func_001A5C30).
 * @orig func_00128090
 */
TexBank *tex_bank_load(u8 *src, s32 secondary) {
    u64 pkt[12] __attribute__((aligned(16)));
    u8 *hdr = src + 0x10;
    u8 *p = src + 0x18;
    u8 *blob;
    TexBank *bank;
    s32 i, j, k, rec;

    bank = (TexBank *)heap_alloc((s8)hdr[6] * 4 + 0x20 + *(s16 *)(hdr + 2) * 0x48 + (s8)hdr[4] * 12, 2, 0x10);
    *(s16 *)((u8 *)bank + 0) = *(s16 *)(hdr + 0);
    *(s16 *)((u8 *)bank + 2) = *(s16 *)(hdr + 2);
    *(s16 *)((u8 *)bank + 4) = *(s16 *)(hdr + 4);
    *(s16 *)((u8 *)bank + 6) = *(s16 *)(hdr + 6);
    bank->words = (u32 *)((u8 *)bank + 0x20);
    bank->textures = (u8 *)bank->words + bank->n_words * 4;
    bank->cluts = bank->textures + bank->n_textures * 0x48;

    for (i = 0; i < bank->n_words; i++) {
        bank->words[i] = *(u32 *)p;
        p += 4;
    }

    rec = 0;
    for (i = 0; i < bank->n_groups; i++) {
        s32 n = *(s32 *)(p + 8);
        p += 0xC;
        for (j = 0; j < n; j++) {
            u32 *d = (u32 *)(bank->textures + rec);
            for (k = 0; k < 18; k += 2) {
                d[k] = ((u32 *)p)[k];
                d[k + 1] = ((u32 *)p)[k + 1];
            }
            p += 0x48;
            rec += 0x48;
        }
    }

    for (i = 0; i < bank->n_cluts; i++) {
        f32 *s = (f32 *)(p + 8 + i * 12), *d = (f32 *)(bank->cluts + i * 12);
        d[0] = s[0];
        d[1] = s[1];
        d[2] = s[2];
    }
    blob = p + 8 + *(s32 *)(p + 4);
    p = blob + 8;

    if (secondary) {
        bank->pixel_copy = (void *)heap_alloc(*(s32 *)(blob + 4), 2, 0x10);
        util_mem_copy(bank->pixel_copy, p, *(s32 *)(blob + 4));
    } else {
        bank->pixel_copy = 0;
    }
    if (TEX_DROP_TOP_MIP) {
        bank->vram_blocks -= 0x400;
    }
    bank->vram_base = secondary ? 0 : gs_vram_alloc(GS_VRAM_SMALL_ALLOC, bank->vram_blocks);

    for (i = 0; i < bank->n_textures; i++) {
        u8 *tex = bank->textures + i * 0x48;
        u8 *mip = tex;
        for (j = 0; j < (s8)tex[0x31]; j++, mip += 0xC) {
            *(s16 *)(mip + 8) += (s16)bank->vram_base;
            if (TEX_DROP_TOP_MIP) {
                if (j == 0) {
                    continue;
                }
                *(s16 *)(mip + 8) -= 0x400;
            }
            if (!secondary) {
                upload_gs_image(pkt, *(s16 *)(mip + 8), *(s16 *)(mip + 0xA), (s8)tex[0x30],
                                (s16)((s32)*(u16 *)(tex + 0x3E) >> j), *(s16 *)(mip + 6), p + *(s32 *)mip);
            }
        }
        if (TEX_DROP_TOP_MIP) {
            f32 *f = (f32 *)tex;
            tex[0x31] = (s8)tex[0x31] - 1;
            for (j = 0; j < (s8)tex[0x31]; j++, f += 3) {
                f[0] = f[3];
                f[1] = f[4];
                f[2] = f[5];
            }
            *(u16 *)(tex + 0x3E) >>= 1;
            *(u16 *)(tex + 0x40) >>= 1;
            tex[0x42] -= 1;
            tex[0x43] -= 1;
        }
    }

    p += *(s32 *)(blob + 4);
    if (secondary) {
        bank->clut_copy = (void *)heap_alloc(*(s32 *)(blob + 4), 2, 0x10);
        util_mem_copy(bank->clut_copy, p + 8, *(s32 *)(blob + 4));
    } else {
        bank->clut_copy = 0;
    }

    for (i = 0; i < bank->n_cluts; i++) {
        u8 *clut = bank->cluts + i * 12;
        *(s16 *)(clut + 6) += (s16)bank->vram_base;
        if (TEX_DROP_TOP_MIP) {
            *(s16 *)(clut + 6) -= 0x400;
        }
        if (!secondary) {
            const u8 *wh = CLUT_DIM_TABLE + *(s16 *)(clut + 8) * 2;
            upload_gs_image(pkt, *(s16 *)(clut + 6), 1, *(s16 *)(clut + 0xA), wh[0], wh[1], p + 8 + *(s32 *)clut);
        }
    }
    return bank;
}
