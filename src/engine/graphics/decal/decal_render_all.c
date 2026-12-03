/* @orig func_001CF7D0 0x001CF7D0 */
#include "ps2types.h"

/* Forward declarations */
void decal_render_all(void *param_1, u32 param_2);
extern void gs_ot_add_ref(void *node, s32 val);
extern void gs_ot_add_copy(void *node, s32 val);
extern void decal_render_setup(u32 param);
extern void decal_render_flush(void);

extern u8 *D_001EDB2C;

struct Entry {
    u32 unk0;
    u8 flags;
    u8 pad[3];
};

struct Manager {
    u8 pad[0x80c];
    s32 count;
};

struct Node {
    u8 pad_0[0x1320];
    struct Node *next;          /* 0x1320: lw $s2, 0x1320($s2) */
    u8 pad_1324[4];
    s32 value;                  /* 0x1328: lw $v0, 0x1328($s2) */
};

struct OuterNode {
    u8 pad_0[0x23fa0];
    struct OuterNode *next;     /* 0x23FA0 */
    u8 pad_23fa4[4];
    struct Node *node;          /* 0x23FA8: lui $at,2; lw $a0, 0x3fa8($at) */
};
_Static_assert(__builtin_offsetof(struct Node, value) == 0x1328, "value");
_Static_assert(__builtin_offsetof(struct OuterNode, node) == 0x23FA8, "node");

struct GlobalData {
    struct Node *lists[1];
};

struct GlobalContext {
    u8 pad_0[0x3ec];
    struct OuterNode *outer_head;
};

/*
 * Iterates through active list elements, calling func_0012C290 and func_0012C340
 * on nodes that have non-zero values with offset + 6.
 */
void decal_render_all(void *param_1, u32 param_2)
{
    s32 i;
    struct Entry *entry;
    struct Node **pHead;
    struct Node *node;
    struct OuterNode *outer;
    struct GlobalContext *ctx;

    decal_render_setup(param_2);

    entry = (struct Entry *)param_1;
    for (i = 0; i < *(s32 *)((u8 *)param_1 + 0x80c); i++) {
        if (entry->flags & 1) {
            pHead = (struct Node **)((u8 *)D_001EDB2C + i * 4);
            node = *pHead;
            if (node != NULL) {
                do {
                    if (node->value != 0) {
                        gs_ot_add_ref(node, node->value + 6);
                    }
                    node = node->next;
                } while (node != *pHead);
            }
        }
        entry++;
    }

    ctx = (struct GlobalContext *)D_001EDB2C;
    outer = ctx->outer_head;
    if (outer != NULL) {
        do {
            struct Node *target = outer->node;
            if (target->value != 0) {
                gs_ot_add_copy(target, target->value + 6);
            }
            outer = outer->next;
        } while (outer != ctx->outer_head);
    }

    decal_render_flush();
}
