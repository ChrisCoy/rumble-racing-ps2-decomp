#include "ps2types.h"

struct FxBurstNode {
    struct FxBurstNode *next;
};

extern struct FxBurstNode *D_001F31B4;
extern void fx_burst_destroy(struct FxBurstNode *node);

/*
 * fx_burst_clear_all (@orig func_001A9E00)
 *
 * Destroys all active burst FX nodes and resets the list head to NULL.
 */
void fx_burst_clear_all(void)
{
    struct FxBurstNode *curr = D_001F31B4;
    while (curr != NULL) {
        struct FxBurstNode *next = curr->next;
        fx_burst_destroy(curr);
        curr = next;
    }
    D_001F31B4 = NULL;
}
