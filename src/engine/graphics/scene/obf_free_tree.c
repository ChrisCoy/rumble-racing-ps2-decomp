/* @orig func_0012C930 0x0012C930 */
#include "ps2types.h"
#include "engine/graphics/obf.h"

extern void heap_free(void *ptr); /* func_00121230 */

/**
 * obf_free_tree - free a tree built by obf_load_tree: the extra block (+8) when there is one, then the tree itself.
 * Called by func_00169FC0 for every 'Obf ' chunk of a buffer.
 * @orig func_0012C930
 */
void obf_free_tree(ObfTree *tree)
{
    void *extra = tree->extra;
    if (extra != NULL) {
        heap_free(extra);
    }
    heap_free(tree);
}
