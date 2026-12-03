/* @orig func_0010C2F0 0x0010C2F0 */
#include "ps2types.h"

struct SvData {
    s32 id;
    u8 pad04[0x34];
    struct SvData *next;
};

struct SvListNode {
    u8 pad00[0x08];
    struct SvData *sv;
    u8 pad0C[0x08];
    struct SvListNode *next;
};

struct SvContainer {
    u8 pad00[0x28];
    struct SvListNode *nodes;
};

/* Search nested save-data lists for an entry matching key. */
struct SvData *_search_svdata(s32 key, struct SvContainer *container) {
    struct SvListNode *node = container->nodes;

    if (node != 0) {
        do {
            struct SvData *sv = node->sv;
            if (sv != 0) {
                do {
                    if (sv->id == key) {
                        return sv;
                    }
                    sv = sv->next;
                } while (sv != 0);
            }
            node = node->next;
        } while (node != 0);
    }
    return 0;
}
