/* @orig func_001B9BC0 0x001B9BC0 */
#include "ps2types.h"

/*
 * External function declarations
 */
extern void vu1_upload_microcode(void);
extern void vu1_init_double_buffer(void);

/*
 * Memory-mapped I/O / Hardware registers at 0x1100C450, 0x1100C5E0, 0x1100C7A0
 * Address calculation: 0x11010000 - 0x3bb0 = 0x1100C450
 */
extern u32 D_1100C450;
extern u32 D_1100C454;
extern u32 D_1100C458;
extern u32 D_1100C45C;

extern u32 D_1100C5E0;
extern u32 D_1100C5E4;
extern u32 D_1100C5E8;
extern u32 D_1100C5EC;

extern u32 D_1100C7A0;
extern u32 D_1100C7A4;
extern u32 D_1100C7A8;
extern u32 D_1100C7AC;

/**
 * Initializes GS/hardware registers after calling two setup subroutines.
 */
void vu1_init_all(void) {
    u32 val1;
    u32 val2;
    u32 val3;

    vu1_upload_microcode();
    vu1_init_double_buffer();

    val1 = 0x8004;
    val2 = 0x300EC000;
    val3 = 0x412;

    D_1100C450 = val1;
    D_1100C454 = val2;
    D_1100C458 = val3;
    D_1100C45C = 0;

    D_1100C5E0 = val1;
    D_1100C5E4 = val2;
    D_1100C5E8 = val3;
    D_1100C5EC = 0;

    D_1100C7A0 = 0x43000000;
    D_1100C7A4 = 0x43000000;
    D_1100C7A8 = 0x43000000;
    D_1100C7AC = 0x43000000;
}
