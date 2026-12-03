/* @orig func_00139590 0x00139590 */
#include "ps2types.h"

typedef struct Pair001448E0 { u8 data[0x30]; } Pair001448E0;

extern void car_destroy_noop(void);
extern void heap_free(u32 arg0);
extern void fx_obj_sweep_dead(void);
extern void car_fx_pair_mark_dead(Pair001448E0 *pair);
extern void phys_body_destroy(void *obj);
extern void skidmark_destroy(void *ptr);
extern void fx_mesh_grid_destroy(void *ptr);

typedef struct NodeWithFlags {
    u8 pad[12];
    u32 flags;
} NodeWithFlags;

typedef struct NodeWithOffset68 {
    u8 pad[104];
    u32 flags;
} NodeWithOffset68;

typedef struct CarObject {
    u8 pad_000[0x680];
    NodeWithFlags *slots_680[4];      /* 0x680 */
    u8 pad_690[0x8f4 - 0x690];
    void *slots_8f4[4];              /* 0x8f4 */
    void *item_904;                  /* 0x904 */
    NodeWithFlags *item_908;         /* 0x908 */
    NodeWithFlags *item_90c;         /* 0x90c */
    NodeWithFlags *item_910;         /* 0x910 */
    u8 pad_914[0x960 - 0x914];
    s32 pair_count;                  /* 0x960 */
    u8 pad_964[0x970 - 0x964];
    Pair001448E0 pairs[1];           /* 0x970, stride 0x30 */
    u8 pad_pairs[0x9d4 - (0x970 + 0x30)];
    NodeWithOffset68 *slots_9d4[2];  /* 0x9d4 */
    u8 pad_9dc[0x9f4 - 0x9dc];
    u32 status_flags;                /* 0x9f4 */
    u8 pad_9f8[0xa04 - 0x9f8];
    void *item_a04;                  /* 0xa04 */
    struct SubObj *sub_obj_a08;      /* 0xa08 */
} CarObject;

struct SubObj {
    u8 pad[0x158];
    u32 field_158;
};

/*
 * func_00139590 - Updates/resets state flags and sub-objects for a vehicle entity.
 */
void car_destroy(CarObject *car) {
    s32 i;
    u8 *pair_ptr;

    car_destroy_noop();

    for (i = 0; i < 4; i++) {
        if (car->slots_8f4[i] != NULL) {
            skidmark_destroy(car->slots_8f4[i]);
        }
    }

    if (car->item_a04 != NULL) {
        fx_mesh_grid_destroy(car->item_a04);
    }

    if (car->item_904 != NULL) {
        skidmark_destroy(car->item_904);
    }

    if (car->item_908 != NULL) {
        car->item_908->flags |= 0x20000000;
    }

    if (car->item_90c != NULL) {
        car->item_90c->flags |= 0x20000000;
    }

    if (car->item_910 != NULL) {
        car->item_910->flags |= 0x20000000;
    }

    for (i = 0; i < 2; i++) {
        if (car->slots_9d4[i] != NULL) {
            car->slots_9d4[i]->flags |= 0x10000000;
        }
    }

    if ((s32)car->status_flags < 0) {
        heap_free(car->sub_obj_a08->field_158);
        heap_free((u32)car->sub_obj_a08);
    }

    pair_ptr = (u8 *)car + 0x970;
    for (i = 0; i < car->pair_count; i++) {
        car_fx_pair_mark_dead((Pair001448E0 *)pair_ptr);
        pair_ptr += 0x30;
    }

    for (i = 0; i < 4; i++) {
        if (car->slots_680[i] != NULL) {
            car->slots_680[i]->flags |= 0x20000000;
        }
    }

    fx_obj_sweep_dead();
    phys_body_destroy(car);
}
