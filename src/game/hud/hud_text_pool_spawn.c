/* @orig func_001D63E0 0x001D63E0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void util_mem_copy(void *dest, const void *src, u32 size);

/*
 * Node and list structures inferred from pointer manipulations
 */
struct Node {
    struct Node *next;       /* 0x00 */
    struct Node *prev;       /* 0x04 */
    u8 data[0x10 - 0x08];    /* 0x08 */
    u8 payload[0x90];        /* 0x10 */
    f32 vec[4];              /* 0xa0: 16-byte vector / pauVar3 */
    f32 diff_scaled;         /* 0xb0 */
    u32 flag;                /* 0xb4 */
};

struct ListHeader {
    u32 unk00;               /* 0x00 */
    struct Node *active;     /* 0x04 */
    struct Node *free_list;  /* 0x08 */
    u32 unk0c;               /* 0x0c */
    s32 active_count;        /* 0x10 */
    s32 free_count;          /* 0x14 */
};

struct SourceData {
    u8 pad00[0x50];          /* 0x00 */
    f32 vec_a[4];            /* 0x50 */
    f32 vec_b[4];            /* 0x60 */
    f32 val_70;              /* 0x70 */
    f32 val_74;              /* 0x74 */
    u8 pad78[0x08];          /* 0x78 */
    f32 inv_factor;          /* 0x80 */
};

/*
 * func_001D63E0:
 * Pops a node from a free circular doubly-linked list (header->free_list),
 * links it into the active list (header->active), updates counters, copies
 * 0x90 bytes of data into node payload, and computes interpolation
 * parameters and vectors using COP2/VU0 instructions.
 */
void hud_text_pool_spawn(struct ListHeader *list, const struct SourceData *src) {
    struct Node *node;
    struct Node *next;
    struct Node *prev;
    f32 inv;
    f32 v_diff;

    node = list->free_list;
    if (node == NULL) {
        return;
    }

    next = node->next;
    if (node == next) {
        list->free_list = NULL;
    } else {
        list->free_list = next;
        prev = node->prev;
        prev->next = next;
        next->prev = prev;
        node->prev = node;
        node->next = node;
    }

    list->free_count--;

    if (list->active != NULL) {
        node->next = list->active;
        node->prev = list->active->prev;
        if (list->active->prev != NULL) {
            list->active->prev->next = node;
        }
        list->active->prev = node;
    }
    list->active = node;

    list->active_count++;

    util_mem_copy(&node->payload, src, 0x90);

    node->flag = 0;

    inv = 1.0f / src->inv_factor;
    v_diff = src->val_74 - src->val_70;
    node->diff_scaled = inv * v_diff;

    /*
     * COP2 (VU0 macro) operations:
     * lqc2 vf1, 0x60(s1)
     * lqc2 vf2, 0x50(s1)
     * vsub.xyzw vf1, vf1, vf2
     * sqc2 vf1, 0xa0(s0)
     * lqc2 vf1, 0xa0(s0)
     * qmtc2 t0, vf2 (broadcast inv)
     * vmulbc.xyzw vf1, vf1, vf2[x]
     * sqc2 vf1, 0xa0(s0)
     */
    node->vec[0] = (src->vec_b[0] - src->vec_a[0]) * inv;
    node->vec[1] = (src->vec_b[1] - src->vec_a[1]) * inv;
    node->vec[2] = (src->vec_b[2] - src->vec_a[2]) * inv;
    node->vec[3] = (src->vec_b[3] - src->vec_a[3]) * inv;
}
