/* @orig func_0016A0E0 0x0016A0E0 */
#include "ps2types.h"

// Forward declaration of the target function
void RR_HandleO3d(void *param_1);

// Callee prototypes
extern void res_list_append(void *node);
extern void tex_slot_set_base(s32 index, u32 value);
extern void heap_free(void *param_1);
extern s32 o3d_parse_chunks(u32 a0, u32 a1, u32 a2);
extern s32 frontend_preview_begin_o3d(void);
extern void frontend_preview_on_o3d_loaded(void *param_1, u32 value);
extern void gfx_set_o3d_hook(s32 arg);
extern void team_marker_bind_o3d(s32 arg);

// External addresses/symbols resolved at link time
extern u8 D_001F21BE;
extern u8 D_001ECC30;
extern s32 D_001F215C;
extern u8 D_001F2160[];
extern u8 D_001F2170[];
extern u8 *D_001EDAA0;
extern u8 D_001EAC89[];
extern u8 D_001EAC10[];
extern void o3d_release(void);

typedef struct O3dObject {
    s32 id;             // 0x00
    s32 prevId;         // 0x04
    void (*handler)(void); // 0x08
    u8 pad[0x14];       // 0x0C - 0x1F
    s32 type;           // 0x20
    s32 param;          // 0x24
} O3dObject;

typedef struct ContextData {
    u8 pad[0x60];
    s32 stateIndex;     // 0x60
} ContextData;

typedef struct QuadTransform {
    u32 data[4];
} QuadTransform;

/**
 * RR_HandleO3d (0x0016A0E0)
 * Handles O3D object logic, state dispatching, and list linkage.
 */
void RR_HandleO3d(void *param_1) {
    O3dObject *obj = (O3dObject *)param_1;

    if ((u32)obj->type >= 10000U) {
        if (D_001F21BE != 0) {
            if (D_001ECC30 != 0 || frontend_preview_begin_o3d() < 0) {
                heap_free(obj);
                return;
            }
            obj->prevId = obj->id;
            obj->id = o3d_parse_chunks(obj->id, obj->param, obj->type);
            obj->handler = o3d_release;
            frontend_preview_on_o3d_loaded(obj, obj->type);
            return;
        }

        u8 index = D_001F2160[D_001F215C];
        obj->type = (s32)index + 10000;
        tex_slot_set_base(2, index);

        u8 *info = &D_001F2170[index * 8];
        s8 state = (s8)info[1];

        if (state != -1) {
            gfx_set_o3d_hook(1);
            ContextData *ctx = (ContextData *)D_001EDAA0;
            ctx->stateIndex = state;

            u8 subIdx = info[2];
            u8 tableIdx = D_001EAC89[subIdx * 28];
            QuadTransform *src = (QuadTransform *)&D_001EAC10[tableIdx * 16];
            QuadTransform *dst = (QuadTransform *)((u8 *)ctx + ctx->stateIndex * 0x30 + 0x20);

            *dst = *src;
        }
    }

    s32 newId = o3d_parse_chunks(obj->id, obj->param, obj->type);
    obj->prevId = obj->id;
    obj->id = newId;
    obj->handler = o3d_release;

    res_list_append(obj);

    if (obj->type == 6001) {
        team_marker_bind_o3d(newId);
    }

    gfx_set_o3d_hook(0);
}
