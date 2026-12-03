/* @orig func_0015D6B0 0x0015D6B0 */
#include "ps2types.h"

/*
 * Struct representing items in the linked list traversed by func_0015D6B0.
 * Offsets:
 *   0x00: next pointer
 *   0x04: u16 id / type
 *   0x50: s16 state / flag (< 0 indicates a condition)
 *   0x54: struct ListItem* link / target
 *   0x64: u32 flags
 */
struct ListItem {
    struct ListItem *next;      /* 0x00 */
    u16 id;                     /* 0x04 */
    u8 pad06[0x4a];             /* 0x06 .. 0x4f */
    s16 state;                  /* 0x50 */
    u16 pad52;                  /* 0x52 */
    struct ListItem *target;    /* 0x54 */
    u8 pad58[0x0c];             /* 0x58 .. 0x63 */
    u32 flags;                  /* 0x64 */
};

/* Globals in GP relative storage */
extern struct ListItem *D_001F1B84;
extern struct ListItem *D_001F1B88;

/*
 * func_0015D6B0
 * Processes and links list elements:
 * Finds elements with negative state (< 0), searches for matching items by id
 * to attach and sets flags, then cleans up items flagged with 0x80000004.
 */
void cam_zone_link_all(void) {
    struct ListItem *curr;
    struct ListItem *target;
    struct ListItem *match;
    struct ListItem *prev;

    while (1) {
        target = NULL;
        for (curr = D_001F1B84; curr != NULL; curr = curr->next) {
            if (curr->state >= 0) {
                target = curr;
                break;
            }
        }

        if (target == NULL) {
            break;
        }

        for (match = D_001F1B84; match != NULL; match = match->next) {
            if (target->state == (s16)match->id) {
                if (target->target == NULL) {
                    target->target = match;
                    match->flags |= 0x80000000;
                    break;
                }
            }
        }

        target->state = -1;
    }

    prev = NULL;
    curr = D_001F1B84;
    while (curr != NULL) {
        struct ListItem *next = curr->next;

        if (curr->flags & 0x80000004) {
            if (curr->flags & 4) {
                D_001F1B88 = curr;
            }

            if (curr == D_001F1B84) {
                D_001F1B84 = next;
            } else {
                prev->next = next;
            }

            curr->next = NULL;
        } else {
            prev = curr;
        }

        curr = next;
    }
}
