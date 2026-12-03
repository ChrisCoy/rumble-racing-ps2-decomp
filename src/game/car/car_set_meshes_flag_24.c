/* @orig func_00139740 0x00139740 */
#include "ps2types.h"

struct SubItem {
    u8 pad[0xc];
    u32 flags;
};

struct Entry {
    struct SubItem *itemA; // +0x970
    struct SubItem *itemB; // +0x974
    u8 pad[0x28];          // sizeof(Entry) = 0x30
};

struct Container {
    u8 pad_000[0x908];
    struct SubItem *subItem908; // +0x908
    struct SubItem *subItem90C; // +0x90C
    struct SubItem *subItem910; // +0x910
    u8 pad_914[0x4c];
    s32 count;                  // +0x960
    u8 pad_964[0xc];
    struct Entry entries[1];    // +0x970
};

/*
 * Sets or clears bit 0x01000000 (1 << 24) in the flags field (+0xC)
 * of subItem90C, subItem908, subItem910, and each pair of items in the entries array.
 */
void car_set_meshes_flag_24(struct Container *container, s32 enable) {
    s32 i;
    struct Entry *entry;

    if (enable != 0) {
        if (container->subItem90C != NULL) {
            container->subItem90C->flags |= 0x01000000;
        }
        if (container->subItem908 != NULL) {
            container->subItem908->flags |= 0x01000000;
        }
        if (container->subItem910 != NULL) {
            container->subItem910->flags |= 0x01000000;
        }

        entry = &container->entries[0];
        for (i = 0; i < container->count; i++, entry++) {
            if (entry->itemA != NULL) {
                entry->itemA->flags |= 0x01000000;
            }
            if (entry->itemB != NULL) {
                entry->itemB->flags |= 0x01000000;
            }
        }
    } else {
        if (container->subItem90C != NULL) {
            container->subItem90C->flags &= ~0x01000000;
        }
        if (container->subItem908 != NULL) {
            container->subItem908->flags &= ~0x01000000;
        }
        if (container->subItem910 != NULL) {
            container->subItem910->flags &= ~0x01000000;
        }

        entry = &container->entries[0];
        for (i = 0; i < container->count; i++, entry++) {
            if (entry->itemA != NULL) {
                entry->itemA->flags &= ~0x01000000;
            }
            if (entry->itemB != NULL) {
                entry->itemB->flags &= ~0x01000000;
            }
        }
    }
}
