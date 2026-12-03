/* @orig func_0010C7F0 0x0010C7F0 */
#include "ps2types.h"

/*
 * PS2 SIF RPC data structures
 */
typedef struct sceSifRpcData {
    void *paddr;
    u32 pid;
    s32 tid;
    u32 mode;
} sceSifRpcData;

typedef struct sceSifRpcServerData {
    s32 func_id;
    void *(*func)(s32, void *, s32);
    void *buff;
    s32 size;
    void *(*func2)(s32, void *, s32);
    void *buff2;
    s32 size2;
    struct sceSifRpcServerData *next;
    struct sceSifRpcQueueData *link;
} sceSifRpcServerData;

typedef struct sceSifRpcQueueData {
    u32 key;
    s32 active;
    sceSifRpcServerData *link;
    sceSifRpcServerData *tail;
    struct sceSifRpcQueueData *next;
    s32 thread_id;
} sceSifRpcQueueData;

/*
 * Original PS2 SDK structure for SIF queue data:
 * struct t_sceSifQueueData {
 *     int key;
 *     int active;
 *     struct t_sceSifServeData *link;
 *     struct t_sceSifServeData *tail;
 *     struct t_sceSifQueueData *next;
 * };
 */

struct sceSifRpcQueue {
    s32 thread_id;
    s32 active;
    void *link;
    void *tail;
    void *reserved;
    struct sceSifRpcQueue *next;
};

/*
 * Target global context struct at 0x001f8ec0 (0x00200000 - 0x7140)
 * 0x28($v0) is offset 0x28 in this global structure, representing the head of the queue list.
 */
struct SifRpcGlobal {
    u8 pad[0x28];
    struct sceSifRpcQueue *queue_head;
};

extern struct SifRpcGlobal D_001F8EC0;

/*
 * sceSifSetRpcQueue (0x0010C7F0)
 *
 * Initializes a SIF RPC queue structure with the specified thread ID,
 * clears its internal fields, and appends it to the global SIF queue linked list
 * inside a critical section (DI/EI / EE COP0 status interlock).
 *
 * Instructions at 0x0010C7F8 (.byte 0x39, 0x00, 0x00, 0x42) and 0x0010C87C (.byte 0x38, 0x00, 0x00, 0x42)
 * are '.word 0x42000039' (Disable Interrupts) and '.word 0x42000038' (Enable Interrupts) R5900 COP0 instructions.
 */
void sceSifSetRpcQueue(struct sceSifRpcQueue *queue, s32 thread_id) {
    /* Disable interrupts (.word 0x42000039) with hardware interlock */
    __asm__ volatile (
        "1:\n\t"
        ".word 0x0000040f\n\t"
        ".word 0x42000039\n\t" /* .word 0x42000039 */
        ".word 0x0000000f\n\t"
        "mfc0 $v0, $12\n\t"
        "and  $v0, $v0, %0\n\t"
        "nop\n\t"
        "bnez $v0, 1b\n\t"
        "nop\n\t"
        :
        : "r" (1)
        : "v0"
    );

    queue->thread_id = thread_id;
    queue->active = 0;
    queue->link = (void *)0;
    queue->tail = (void *)0;
    queue->reserved = (void *)0;
    queue->next = (struct sceSifRpcQueue *)0;

    if (D_001F8EC0.queue_head == (struct sceSifRpcQueue *)0) {
        D_001F8EC0.queue_head = queue;
    } else {
        struct sceSifRpcQueue *curr = D_001F8EC0.queue_head;
        while (curr->next != (struct sceSifRpcQueue *)0) {
            curr = curr->next;
        }
        curr->next = queue;
    }

    /* Enable interrupts (.word 0x42000038) */
    __asm__ volatile (
        ".word 0x42000038\n\t" /* .word 0x42000038 */
    );
}
