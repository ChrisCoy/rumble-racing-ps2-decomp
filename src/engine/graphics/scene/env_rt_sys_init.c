/* @orig func_001BCF80 0x001BCF80 */
#include "ps2types.h"

/*
 * func_001BCF80
 *
 * Initializes internal graphics / rendering parameters, calculates a normalized
 * scale factor from an 5x8 matrix of coefficients, determines maximum values
 * for 3 categories, calls func_001BB5A0, allocates/initializes param_1 buffer
 * entries via func_0012A9F0, and sets default bounds / flags.
 */

/* Forward declaration of target function */
void env_rt_sys_init(s32 count);

/* External functions */
extern void *gs_vram_alloc(void *buffer, s32 size);
extern void fx_sun_build_flare_tables(void);

/* External globals and data symbols */
extern u8 *D_001E2420;

typedef struct {
    f32 unk0[8];
} WeightRow;

typedef struct {
    u8 pad0[0x24];
    f32 val;
    u8 pad28[0x18]; /* total stride 0x40 */
} SubItem;
_Static_assert(sizeof(SubItem) == 0x40, "SubItem size");

typedef struct {
    SubItem items[1];
} SubGroup;

typedef struct {
    u8 pad[0x1980];
    void *itemPtr;    /* +0x1980 + 0xa0 = +0x1a20 */
    u8 pad_a4[0x08];  /* +0x1a24 */
    u32 unk_1a2c;     /* +0x1980 + 0xac = +0x1a2c */
    u32 unk_1a30;     /* +0x1980 + 0xb0 = +0x1a30 */
    u8 pad_b4[0x0c];  /* +0x1a34 */
    u32 flags[2];     /* +0x1980 + 0xbc = +0x1a3c */
    u8 active;        /* +0x1980 + 0xc4 = +0x1a44 */
} EntryItem;

typedef struct {
    u8 pad0[0x10];
    f32 bounds[4];       /* +0x10 .. +0x1c */
    u8 pad20[0x1900];
    void *group0;        /* +0x1920 */
    void *group1;        /* +0x1924 */
    void *data2420;      /* +0x1928 */
    u8 flag192c;         /* +0x192c */
    u8 pad192d[3];
    u32 unk1930;         /* +0x1930 */
    f32 unk1934;         /* +0x1934 */
    f32 maxVals[3];      /* +0x1938 */
    f32 invSum;          /* +0x1944 */
    u8 pad1948[4];
    s32 count;           /* +0x194c */
    u8 pad1950[0x30];
    EntryItem entries[1];/* +0x1980 */
} ContextStruct;

/* Globals at gp offsets */
extern ContextStruct *D_FFFFBA30;
extern u8 D_FFFFBA40[];
extern u8 D_FFFFBBF0[];
extern WeightRow D_FFFFC100[5];
extern u8 D_FFFFEB70[];
extern u8 *D_FFFFC304;

void env_rt_sys_init(s32 count) {
    s32 i;
    s32 j;
    f32 sum;
    ContextStruct *ctx;
    f32 local_bounds[4];

    sum = 0.0f;
    ctx = D_FFFFBA30;

    ctx->unk1930 = 0;
    ctx->unk1934 = 1.0f;
    ctx->group0 = D_FFFFBA40;
    ctx->group1 = D_FFFFBBF0;
    ctx->data2420 = (void *)&D_001E2420;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 8; j++) {
            sum += D_FFFFC100[i].unk0[j];
        }
    }

    ctx->invSum = 1.0f / sum;

    for (i = 0; i < 3; i++) {
        SubGroup *grp;
        s32 numItems;

        ctx->maxVals[i] = 0.0f;
        grp = (SubGroup *)((u8 *)ctx->group0 + i * 0x90);
        numItems = *(s32 *)((u8 *)grp + 0x80);

        for (j = 0; j < numItems; j++) {
            f32 val = grp->items[j].val;
            if (ctx->maxVals[i] < val) {
                ctx->maxVals[i] = val;
            }
        }
    }

    fx_sun_build_flare_tables();

    ctx = D_FFFFBA30;
    ctx->count = count;

    for (i = 0; i < count; i++) {
        u8 *base = (u8 *)ctx + i * 0x100;
        void *buf = gs_vram_alloc(D_FFFFEB70, 0x20);

        *(void **)(base + 0x1a20) = buf;
        *(u8 *)(base + 0x1a44) = 1;

        for (j = 0; j < 2; j++) {
            *(u32 *)(base + 0x1a3c + j * 4) = 0;
        }

        *(u32 *)(base + 0x1a2c) = 0;
        *(u32 *)(base + 0x1a30) = 0;
    }

    *(u8 *)((u8 *)ctx + 0x1b80) = 1;
    ctx->flag192c = 1;
    *(u8 *)(D_FFFFC304 + 0x14) = 0;

    local_bounds[0] = 128.0f;
    local_bounds[1] = 128.0f;
    local_bounds[2] = 64.0f;
    local_bounds[3] = 128.0f;

    ctx->bounds[0] = local_bounds[0];
    ctx->bounds[1] = local_bounds[1];
    ctx->bounds[2] = local_bounds[2];
    ctx->bounds[3] = local_bounds[3];
}
