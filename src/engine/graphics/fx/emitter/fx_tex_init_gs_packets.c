/* @orig func_00155FB0 0x00155FB0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 gs_get_zbuf_config(void);

/*
 * Structure for 128-bit DMA/GIF/packet tags or hardware registers,
 * written using 128-bit stores (sq) or 64-bit store pairs (sd).
 *
 * Notice the disassembler misdecoded R5900 MMI instructions:
 * 0x7fbf0030 = sq $ra, 0x30($sp)
 * 0x7fb20020 = sq $s2, 0x20($sp)
 * 0x7fb10010 = sq $s1, 0x10($sp)
 * 0x7fb00000 = sq $s0, 0x00($sp)
 * 0x7ba40040 = sq $w1, ... -> sq $a0, 0x440($gp) / sq of temporary buffer
 * 0x7bbf0030 = lq $ra, 0x30($sp)
 * 0x7bb20020 = lq $s2, 0x20($sp)
 * 0x7bb10010 = lq $s1, 0x10($sp)
 * 0x7bb00000 = lq $s0, 0x00($sp)
 *
 * The function constructs several 128-bit packets in a local buffer on stack (0x40($sp)),
 * and writes them to memory / hardware buffers relative to a base table.
 */
typedef struct {
    u32 w0;
    u32 w1;
    u32 w2;
    u32 w3;
} Packet128;

extern Packet128 D_000003C0;
extern Packet128 D_000003D0;
extern Packet128 D_000003E0;
extern Packet128 D_000003F0;
extern Packet128 D_00000400;
extern Packet128 D_00000410;
extern Packet128 D_00000420;
extern Packet128 D_00000430;
extern Packet128 D_00000440;
extern Packet128 D_00000450;
extern Packet128 D_00000460;
extern Packet128 D_00000470;
extern Packet128 D_00000480;

/*
 * func_00155FB0:
 * Initializes a sequence of 128-bit configuration / DMA packets
 * both before and after a call to func_00122740.
 */
void fx_tex_init_gs_packets(void)
{
    u32 ret;

    /* Packet 1 */
    D_00000440.w0 = 0x8003;
    D_00000440.w1 = 0x10000000;
    D_00000440.w2 = 0x0000000E;
    D_00000440.w3 = 0;

    /* Packet 2 */
    D_00000430.w0 = 0x8002;
    D_00000430.w1 = 0x10000000;
    D_00000430.w2 = 0x0000000E;
    D_00000430.w3 = 0;

    /* Packet 3 */
    D_00000420.w0 = 0x44;
    D_00000420.w1 = 0;
    D_00000420.w2 = 0x42;
    D_00000420.w3 = 0;

    /* Packet 4 */
    D_00000410.w0 = 0x48;
    D_00000410.w1 = 0;
    D_00000410.w2 = 0x42;
    D_00000410.w3 = 0;

    /* Packet 5 */
    D_00000400.w0 = 0x42;
    D_00000400.w1 = 0;
    D_00000400.w2 = 0x42;
    D_00000400.w3 = 0;

    /* Packet 6 */
    D_000003F0.w0 = 0x00070000;
    D_000003F0.w1 = 0;
    D_000003F0.w2 = 0x47;
    D_000003F0.w3 = 0;

    /* Packet 7 */
    D_000003E0.w0 = 0x00030000;
    D_000003E0.w1 = 0;
    D_000003E0.w2 = 0x47;
    D_000003E0.w3 = 0;

    ret = gs_get_zbuf_config();

    /* Packet 8 */
    D_000003D0.w0 = ret;
    D_000003D0.w1 = 0;
    D_000003D0.w2 = 0x4E;
    D_000003D0.w3 = 0;

    /* Packet 9 */
    D_000003C0.w0 = ret;
    D_000003C0.w1 = 1;
    D_000003C0.w2 = 0x4E;
    D_000003C0.w3 = 0;

    /* Packet 10 */
    D_00000460.w0 = 0x8001;
    D_00000460.w1 = 0x10000000;
    D_00000460.w2 = 0x0000000E;
    D_00000460.w3 = 0;

    /* Packet 11 */
    D_00000470.w0 = 0x8080;
    D_00000470.w1 = 0x40;
    D_00000470.w2 = 0x3B;
    D_00000470.w3 = 0;

    /* Packet 12 */
    D_00000480.w0 = 0x8001;
    D_00000480.w1 = 0x10000000;
    D_00000480.w2 = 0x0000000E;
    D_00000480.w3 = 0;

    /* Packet 13 */
    D_00000450.w0 = 1;
    D_00000450.w1 = 0;
    D_00000450.w2 = 0x1A;
    D_00000450.w3 = 0;
}
