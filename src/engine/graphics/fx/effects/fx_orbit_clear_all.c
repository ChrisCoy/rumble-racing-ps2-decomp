/* @orig func_001CDCB0 0x001CDCB0 */
#include "ps2types.h"

typedef struct FxOrbitNode {
    struct FxOrbitNode *next;
} FxOrbitNode;

extern FxOrbitNode *D_001F5610;
extern void fx_orbit_destroy(FxOrbitNode *node);

/* Destroys all orbiting-FX groups in the global list and clears the head pointer. */
void fx_orbit_clear_all(void) {
    FxOrbitNode *curr = D_001F5610;
    if (curr != NULL) {
        do {
            FxOrbitNode *next = curr->next;
            fx_orbit_destroy(curr);
            curr = next;
        } while (curr != NULL);
    }
    D_001F5610 = NULL;
}
