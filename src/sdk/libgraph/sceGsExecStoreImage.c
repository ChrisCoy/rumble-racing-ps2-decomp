/* @orig func_00101270 0x00101270 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 GsGetIMR(void);           /* GsGetIMR */
extern u32 GsPutIMR(u32 imr);        /* GsPutIMR */
extern void printf(const char *msg);

/*
 * Address-named globals
 */
extern const char D_001E5CE0[];
extern const char D_001E5D18[];
extern const char D_001E5D48[];
extern const char D_001E5D88[];
extern u128 D_001DB4C0;

/* Hardware register aliases */
#define REG_DMAC_CH1_CHCR (*(volatile u32 *)0x10009000)
#define REG_DMAC_CH1_MADR (*(volatile u32 *)0x10009010)
#define REG_DMAC_CH1_QWC  (*(volatile u32 *)0x10009020)
#define REG_GS_CSR        (*(volatile u64 *)0x12001000)
#define REG_GS_BUSDIR     (*(volatile u64 *)0x12001040)
#define REG_VIF1_STAT     (*(volatile u32 *)0x10003C00)
#define REG_VIF1_FBRST    (*(volatile u32 *)0x10003C10)
#define REG_GIF_CTRL      (*(volatile u32 *)0x10003000)
#define VIF1_FIFO_ADDR    0x10005000u   /* 128-bit FIFO: only ps2_copy_qword (lq/sq), never a u128 access */

/*
 * func_00101270: sceGsExecStoreImage
 * Executes a GS image store operation via VIF1 and DMAC channel 1.
 */
s32 sceGsExecStoreImage(u32 env, u32 image)
{
    u64 t1 = *(u64 *)(env + 0x40);
    u64 v0_reg = *(u64 *)(env + 0x20);
    s32 rrx = (s32)(t1 & 0xFFF);
    s32 rry = (s32)((t1 >> 32) & 0xFFF);
    u32 psm = (u32)((v0_reg >> 24) & 0x3F);

    s32 num_qwc = 0;
    s32 rem_qwc = 0;
    s32 rem_bytes = 0;
    s32 align_diff = 0;
    u32 align_y = 0;
    u32 timeout = 0;
    u32 old_imr;
    u32 dma_addr;
    s32 total_bits;
    u128 qword_buf;
    s32 i;

    if (psm < 0x3B) {
        switch (psm) {
        case 0:
        case 0x30:
            total_bits = (rrx * rry) << 2;
            rem_qwc = total_bits >> 4;
            rem_bytes = total_bits & 0xF;
            num_qwc = rem_qwc & ~7;
            rem_qwc = rem_qwc & 7;
            if (rem_bytes != 0) {
                align_y = (rry + 3) & 0x1FFC;
                align_diff = (rrx * align_y) >> 2;
                align_diff = align_diff - num_qwc - rem_qwc - 1;
            } else {
                align_y = rry;
                align_diff = 0;
            }
            break;

        case 1:
        case 0x31:
            total_bits = (rrx * rry) * 3;
            rem_qwc = total_bits >> 4;
            rem_bytes = total_bits & 0xF;
            num_qwc = rem_qwc & ~7;
            rem_qwc = rem_qwc & 7;
            if (rem_bytes != 0) {
                align_y = (rry + 0xF) & 0x1FF0;
                align_diff = ((rrx * align_y * 3) >> 4) - num_qwc - rem_qwc - 1;
            } else {
                align_y = rry;
                align_diff = 0;
            }
            break;

        case 2:
        case 10:
        case 0x32:
        case 0x3A:
            total_bits = (rrx * rry) << 1;
            rem_qwc = total_bits >> 4;
            rem_bytes = total_bits & 0xF;
            num_qwc = rem_qwc & ~7;
            rem_qwc = rem_qwc & 7;
            if (rem_bytes != 0) {
                align_y = (rry + 7) & ~7;
                align_diff = ((rrx * align_y) >> 3) - num_qwc - rem_qwc - 1;
            } else {
                align_y = rry;
                align_diff = 0;
            }
            break;

        case 0x13:
        case 0x1B:
            total_bits = rrx * rry;
            rem_qwc = total_bits >> 4;
            rem_bytes = total_bits & 0xF;
            num_qwc = rem_qwc & ~7;
            rem_qwc = rem_qwc & 7;
            if (rem_bytes != 0) {
                align_y = (rry + 7) & ~7;
                align_diff = ((rrx * align_y) >> 4) - num_qwc - rem_qwc - 1;
            } else {
                align_y = rry;
                align_diff = 0;
            }
            break;

        case 0x14:
        case 0x24:
        case 0x2C:
            total_bits = rrx * rry;
            rem_qwc = total_bits >> 5;
            rem_bytes = (total_bits >> 1) & 0xF;
            num_qwc = rem_qwc & ~7;
            rem_qwc = rem_qwc & 7;
            if (rem_bytes != 0) {
                align_y = (rry + 7) & ~7;
                align_diff = ((rrx * align_y) >> 5) - num_qwc - rem_qwc - 1;
            } else {
                align_y = rry;
                align_diff = 0;
            }
            break;

        default:
            break;
        }
    }

    if (rem_bytes != 0) {
        *(u64 *)((env + 0x40) | 0x20000000) = (u64)(u32)rrx | ((u64)align_y << 32);
    }

    while (REG_DMAC_CH1_CHCR & 0x100) {
        if (timeout > 0x1000000) {
            printf(D_001E5CE0);
            return -1;
        }
        timeout++;
    }

    old_imr = GsGetIMR();
    GsPutIMR(old_imr | 0x200);

    ps2_sd64(0x12001000, 2);
    REG_DMAC_CH1_QWC = 7;

    if ((env & 0x70000000) == 0x70000000) {
        dma_addr = (env & 0x0FFFFFFF) | 0x80000000;
    } else {
        dma_addr = env & 0x0FFFFFFF;
    }
    REG_DMAC_CH1_MADR = dma_addr;
    REG_DMAC_CH1_CHCR = 0x101;

    while (REG_DMAC_CH1_CHCR & 0x100) {
        if (timeout > 0x1000000) {
            printf(D_001E5CE0);
            return -1;
        }
        timeout++;
    }

    while ((ps2_ld64(0x12001000) & 2) == 0) {
        if (timeout > 0x1000000) {
            printf(D_001E5D18);
            ps2_copy_qword(VIF1_FIFO_ADDR, (u32)&D_001DB4C0);
            return -1;
        }
        timeout++;
    }

    REG_VIF1_STAT = 0x800000;
    ps2_sd64(0x12001040, 1);

    if (num_qwc != 0) {
        REG_DMAC_CH1_QWC = num_qwc;
        if ((image & 0x70000000) == 0x70000000) {
            dma_addr = (image & 0x0FFFFFFF) | 0x80000000;
        } else {
            dma_addr = image & 0x0FFFFFFF;
        }
        REG_DMAC_CH1_MADR = dma_addr;
        REG_DMAC_CH1_CHCR = 0x100;

        while (REG_DMAC_CH1_CHCR & 0x100) {
            if (timeout > 0x1000000) {
                printf(D_001E5D48);
                ps2_sd64(0x12001000, 0x100);
                ps2_sd64(0x12001040, 0);
                REG_GIF_CTRL = 1;
                REG_VIF1_FBRST = 1;
                return -1;
            }
            timeout++;
        }
    }

    if (rem_qwc != 0) {
        u128 *dst = (u128 *)(image + (num_qwc << 4));
        for (i = 0; i < rem_qwc; i++) {
            while ((REG_VIF1_STAT & 0x1F000000) == 0) {
                if (timeout > 0x1000000) {
                    printf(D_001E5D88);
                    ps2_sd64(0x12001000, 0x100);
                    ps2_sd64(0x12001040, 0);
                    REG_GIF_CTRL = 1;
                    REG_VIF1_FBRST = 1;
                    return -1;
                }
                timeout++;
            }
            ps2_copy_qword((u32)dst, VIF1_FIFO_ADDR);   /* lq/sq 0x10177C */
            dst++;
        }
    }

    if (rem_bytes != 0) {
        while ((REG_VIF1_STAT & 0x1F000000) == 0) {
            if (timeout > 0x1000000) {
                printf(D_001E5D88);
                ps2_sd64(0x12001000, 0x100);
                ps2_sd64(0x12001040, 0);
                REG_GIF_CTRL = 1;
                REG_VIF1_FBRST = 1;
                return -1;
            }
            timeout++;
        }

        ps2_copy_qword((u32)&qword_buf, VIF1_FIFO_ADDR);
        for (i = 0; i < rem_bytes; i++) {
            ((u8 *)(image + ((num_qwc + rem_qwc) << 4)))[i] = ((u8 *)&qword_buf)[i];
        }

        if (align_diff > 0) {
            for (i = 0; i < align_diff; i++) {
                while ((REG_VIF1_STAT & 0x1F000000) == 0) {
                    if (timeout > 0x1000000) {
                        printf(D_001E5D88);
                        ps2_sd64(0x12001000, 0x100);
                        ps2_sd64(0x12001040, 0);
                        REG_GIF_CTRL = 1;
                        REG_VIF1_FBRST = 1;
                        return -1;
                    }
                    timeout++;
                }
                ps2_copy_qword((u32)&qword_buf, VIF1_FIFO_ADDR);
            }
        }
    }

    REG_VIF1_STAT = 0;
    ps2_sd64(0x12001040, 0);
    GsPutIMR(old_imr);
    ps2_sd64(0x12001000, 2);
    ps2_copy_qword(VIF1_FIFO_ADDR, (u32)&D_001DB4C0);

    return 0;
}
