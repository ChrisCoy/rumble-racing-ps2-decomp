/* @orig func_001C5BF0 0x001C5BF0 */
#include "ps2types.h"

/* Forward declarations */
void frontend_showroom_set_slot(s32 index, s32 mode);
extern u8 frontend_find_car_by_model_id(u32 q); /* func_001C5BB0 */
extern void *car_spawn_preview(u32 param_1, u128 *param_2, u32 param_3, u8 *param_4, u32 param_5); /* func_0017EBD0 */
extern void fx_obj_sweep_dead(void); /* func_00134270 */
extern s32 tex_bank_get(s32 param); /* func_00164530 */
extern void tex_slot_free(s32 param); /* func_001644A0 */
extern void heap_free(void *obj); /* func_00121230 */

typedef struct SlotData {
    void *obj738;
    void *obj73c;
    u8 pad[12];
} SlotData;

typedef struct PlayerState {
    u8 pad_0[0x738];
    SlotData slots[1];
} PlayerState;

typedef struct TableEntry {
    u8 byte0;
    u8 byte1;
    u8 pad[6];
} TableEntry;

extern PlayerState *D_001F28FC;
extern TableEntry D_00000A82[];
extern u8 D_000034AC;
extern u8 D_00003500[];   /* gp+0x3500 */

/*
 * func_001C5BF0:
 * Manages player slot allocation and state initialization/cleanup based on mode (0: init/create, 1: destroy/cleanup, 2: partial cleanup).
 */
void frontend_showroom_set_slot(s32 index, s32 mode) {
    if (mode == 0) {
        SlotData *slot = (SlotData *)((u8 *)D_001F28FC + index * 0x14 + 0x738);
        u32 *obj738 = (u32 *)slot->obj738;
        u32 val = obj738[8] - 10000;
        u32 div = val / 3;
        u32 rem = val - div * 3;
        f32 vec[4] __attribute__((aligned(16))) = { 0.0f, 0.0f, 0.0f, 1.0f }; /* sqc2 vf0 */

        u8 b0 = frontend_find_car_by_model_id(div);
        D_00000A82[index].byte0 = b0;
        D_00000A82[index].byte1 = (u8)rem;

        slot->obj73c = car_spawn_preview(0, (u128 *)vec, (u16)(index + 10000), (u8 *)obj738[0], (u32)D_00003500);

        u8 *obj73c = (u8 *)slot->obj73c;
        *(u32 *)(obj73c + 0x19c) &= ~1;

        u8 *subObj14 = *(u8 **)(obj73c + 0x14);
        *(u32 *)(*(u8 **)subObj14 + 0x78) |= 1;

        u8 *subObj0c = *(u8 **)(obj73c + 0x0c);
        if (D_000034AC != 0) {
            *(f32 *)(subObj0c + 0xd4) = 0.40625f; /* 0x3ed00000 */
            D_000034AC--;
        } else {
            *(f32 *)(subObj0c + 0xd4) = 0.15625f; /* 0x3e200000 */
        }
    } else if (mode == 1 || mode == 2) {
        SlotData *slot = (SlotData *)((u8 *)D_001F28FC + index * 0x14 + 0x738);
        void *obj73c = slot->obj73c;

        if (obj73c != NULL) {
            void (*cleanup_func)(void *) = *(void (**)(void *))((u8 *)obj73c + 4);
            cleanup_func(obj73c);
            slot->obj73c = NULL;
            fx_obj_sweep_dead();
        }

        if (mode == 1) {
            if (tex_bank_get(index + 2) != 0) {
                tex_slot_free(index + 2);
            }
        }

        void *obj738 = slot->obj738;
        if (obj738 != NULL) {
            void (*cleanup_func2)(void *) = *(void (**)(void *))((u8 *)obj738 + 8);
            cleanup_func2(obj738);
            heap_free(slot->obj738);
            slot->obj738 = NULL;
        }
    }
}
