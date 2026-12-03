/* @orig func_0015FB30 0x0015FB30 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern u32 fx_ribbon_alloc(void *param);

/*
 * Global variables
 */
extern void *D_000007CC;

struct SubItem {
    f32 pos[3];
    u32 pad[4];
    u32 result;
};

struct GroupItem {
    u8 pad0[0xc];
    struct SubItem *subItems;
    u8 pad1[0x29];
    u8 count;
    u8 pad2[6];
};

struct Manager {
    u8 pad0[0x10];
    u8 groupCount;
    u8 pad1[3];
    struct GroupItem *groups;
};

/*
 * func_0015FB30:
 * Iterates through groups and their sub-items, preparing vector/parameter arrays
 * on the stack to pass to func_001BE440, then stores the result back into each sub-item.
 */
void track_init_light_ribbons(void)
{
    /* Single 48-byte (3 x qword) light descriptor at sp+0x50..sp+0x7c, read via 3x lq in func_001BE440 */
    f32 params[12] __attribute__((aligned(16)));
    struct Manager *mgr;
    s32 groupCount;
    struct GroupItem *group;

    params[7] = 0x1.0p+0f;       /* 0x3f800000 (sp+0x6c) */
    params[8] = 0x1.333334p-3f;  /* 0x3e19999a (sp+0x70) */
    params[9] = 0x1.1eb852p-4f;  /* 0x3d8f5c29 (sp+0x74) */
    params[10] = 0x1.f75104p-14f;/* 0x38fba882 (sp+0x78) */
    params[11] = 0.0f;

    mgr = (struct Manager *)D_000007CC;
    groupCount = mgr->groupCount;

    if (groupCount <= 0) {
        return;
    }

    group = mgr->groups;

    do {
        s32 subCount = group->count;
        struct SubItem *item = group->subItems;

        if (subCount > 0) {
            do {
                params[0] = 0x1.e66666p-1f; /* 0x3f733333 (sp+0x50) */
                params[1] = 0x1.e66666p-1f; /* 0x3f733333 (sp+0x54) */
                params[2] = 0x1.8p-1f;      /* 0x3f400000 (sp+0x58) */
                params[3] = 0x1.0p+0f;      /* 0x3f800000 (sp+0x5c) */
                params[4] = item->pos[0];   /* sp+0x60 */
                params[5] = item->pos[1];   /* sp+0x64 */
                params[6] = item->pos[2];   /* sp+0x68 */

                item->result = fx_ribbon_alloc(params);

                subCount--;
                item++;
            } while (subCount > 0);
        }

        groupCount--;
        group++;
    } while (groupCount > 0);
}
