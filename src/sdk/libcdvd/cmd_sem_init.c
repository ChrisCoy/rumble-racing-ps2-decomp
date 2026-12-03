/* @orig func_0010FC58 0x0010FC58 */
#include "ps2types.h"

/*
 * Struct representing SemaParam for PS2 kernel CreateSema.
 * The stack frame in the original Metrowerks binary is 0x50 bytes.
 * The semaphore structure is passed at offset 0 of $sp:
 *   +0x00: u32 current_count
 *   +0x04: s32 max_count
 *   +0x08: s32 init_count
 *   +0x0c: s32 wait_threads
 *   +0x10: u32 attr
 *   +0x14: u32 option
 */
struct SemaParam {
    s32 count;
    s32 max_count;
    s32 init_count;
    s32 wait_threads;
    u32 attr;
    u32 option;
};

/* Global semaphore IDs and state flags:
 * 0x001DBFF8 = 0x001E0000 - 0x4008
 * 0x001DBFFC = 0x001E0000 - 0x4004
 * 0x001DC000 = 0x001E0000 - 0x4000
 * 0x001DC004 = 0x001E0000 - 0x3FFC
 */
extern s32 D_001DBFF8;
extern s32 D_001DBFFC;
extern s32 D_001DC000;
extern s32 D_001DC004;

/* Callees */
extern s32 CreateSema(struct SemaParam *param);

/*
 * cmd_sem_init:
 * Initializes command semaphores if either semaphore ID is uninitialized (-1).
 */
void cmd_sem_init(void) {
    /* One local at sp+0 so the GCC frame is 0x40 + saved $ra = 0x50 like the original: the fields left unset
     * (count, wait_threads, attr) then hold the same stale stack words as in the original. */
    u8 area[0x40] __attribute__((aligned(8)));
    struct SemaParam *semp = (struct SemaParam *)area;
#define sem (*semp)

    if (D_001DBFF8 == -1 || D_001DBFFC == -1) {
        sem.option = 0;
        sem.max_count = 1;
        sem.init_count = 1;

        D_001DBFF8 = CreateSema(&sem);
        D_001DBFFC = CreateSema(&sem);

        sem.init_count = 0;
        D_001DC000 = CreateSema(&sem);
        D_001DC004 = 0;
    }
#undef sem
}
