/* @orig func_001A86E0 0x001A86E0 */
#include "ps2types.h"

// Forward declarations of callees
struct State0012FFE0;
extern void fx_emitter_desc_init_simple(struct State0012FFE0 *state);
extern s32 fptoui(f32 val);
extern void *heap_alloc(u32 size, s32 param2, u32 align);
extern void heap_free(void *ptr);
extern s32 fx_obj_spawn(void *state);
extern f32 track_query_ground(u16 **pLastPoly, f32 *pos, f32 *outNormal);

struct InputData {
    u32 flags;              // 0x00
    struct InnerObj *inner; // 0x04
    u16 field_08;           // 0x08
    u8 field_0A;            // 0x0A
    u8 pad_0B;              // 0x0B
    u32 pad_0C;             // 0x0C
    f32 pos[4];             // 0x10 (read as a qword)
    f32 field_20;           // 0x20
    u32 field_24;           // 0x24
    f32 field_28;           // 0x28
    f32 field_2C;           // 0x2C
    f32 field_30;           // 0x30
    f32 field_34;           // 0x34
    f32 field_38;           // 0x38
    f32 field_3C;           // 0x3C
    f32 color_r;            // 0x40
    f32 color_g;            // 0x44
    f32 color_b;            // 0x48
    f32 field_4C;           // 0x4C
};

struct InnerObj {
    u8 pad[0x0C];
    struct InnerSub *sub;   // 0x0C
};

struct InnerSub {
    u8 pad[0x60];
    f32 vec[4];             // 0x60, 0x64, 0x68, 0x6C
    u8 pad2[0x60];
    f32 pos_offset[4];      // 0xD0
};

struct VertexElem {
    u8 b[4];                // 0x00: 0, 0, 1, 0
    u8 color[4];            // 0x04: r, g, b | 1, 0xFF
    u8 extra[4];            // 0x08: 0, 0, 1, 0
};

struct TargetObj {
    s32 state;              // 0x00
    u32 flags;              // 0x04
    u32 pad_08[2];          // 0x08
    f32 matrix[4][4];       // 0x10 - 0x4C (identity-like / transform)
    f32 field_50[4];        // 0x50 - 0x5C
    f32 field_60;           // 0x60
    f32 field_64;           // 0x64
    f32 field_68;           // 0x68
    f32 field_6C;           // 0x6C
    f32 field_70;           // 0x70
    f32 pad_74;             // 0x74
    f32 field_78;           // 0x78
    f32 pad_7C;             // 0x7C
    s32 color_r_int;        // 0x80
    s32 color_g_int;        // 0x84
    s32 color_b_int;        // 0x88
    f32 pad_8C;             // 0x8C
    f32 field_90;           // 0x90
    f32 field_94;           // 0x94
    f32 field_98;           // 0x98
    void *buf_7b0;          // 0x9C
    struct VertexElem *vertex_buf; // 0xA0
    s32 field_A4;           // 0xA4
    f32 history_a[40];      // 0xA8 - 0x144
    s32 history_b[40];      // 0x148 - 0x1E4
    s32 field_1E8;          // 0x1E8
    s32 field_1EC;          // 0x1EC
    f32 field_1F0;          // 0x1F0
    f32 field_1F4;          // 0x1F4
    u16 field_1F8;          // 0x1F8
    u8 field_1FA;           // 0x1FA
    u8 pad_1FB;             // 0x1FB
    u32 field_1FC;          // 0x1FC
    f32 field_200;          // 0x200
    u8 pad_204[0x0C];       // 0x204 - 0x20F (total size 0x210)
};

/*
 * func_001A86E0:
 * Allocates and initializes an effect/particle or camera/trail tracking object (size 0x210)
 * along with two subsidiary buffers (size 0x7b0 and 0x1ec), setting up geometry, colors,
 * transformations, and initial ground/terrain clearance if applicable.
 */
struct TargetObj *fx_burst_spawn_ground_ring(struct InputData *in) {
    struct TargetObj *obj;
    s32 i;
    u8 r_byte, g_byte, b_byte;
    u8 stack_bytes[4];
    u8 *state_buffer;   /* = $sp+64, see below */
    f32 *stack_pos;

    obj = (struct TargetObj *)heap_alloc(0x210, 2, 0x40);
    if (obj == NULL) {
        return NULL;
    }

    obj->buf_7b0 = heap_alloc(0x7B0, 2, 0x40);
    if (obj->buf_7b0 == NULL) {
        heap_free(obj);
        return NULL;
    }

    obj->vertex_buf = (struct VertexElem *)heap_alloc(0x1EC, 2, 0x40);
    if (obj->vertex_buf == NULL) {
        heap_free(obj->buf_7b0);
        heap_free(obj);
        return NULL;
    }

    obj->flags = in->flags;
    obj->field_1FA = in->field_0A;
    obj->field_1F8 = in->field_08;

    if (in->inner != NULL) {
        struct InnerSub *sub = in->inner->sub;
        obj->field_50[0] = sub->vec[0];
        obj->field_50[1] = sub->vec[1];
        obj->field_50[2] = sub->vec[2];
        obj->field_50[3] = sub->vec[3];
    } else {
        obj->field_50[0] = 0.0f;   /* sq zero */
        obj->field_50[1] = 0.0f;
        obj->field_50[2] = 0.0f;
        obj->field_50[3] = 0.0f;
    }

    obj->field_200 = in->field_20;
    obj->field_60 = in->field_28;
    obj->field_64 = in->field_2C;
    obj->field_68 = in->field_30;
    obj->field_6C = in->field_34;
    obj->field_70 = in->field_38;
    obj->field_98 = in->field_3C;

    obj->color_r_int = fptoui(in->color_r * 255.0f);
    obj->color_g_int = fptoui(in->color_g * 255.0f);
    obj->color_b_int = fptoui(in->color_b * 255.0f);

    obj->field_90 = in->field_4C;
    obj->field_A4 = 0;
    obj->field_1FC = in->field_24;

    obj->field_78 = (obj->field_68 * 0.5f) / obj->field_60;
    obj->field_94 = -(obj->field_90 * obj->field_68) / (obj->field_98 - obj->field_64);

    // Initialize 4x4 matrix at 0x10
    obj->matrix[0][0] = 1.0f;
    obj->matrix[0][1] = 0.0f;
    obj->matrix[0][2] = 0.0f;
    obj->matrix[0][3] = 0.0f;

    obj->matrix[1][0] = 0.0f;
    obj->matrix[1][1] = 1.0f;
    obj->matrix[1][2] = 0.0f;
    obj->matrix[1][3] = 0.0f;

    obj->matrix[2][0] = 0.0f;
    obj->matrix[2][1] = 0.0f;
    obj->matrix[2][2] = 1.0f;
    obj->matrix[2][3] = 0.0f;

    if (in->inner != NULL) {
        struct InnerSub *sub = in->inner->sub;
        obj->matrix[3][0] = in->pos[0] + sub->pos_offset[0];
        obj->matrix[3][1] = in->pos[1] + sub->pos_offset[1];
        obj->matrix[3][2] = in->pos[2] + sub->pos_offset[2];
        obj->matrix[3][3] = 1.0f;
    } else {
        obj->matrix[3][0] = in->pos[0];
        obj->matrix[3][1] = in->pos[1];
        obj->matrix[3][2] = in->pos[2];
        obj->matrix[3][3] = in->pos[3];
    }

    stack_bytes[3] = 0;
    stack_bytes[1] = 0;
    stack_bytes[0] = 0;
    stack_bytes[2] = 1;

    r_byte = (u8)(s32)(in->color_r * 255.0f);
    g_byte = (u8)(s32)(in->color_g * 255.0f);
    b_byte = ((u8)(s32)(in->color_b * 255.0f)) | 1;

    for (i = 0; i < 41; i++) {
        obj->vertex_buf[i].b[0] = stack_bytes[0];
        obj->vertex_buf[i].b[1] = stack_bytes[1];
        obj->vertex_buf[i].b[2] = stack_bytes[2];
        obj->vertex_buf[i].b[3] = stack_bytes[3];

        obj->vertex_buf[i].color[0] = r_byte;
        obj->vertex_buf[i].color[1] = g_byte;
        obj->vertex_buf[i].color[2] = b_byte;
        obj->vertex_buf[i].color[3] = 0xFF;

        obj->vertex_buf[i].extra[0] = stack_bytes[0];
        obj->vertex_buf[i].extra[1] = stack_bytes[1];
        obj->vertex_buf[i].extra[2] = stack_bytes[2];
        obj->vertex_buf[i].extra[3] = stack_bytes[3];
    }

    if (obj->flags & 2) {
        f32 clearance = track_query_ground((u16 **)&obj->field_A4, (f32 *)&obj->matrix[3][0], NULL); /* $a1 = obj+0x40, $a2 = 0 */
        if ((obj->matrix[3][1] - clearance <= 0.375f) || (obj->flags & 8)) {
            if (obj->field_A4 != 0) {
                obj->matrix[3][1] = clearance;
            }
            for (i = 0; i < 40; i++) {
                obj->history_a[i] = obj->matrix[3][1];
                obj->history_b[i] = 0;
            }
        } else {
            obj->flags &= ~2;
        }
    }

    if (obj->flags & 4) {
        /* The original's state struct is its own stack at sp+64..sp+336 (0x60 bytes + the position at sp+160,
           and 00134230 uses more); 0012FFE0 initialises only part of it, so the rest is stale stack. This C
           frame is <= 64 bytes and frame_parity grows it to the original 336 at the top, so $sp+64.. is
           untouched padding holding exactly the original's stale data: use it in place. */
        { u8 *sb_ = (u8 *)__builtin_stack_address(); __asm__ volatile("" : "+r"(sb_)); state_buffer = (__typeof__(state_buffer))(sb_ + 64); }   /* opaque $sp + 64 */
        stack_pos = (f32 *)(state_buffer + 0x60);
        fx_emitter_desc_init_simple((struct State0012FFE0 *)state_buffer);
        stack_pos[0] = in->pos[0];
        stack_pos[1] = in->pos[1];
        stack_pos[2] = in->pos[2];
        stack_pos[3] = in->pos[3];
        obj->field_1E8 = fx_obj_spawn(state_buffer);
        obj->field_1F4 = 0.5f;
        obj->field_1EC = 0;
        obj->field_1F0 = obj->field_1F4 / obj->field_68;
    } else {
        obj->field_1E8 = 0;
    }

    obj->state = 0;
    return obj;
}
