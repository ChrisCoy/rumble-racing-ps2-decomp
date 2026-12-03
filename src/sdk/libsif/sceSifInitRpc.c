/* @orig func_0010BD60 0x0010BD60 */
#include "ps2types.h"

/*
 * func_0010BD60: sceSifInitRpc
 * Initializes SIF RPC client/server structures and registers system RPC queues.
 */

extern u32 sceSifGetReg(u32); /* func_001097B0 */
extern void sceSifSetReg(u32, u32); /* func_001097A0 */
extern u32 sceSif_get_cmd_handler(s32 index); /* func_0010B630 */
extern s32 sceSifInitCmd(void); /* func_0010B678 */
extern void sceSifAddCmdHandler(u32, void *, void *); /* func_0010B980 */
extern void sceSifSendCmd(u32, void *, u32, u32, u32, u32); /* func_0010BB10 */
extern void _request_end(void *req); /* func_0010C080 */
extern void _request_bind(void *client, void *ring); /* func_0010C340 */
extern void _request_call(u8 *req); /* func_0010C530 */
extern void _request_rdata(void *req, void *ring); /* func_0010C138 */

extern s32 D_001DBF78;
extern u32 D_001F8EC0[];
extern u8 D_001F76C0[];
extern u8 D_001F7EC0[];
extern u8 D_001F86C0[];

static inline void disable_intr(void) {
    u32 status;
    do {
        __asm__ volatile(".word 0x42000039\n\t.word 0x0000040f\n\tmfc0 %0, $12" : "=r"(status));
    } while (status & 0x10000);
}

static inline void enable_intr(void) {
    __asm__ volatile(".word 0x42000038");
}

void sceSifInitRpc(void) {
    disable_intr();
    if (D_001DBF78 == 0) {
        D_001DBF78 = 1;
        enable_intr();
        sceSifInitCmd();

        disable_intr();

        D_001F8EC0[8] = 0x20;
        D_001F8EC0[0] = 1;
        D_001F8EC0[7] = (u32)&D_001F86C0 | 0x20000000;
        D_001F8EC0[1] = (u32)&D_001F76C0 | 0x20000000;
        D_001F8EC0[5] = (u32)&D_001F7EC0 | 0x20000000;
        D_001F8EC0[2] = 0x20;
        D_001F8EC0[3] = 0;
        D_001F8EC0[4] = 0;
        D_001F8EC0[6] = 0x20;
        D_001F8EC0[9] = 0;

        sceSifAddCmdHandler(0x80000008, (void *)_request_end, D_001F8EC0);
        sceSifAddCmdHandler(0x80000009, (void *)_request_bind, D_001F8EC0);
        sceSifAddCmdHandler(0x8000000A, (void *)_request_call, D_001F8EC0);
        sceSifAddCmdHandler(0x8000000C, (void *)_request_rdata, D_001F8EC0);

        enable_intr();

        if (sceSifGetReg(0x80000002) == 0) {
            u8 *pkt = D_001F76C0 + 0x40;
            *(u32 *)(pkt + 0x0C) = 1;
            sceSifSendCmd(0x80000002, pkt, 0x10, 0, 0, 0);

            while (sceSif_get_cmd_handler(0) == 0) {
            }

            sceSifSetReg(0x80000002, 1);
        }
    } else {
        enable_intr();
    }
}
