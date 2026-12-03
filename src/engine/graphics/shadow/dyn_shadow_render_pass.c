/* @orig func_001B5490 0x001B5490 */
#include "ps2types.h"

// Forward declarations for external functions
extern void gs_ot_add_ref(void *arg0, s32 arg1);
extern void gs_ot_add_copy(u32, s32);
extern void render_flush_dirty_state(void);
extern void camera_set_pos(void *arg0, void *arg1, s32 arg2);
extern void camera_set_model_matrix(void *arg0, u32 arg1);
extern void prim_set_screen(u32 a, u32 b, f32 c, f32 d);
extern void dyn_shadow_clear_rt(void);

// External global structures and variables
extern void *D_001ED0E0;
extern u8 *g_render_state;
extern u32 D_001EF384;
extern s16 D_001EF380;

struct GsContext {
    u8 pad0[0x10];
    u64 xyOffset;     // 0x10 (0x290)
    u8 pad1[0xc];
    u8 test;          // 0x24 (0x2a4)
    u8 pad2[0x1b];
    u64 prmode;       // 0x40 (0x2c0)
    u8 pad3[0x8];
    u64 scissor;      // 0x50 (0x2d0)
    u8 pad4[0x8];
    u64 xyOffset2;    // 0x60 (0x2e0)
    u8 pad5[0x48];
    u64 mask;         // 0xb0 (0x330)
    u8 pad6[0x8];
};

struct RenderState {
    u8 pad0[0x40];
    u8 flag10;        // 0x40 (matrix-valid flag; name kept)
    u8 pad1[0x23f];
    struct GsContext ctx1; // 0x280
    struct GsContext ctx2; // 0x340
    u8 pad2[0x170];
    u32 bufBase;      // 0x570
    u32 bufCurrent;   // 0x574
    u8 pad3[0x10];
    u32 val588;       // 0x588
    u32 val58c;       // 0x58c
    u8 pad4[0x70];
    u64 stateFlags;   // 0x600
    u32 pendingSize;  // 0x608
    u32 pad608;       // 0x60c
    u32 totalSize;    // 0x610
    u32 pitchIndex;   // 0x614
};

_Static_assert(__builtin_offsetof(struct GsContext, test) == 0x24, "test");
_Static_assert(sizeof(struct GsContext) == 0xC0, "ctx size");
_Static_assert(__builtin_offsetof(struct RenderState, ctx2) == 0x340, "ctx2");
_Static_assert(__builtin_offsetof(struct RenderState, bufBase) == 0x570, "bufBase");
_Static_assert(__builtin_offsetof(struct RenderState, val588) == 0x588, "588");
_Static_assert(__builtin_offsetof(struct RenderState, stateFlags) == 0x600, "600");
_Static_assert(__builtin_offsetof(struct RenderState, totalSize) == 0x610, "610");
_Static_assert(__builtin_offsetof(struct RenderState, pitchIndex) == 0x614, "614");

struct ViewportTransform {
    u8 pad0[0x428];
    f32 scaleX;       // 0x428
    f32 scaleY;       // 0x42c
    u8 pad1[0x44];
    f32 offsetY;      // 0x474
};

struct SceneContext {
    u8 pad0[0x47c];
    struct ViewportTransform *vp; // 0x47c
    u8 pad1[0x80];
    s32 width;        // 0x500
    s32 height;       // 0x504
};

struct ModelEntry {
    u8 pad0[0x10];
    u32 *subData;     // 0x10
    u8 pad1[0x14];
    void *mesh;       // 0x28
};

struct ModelList {
    u8 pad0[0x10];
    s16 *countPtr;    // 0x10
    u8 pad1[0x4];
    struct ModelEntry **entries; // 0x18
};

struct RectBounds {
    f32 x;
    f32 y;
    f32 w;
    f32 h;
};

/*
 * func_001B5490 - Configures GS drawing environment, viewport coordinates,
 * processes model draw lists, and submits packet buffers for rendering.
 */
/* D_001E9BA0 is re-read on every access: callees swap the render-state buffer */
#define rs ((struct RenderState *)g_render_state)
void dyn_shadow_render_pass(f32 scaleFactor, struct ModelList *modelList, struct RectBounds *bounds, u32 drawFlags, void *transformVec) {
    struct SceneContext *scene = (struct SceneContext *)D_001ED0E0;
    f32 savedScale = scaleFactor;
    s32 shiftVal;
    s32 w, h;
    u64 scissorReg;
    u64 offsetReg;
    u64 prmodeReg;
    u64 xyOffsetReg;
    f32 vec[4] __attribute__((aligned(16)));

    // Compute scissor register configuration
    shiftVal = scene->width + 0x3f;
    if (shiftVal < 0) {
        shiftVal += 0x3f;
    }
    scissorReg = ((u64)(shiftVal >> 6) << 16) | 0xBFFFFFFF00000000ULL;
    rs->ctx1.scissor = scissorReg;
    rs->ctx1.mask |= 0x400000;
    rs->ctx2.scissor = scissorReg;
    rs->ctx2.mask |= 0x400000;

    // Compute center offsets
    h = scene->height;
    if (h < 0) {
        h++;
    }
    w = scene->width;
    if (w < 0) {
        w++;
    }
    offsetReg = (u64)((0x800 - (w >> 1)) * 16) | ((u64)((0x800 - (h >> 1)) * 16) << 32);
    rs->ctx1.xyOffset2 = offsetReg;
    rs->ctx1.mask |= 0x800000;
    rs->ctx2.xyOffset2 = offsetReg;
    rs->ctx2.mask |= 0x800000;

    // Set test parameters
    rs->ctx1.test = (rs->ctx1.test & ~1) | 1;
    rs->ctx1.mask |= 0x1000;
    rs->ctx2.test = (rs->ctx2.test & ~1) | 1;
    rs->ctx2.mask |= 0x1000;

    // Configure PRMODE
    prmodeReg = 0x3180B;
    rs->ctx1.prmode = prmodeReg;
    rs->ctx1.mask |= 0x2000000;
    rs->ctx2.prmode = prmodeReg;
    rs->ctx2.mask |= 0x2000000;

    // Set XY offset from dimensions
    xyOffsetReg = ((u64)(s32)(f32)(scene->height - 1) << 48) |
                  ((u64)(s32)(f32)(scene->width - 1) << 16);
    rs->ctx1.xyOffset = xyOffsetReg;
    rs->ctx1.mask |= 0x400;
    rs->ctx2.xyOffset = xyOffsetReg;
    rs->ctx2.mask |= 0x400;

    dyn_shadow_clear_rt();

    // Copy and adjust transform vector
    vec[0] = ((f32 *)transformVec)[0];
    vec[1] = ((f32 *)transformVec)[1];
    vec[2] = ((f32 *)transformVec)[2];
    vec[3] = ((f32 *)transformVec)[3];

    vec[1] += scene->vp->offsetY * ((savedScale * scene->vp->scaleX * 1.05f) / scene->vp->scaleY);

    camera_set_pos(scene->vp, vec, 1);
    camera_set_model_matrix(scene->vp, drawFlags);

    // Set matrix state: identity if no viewport, else copy matrix
    if (scene->vp == NULL) {
        f32 *mat = (f32 *)g_render_state;
        mat[0] = 1.0f; mat[1] = 0.0f; mat[2] = 0.0f; mat[3] = 0.0f;
        mat[4] = 0.0f; mat[5] = 1.0f; mat[6] = 0.0f; mat[7] = 0.0f;
        mat[8] = 0.0f; mat[9] = 0.0f; mat[10] = 1.0f; mat[11] = 0.0f;
        mat[12] = 0.0f; mat[13] = 0.0f; mat[14] = 0.0f; mat[15] = 1.0f;
    } else {
        u64 *dst = (u64 *)g_render_state;
        u64 *src = (u64 *)scene->vp;
        dst[0] = src[0]; dst[1] = src[1];
        dst[2] = src[2]; dst[3] = src[3];
        dst[4] = src[4]; dst[5] = src[5];
        dst[6] = src[6]; dst[7] = src[7];
    }

    rs->stateFlags |= 1;
    if (rs->flag10 != 1) {
        rs->flag10 = 1;
        rs->stateFlags |= 1;
    }

    rs->val58c = 1;
    rs->stateFlags |= 0x200;
    rs->val588 = 10;
    rs->stateFlags |= 0x100;
    rs->stateFlags |= 0x80000000ULL;

    render_flush_dirty_state();

    if (rs->pendingSize != 0) {
        gs_ot_add_copy((u32)rs->bufCurrent, *(s32 *)((u8 *)rs + 0x608));
        rs->totalSize += rs->pendingSize;
        rs->bufCurrent = rs->bufBase + rs->pitchIndex * 160000 + rs->totalSize * 16;
        rs->pendingSize = 0;
    }

    // Process model draw lists
    {
        s16 count = *modelList->countPtr;
        s32 i;
        for (i = 0; i < count; i++) {
            struct ModelEntry *entry = modelList->entries[i];
            s32 subVal = entry->subData[1];
            if (subVal != 0) {
                gs_ot_add_ref(entry->mesh, subVal >> 2);
            }
        }
    }

    prim_set_screen(0x200, 0xe0, 1.0f, 0.5f);

    // Disable test bit
    rs->ctx1.test &= ~1;
    rs->ctx1.mask |= 0x1000;
    rs->ctx2.test &= ~1;
    rs->ctx2.mask |= 0x1000;

    // Update PRMODE
    prmodeReg = 0x5180B;
    rs->ctx1.prmode = prmodeReg;
    rs->ctx1.mask |= 0x2000000;
    rs->ctx2.prmode = prmodeReg;
    rs->ctx2.mask |= 0x2000000;

    // Update scissor and offset registers
    {
        s32 val = 0;
        if ((D_001EF384 & 1) != 0) {
            val = 0x700;
        }
        scissorReg = ((u64)(val >> 5)) | 0xFF00000001080000ULL;
        rs->ctx1.scissor = scissorReg;
        rs->ctx1.mask |= 0x400000;
        rs->ctx2.scissor = scissorReg;
        rs->ctx2.mask |= 0x400000;
    }

    {
        s32 flag = (D_001EF380 == 0);
        offsetReg = 0x7000 | ((u64)(0x7900 + flag * 8) << 32);
        rs->ctx1.xyOffset2 = offsetReg;
        rs->ctx1.mask |= 0x800000;
        rs->ctx2.xyOffset2 = offsetReg;
        rs->ctx2.mask |= 0x800000;
    }

    // Scissor-like XY rect from the view object passed in a1 (fields at 0x428..0x44c)
    {
        u8 *v = (u8 *)bounds;
        f32 fx = *(f32 *)(v + 0x438);
        f32 halfH = *(f32 *)(v + 0x43C) / 2.0f;
        f32 fBottom = halfH + *(f32 *)(v + 0x44C) - 1.0f;
        f32 fRight = fx + *(f32 *)(v + 0x428) - 1.0f;

        xyOffsetReg = (u64)(s64)(s32)fx |
                      ((u64)(s64)(s32)fRight << 16) |
                      ((u64)(s64)(s32)halfH << 32) |
                      ((u64)(s64)(s32)fBottom << 48);

        rs->ctx1.xyOffset = xyOffsetReg;
        rs->ctx1.mask |= 0x400;
        rs->ctx2.xyOffset = xyOffsetReg;
        rs->ctx2.mask |= 0x400;
    }

    render_flush_dirty_state();

    if (rs->pendingSize != 0) {
        gs_ot_add_copy((u32)rs->bufCurrent, *(s32 *)((u8 *)rs + 0x608));
        rs->totalSize += rs->pendingSize;
        rs->bufCurrent = rs->bufBase + rs->pitchIndex * 160000 + rs->totalSize * 16;
        rs->pendingSize = 0;
    }
}
