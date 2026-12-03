/* @orig func_00123BE0 0x00123BE0 */
#include "ps2types.h"

typedef struct ReadyResEntry {
    struct ReadyResEntry *next;
    u32 res_node;
} ReadyResEntry;

typedef struct PoolList PoolList;

extern ReadyResEntry *pool_pop(PoolList *pool); /* func_00121730 */

extern PoolList *D_001EFB98;       /* -0x1b58($gp): ReadyResEntry free pool */
extern ReadyResEntry *D_001EFB94;  /* -0x1b5c($gp): completed ResNode FIFO (drained by res_loader_poll) */

/**
 * res_ready_enqueue - append a completed ResNode pointer to the ready FIFO D_001EFB94.
 *
 * Allocates a list wrapper from pool D_001EFB98 via pool_pop. Called by stream_process_chunks
 * when a streamed 'SHOC' resource finishes assembly.
 * @orig func_00123BE0
 */
void res_ready_enqueue(u32 res_node) {
    ReadyResEntry *entry;
    ReadyResEntry *curr;

    entry = pool_pop(D_001EFB98);
    if (entry != NULL) {
        entry->next = NULL;
        entry->res_node = res_node;

        curr = D_001EFB94;
        if (curr == NULL) {
            D_001EFB94 = entry;
        } else {
            while (curr->next != NULL) {
                curr = curr->next;
            }
            curr->next = entry;
        }
    }
}
