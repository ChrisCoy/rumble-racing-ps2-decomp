/* @orig func_00169BA0 0x00169BA0 */
#include "ps2types.h"
#include "engine/graphics/o3d.h"

extern void *tex_bank_get(u32); /* value of entry [n] of the current resource table: here a texture bank */
extern s32 tex_bank_find_by_id(void *, u32); /* index of the record with key n in a bank */

/**
 * o3d_expf_build_packets - build the GIF packet head of every draw packet of an 'ExpF' chunk.
 *
 * Per O3dPacket (count at +8, 0x7F0 bytes apiece from +0x10), reading the key (+0x10) and the bank handle (+0x20) the file stored
 * there first, it looks the texture up (bank = resource table entry, record = bank key lookup, 0x48-byte records) and writes
 *   +0x00 GIF tag NLOOP 4, A+D                 +0x10 TEX0 (TBP0 | TBW << 14 | PSM << 20 | TW << 26 | TH << 30 | TCC << 34 |
 *   +0x20 MIPTBP1_1 (TBP1.. / TBW1.. packed)           CBP << 37 | CPSM << 51 | CLD = 1 << 61), register 6 or 7 (record context byte +0x31)
 *   +0x30 PRMODE: TME | ABE (record flag +0x45) << 6 | CTXT (context 2) << 9, register 0x1B
 *   +0x40 CLAMP: WMS / WMT from record flags +0x47, register 8 or 9
 *   +0x50 GIF tag NLOOP 0x48, EOP, PRIM triangle, PACKED ST RGBAQ XYZ2 for the vertex data that follows
 * and collects the ABE bits, first packet in the highest bit, into the mask stored at +0xC. NULL is ignored.
 * Only the low word of each register-id slot is written (the high word is zero in the file). Caller: o3d_parse_chunks.
 * @orig func_00169BA0
 */
void o3d_expf_build_packets(u8 *expf)
{
    if (expf != NULL) {
        s32 count = *(s32 *)(expf + 8);
        u8 *entry = expf + 0x10;
        u32 blend_mask = 0;
        if (count != 0) {
            do {
                u32 bank_ref = *(u32 *)(entry + 0x20);
                u32 key = *(u32 *)(entry + 0x10);
                u8 *bank = (u8 *)tex_bank_get(bank_ref);
                s32 idx = tex_bank_find_by_id(bank, key);
                u8 *rec = *(u8 **)(bank + 0xc) + idx * 72;
                u64 blend = (*(s8 *)(rec + 0x45) != 0) ? 1 : 0;
                *(u64 *)(entry + 0x00) = O3D_GIFTAG_AD4;
                *(u64 *)(entry + 0x08) = O3D_GIFREGS_AD;
                s8 pal_idx = *(s8 *)(rec + 0x44);
                s16 tbw = *(s16 *)(rec + 0x0A);
                s8 psm = *(s8 *)(rec + 0x30);
                s16 tbp = *(s16 *)(rec + 0x08);
                s8 tw = *(s8 *)(rec + 0x42);
                s8 th = *(s8 *)(rec + 0x43);
                u8 *pal = *(u8 **)(bank + 0x10) + pal_idx * 12;
                u64 tex0 = ((u64)(u16)tbp)
                         | ((u64)(u16)tbw << 14)
                         | ((u64)(u8)psm << 20)
                         | ((u64)(u8)tw << 26)
                         | ((u64)(u8)th << 30)
                         | (4ULL << 32)
                         | ((u64)(u16)*(s16 *)(pal + 6) << 37)
                         | ((u64)(u16)*(s16 *)(pal + 10) << 51)
                         | (0x2000ULL << 48);
                *(u64 *)(entry + 0x10) = tex0;
                s8 context = *(s8 *)(rec + 0x31);
                *(u32 *)(entry + 0x18) = (context == 1) ? 7 : 6;
                s16 tbp1 = *(s16 *)(rec + 0x14);
                s16 tbw1 = *(s16 *)(rec + 0x16);
                s16 tbp2 = *(s16 *)(rec + 0x20);
                s16 tbw2 = *(s16 *)(rec + 0x22);
                s16 tbp3 = *(s16 *)(rec + 0x2c);
                s16 tbw3 = *(s16 *)(rec + 0x2e);
                u64 miptbp1 = ((u64)(u16)tbp1)
                            | ((u64)(u16)tbw1 << 14)
                            | ((u64)(u16)tbp2 << 20)
                            | ((u64)(u16)tbw2 << 34)
                            | ((u64)(u16)tbp3 << 40)
                            | ((u64)(u16)tbw3 << 54);
                *(u64 *)(entry + 0x20) = miptbp1;
                *(u32 *)(entry + 0x28) = 0x34;
                u64 is_context2 = (context == 1) ? 1 : 0;
                u64 prmode = 0x10 | (blend << 6) | (is_context2 << 9);
                *(u64 *)(entry + 0x30) = prmode;
                *(u32 *)(entry + 0x38) = 0x1B;
                u8 wrap = *(u8 *)(rec + 0x47);
                u64 wms = wrap & 1;
                u64 wmt = (wrap & 2) != 0 ? 1 : 0;
                *(u64 *)(entry + 0x40) = wms | (wmt << 2);
                *(u32 *)(entry + 0x48) = (context == 1) ? 9 : 8;
                *(u64 *)(entry + 0x50) = O3D_GIFTAG_VERTS;
                *(u64 *)(entry + 0x58) = O3D_GIFREGS_VERTS;
                blend_mask = (blend_mask << 1) | (u32)blend;
                entry += O3D_PACKET_BYTES;
                count--;
            } while (count != 0);
        }
        *(u32 *)(expf + 0x0C) = blend_mask;
    }
}
