/* @orig func_001CE6E0 0x001CE6E0 */
#include "ps2types.h"

typedef struct QuadNode {
    u16 v[4];       /* 0x00 */
    u8 pad[3];      /* 0x08 */
    u8 type;        /* 0x0B */
    u16 pad2;       /* 0x0C */
    u16 flags;      /* 0x0E */
} QuadNode;

typedef struct QuadList {
    u8 count;
    u8 pad;
    u16 indices[];
} QuadList;

typedef struct WorkContext {
    QuadList *lists[80];    /* 0x000 */
    f32 vf4[4];             /* 0x140 */
    f32 vf5[4];             /* 0x150 */
    f32 vf6[4];             /* 0x160 (vf6[1] at 0x164 is inv_scale) */
    u8 *output_buffer;      /* 0x170 */
    s32 count;              /* 0x174 */
} WorkContext;

_Static_assert(__builtin_offsetof(WorkContext, vf4) == 0x140, "vf4");
_Static_assert(__builtin_offsetof(WorkContext, output_buffer) == 0x170, "output_buffer");
_Static_assert(__builtin_offsetof(WorkContext, count) == 0x174, "count");

typedef struct Vertex {
    f32 x, y, z, w;
} Vertex;

typedef struct ObjContext {
    u8 pad0[0x2590];
    f32 center[4];          /* 0x2590 */
    f32 radius;             /* 0x25A0 */
    u32 result_a4;          /* 0x25A4 */
    u32 result_a3;          /* 0x25A8 */
    u8 pad25AC[0x25D4 - 0x25AC];
    f32 scale;              /* 0x25D4 */
} ObjContext;

extern s32 track_grid_query_cells(WorkContext *ctx, f32 scale, s32 max_lists, f32 *pos); /* func_001624A0 */
extern s32 shadow_cull_sphere(f32 radius, void *param_2, Vertex *eye_pos, f32 *center, u32 *out_a3, u32 *out_t0); /* func_001B5F40 */

typedef struct {
    f32 vf9[4];
    f32 vf10[4];
    f32 vf11[4];
    f32 vf12[4];
    /* Preserve incoming stale .y/.w lanes of $vf24..$vf27 written out by sqc2; all math & vclipw is pure C. */
    f32 uv_stale[4][4] __attribute__((aligned(16)));
} CullState_1CE6E0;

static inline void vu0_cull_init(CullState_1CE6E0 *st, const WorkContext *ctx, const Vertex *eye_pos) {
    s32 k;
    const f32 *eye = (const f32 *)eye_pos;
    __asm__ volatile(
        "sqc2 $vf24, 0x00(%0)\n\t"
        "sqc2 $vf25, 0x10(%0)\n\t"
        "sqc2 $vf26, 0x20(%0)\n\t"
        "sqc2 $vf27, 0x30(%0)\n\t"
        : : "r"(st->uv_stale) : "memory");
    for (k = 0; k < 4; k++) {
        st->vf9[k]  = ctx->vf4[k];
        st->vf10[k] = ctx->vf5[k];
        st->vf11[k] = ctx->vf6[k];
        st->vf12[k] = eye[k];
    }
}

static inline s32 vu0_cull_and_emit_quad(CullState_1CE6E0 *st, const QuadNode *node, const Vertex *vertices, u8 *out) {
    f32 vpos[4][4];
    f32 uv[4][4];
    u32 clip = 0;
    s32 k, lane;
    union { f32 f; u32 u; } uw;
    s32 w_int;

    uw.f = st->vf11[3];
    w_int = (s32)((uw.u & 0x7F800000U) ? (uw.u & 0x7FFFFFFFU) : 0x007FFFFFU);
    for (k = 0; k < 4; k++) {
        const f32 *vp = (const f32 *)&vertices[node->v[k]];
        f32 ux, uz, cx, cz;
        union { f32 f; u32 u; } bx, bz;
        u32 fl = 0;
        for (lane = 0; lane < 4; lane++) vpos[k][lane] = vp[lane];
        ux = st->vf11[0] + (st->vf12[0] - vp[0]) * st->vf11[1];
        uz = st->vf11[2] + (st->vf12[2] - vp[2]) * st->vf11[1];
        uv[k][0] = ux; uv[k][1] = st->uv_stale[k][1]; uv[k][2] = uz; uv[k][3] = st->uv_stale[k][3];
        cx = ux - st->vf11[3];
        cz = uz - st->vf11[3];
        bx.f = cx; bz.f = cz;
        if ((s32)bx.u > w_int) fl |= 1U;
        if ((s32)(bx.u ^ 0x80000000U) > w_int) fl |= 2U;
        if ((s32)bz.u > w_int) fl |= 16U;
        if ((s32)(bz.u ^ 0x80000000U) > w_int) fl |= 32U;
        clip = ((clip << 6) | fl) & 0xFFFFFFU;
    }

    if ((clip & 0x820820U) == 0x820820U) return 0;
    if ((clip & 0x410410U) == 0x410410U) return 0;
    if ((clip & 0x082082U) == 0x082082U) return 0;
    if ((clip & 0x041041U) == 0x041041U) return 0;

    for (k = 0; k < 4; k++) {
        f32 *d_pos = (f32 *)(out + k * 0x10);
        f32 *d_uv  = (f32 *)(out + 0x40 + k * 0x10);
        for (lane = 0; lane < 4; lane++) {
            f32 v = vpos[k][lane];
            if (v < st->vf9[lane]) st->vf9[lane] = v;
            if (v > st->vf10[lane]) st->vf10[lane] = v;
            d_pos[lane] = v;
            d_uv[lane] = uv[k][lane];
        }
    }
    *(s32 *)(out + 0x4C) = (s32)node->v[3] - (s32)node->v[2];
    *(u32 *)(out + 0x5C) = clip;
    return 1;
}

static inline void vu0_read_bounds(const CullState_1CE6E0 *st, f32 *min_box, f32 *max_box) {
    s32 k;
    for (k = 0; k < 4; k++) {
        min_box[k] = st->vf9[k];
        max_box[k] = st->vf10[k];
    }
}

s32 shadow_collect_terrain_quads(ObjContext *obj, void *param_2, Vertex *eye_pos) {
    WorkContext *ctx = (WorkContext *)GP32(-0x3BF0);
    QuadNode *nodes;
    Vertex *vertices;
    u8 *out;
    s32 num_lists;
    s32 i;
    f32 min_box[4] __attribute__((aligned(16)));
    f32 max_box[4] __attribute__((aligned(16)));
    f32 diff_box[3];
    CullState_1CE6E0 cull_st;

    ctx->count = 0;
    ctx = (WorkContext *)GP32(-0x3BF0);
    num_lists = track_grid_query_cells(ctx, obj->scale, 0x50, (f32 *)eye_pos);
    if (num_lists == 0) {
        return 0;
    }

    ctx = (WorkContext *)GP32(-0x3BF0);
    ctx->vf6[1] = 0.5f / obj->scale;

    ctx = (WorkContext *)GP32(-0x3BF0);
    vu0_cull_init(&cull_st, ctx, eye_pos);

    vertices = (Vertex *)GP32(0x820);
    out = ctx->output_buffer;

    for (i = 0; i < num_lists; i++) {
        QuadList *list = ctx->lists[i];
        s32 j;

        for (j = 0; j < (s32)list->count; j++) {
            u16 node_idx = ctx->lists[i]->indices[j];
            nodes = (QuadNode *)GP32(0x810);
            QuadNode *node = &nodes[node_idx];

            if ((node->flags & 0x8000) != 0) {
                continue;
            }
            node->flags |= 0x8000;

            if (node->type == 7) {
                continue;
            }

            if (vertices[node->v[0]].y > eye_pos->y + obj->scale) {
                continue;
            }

            if (vu0_cull_and_emit_quad(&cull_st, node, vertices, out) != 0) {
                WorkContext *c2 = (WorkContext *)GP32(-0x3BF0);
                c2->count++;
                out += 0x80;
                if (c2->count == 0x80) {
                    goto unflag_and_finish;
                }
            }
        }
    }

unflag_and_finish:
    for (i = 0; i < num_lists; i++) {
        QuadList *list = ctx->lists[i];
        s32 j;

        for (j = 0; j < (s32)list->count; j++) {
            nodes = (QuadNode *)GP32(0x810);
            nodes[ctx->lists[i]->indices[j]].flags &= 0x7FFF;
        }
    }

    ctx = (WorkContext *)GP32(-0x3BF0);
    if (ctx->count == 0) {
        return 0;
    }

    vu0_read_bounds(&cull_st, min_box, max_box);

    obj->center[0] = 0.5f * (min_box[0] + max_box[0]);
    obj->center[1] = 0.5f * (min_box[1] + max_box[1]);
    obj->center[2] = 0.5f * (min_box[2] + max_box[2]);
    obj->center[3] = 1.0f;

    diff_box[0] = min_box[0] - obj->center[0];
    diff_box[1] = min_box[1] - obj->center[1];
    diff_box[2] = min_box[2] - obj->center[2];

    obj->radius = sqrtf((diff_box[0] * diff_box[0] + diff_box[1] * diff_box[1]) +
                        diff_box[2] * diff_box[2]);

    return shadow_cull_sphere(obj->radius, param_2, eye_pos, obj->center, &obj->result_a3, &obj->result_a4);
}
