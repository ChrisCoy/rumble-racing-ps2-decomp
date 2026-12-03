/* @orig func_001609C0 0x001609C0 */
#include "ps2types.h"

/*
 * Callee declarations
 */
extern void actor_grid_alloc(s32 arg0);
extern void track_sun_light_init(void *arg0);
extern s32 track_resolve_env_textures(void);
extern void track_init_light_ribbons(void);

/*
 * Global variables at specific link-time addresses
 */
extern u8* D_001F1F10; /* gp + 0x820 */
extern u8* D_001F1F00; /* gp + 0x810 */
extern u8* D_001F1EBC; /* gp + 0x7cc */
extern s32 D_001F1EC0; /* gp + 0x7d0 */
extern u8  D_001EABA0; /* gp - 0x6b50 */

/*
 * func_001609C0: Parses an IFF/RIFF-style chunked data buffer, resolves pointers,
 * relocates internal table offsets, and sets up track/curve rendering data structures.
 */
s32 track_gmd_parse_chunks(u8 *buffer, u32 total_size) {
    u8 *chunk = buffer;
    u8 *sunI = &D_001EABA0;
    u8 *grLi = NULL;
    u8 *ligh = NULL;
    u8 *visi = NULL;
    u8 *grFi = NULL;
    u8 *grPi = NULL;
    u8 *grVx = NULL;
    u8 *grIn = NULL;
    u8 *trck = NULL;
    u8 *curv = NULL;

    u8 *ligh_data1 = NULL;
    u8 *ligh_data2 = NULL;

    /* Loop through chunks */
    do {
        u32 magic = *(u32 *)chunk;
        u32 chunkSize = *(u32 *)(chunk + 4);

        if (magic == 0x53756e49) { /* 'SunI' */
            sunI = chunk;
        } else if (magic == 0x47724c69) { /* 'GrLi' */
            grLi = chunk;
        } else if (magic == 0x4c696768) { /* 'Ligh' */
            u32 count = *(u32 *)(chunk + 8);
            ligh = chunk;
            ligh_data1 = chunk + 0x10;
            ligh_data2 = chunk + (count * 32) + 0x10;
        } else if (magic == 0x56697369) { /* 'Visi' */
            visi = chunk;
        } else if (magic == 0x47724669) { /* 'GrFi' */
            grFi = chunk;
        } else if (magic == 0x47725069) { /* 'GrPi' */
            grPi = chunk;
        } else if (magic == 0x47725678) { /* 'GrVx' */
            grVx = chunk;
        } else if (magic == 0x4772496e) { /* 'GrIn' */
            grIn = chunk;
        } else if (magic == 0x5472636b) { /* 'Trck' -> $s0: the structure the code below calls "curv" */
            curv = chunk;
        } else if (magic == 0x43757276) { /* 'Curv' -> $t9: the code below calls it "trck" */
            trck = chunk;
        }

        chunk += chunkSize;
    } while ((u32)(chunk - buffer) < total_size);

    /* Setup Curv and GrIn tables */
    *(u8 **)(curv + 0x14) = curv + 0x20;
    *(u8 **)(curv + 0x18) = *(u8 **)(curv + 0x14) + (u32)(*(u8 *)(curv + 0x10)) * 0x40;

    *(u8 **)(grIn + 0x40) = grVx + 0x10;
    D_001F1F10 = grVx + 0x10;

    *(u8 **)(grIn + 0x48) = grPi + 0x10;
    D_001F1F00 = grPi + 0x10;

    *(u8 **)(grIn + 0x4c) = grFi + 0x10;

    {
        u16 w = *(u16 *)(grIn + 0x10);
        u16 h = *(u16 *)(grIn + 0x12);
        u32 total = (u32)w * (u32)h;
        u8 *ptr = grIn + (total * 4) + 0x50;   /* mult v1 = w*h */
        s32 *table;
        s32 i;

        *(u8 **)(grIn + 0x44) = ptr;

        table = (s32 *)(grIn + 0x50);
        for (i = (s32)total - 1; i >= 0; i--) {   /* mult1: w*h entries */
            if (*table < 0) {
                *table = 0;
            } else {
                *table = (s32)ptr + *table;
            }
            table++;
        }
    }

    *(u8 **)(curv + 0xc) = grIn;
    *(u8 **)curv = trck;
    *(u8 **)(curv + 0x1c) = visi;
    D_001F1EBC = curv;

    actor_grid_alloc(*(s32 *)(trck + 8));

    *(u8 **)sunI = grLi;
    if (grLi != NULL) {
        s32 count1 = *(s32 *)(grLi + 8) * *(s32 *)(grLi + 0xc);
        s32 *p1 = (s32 *)(grLi + 0x18);
        s32 count2;
        u8 *p2;

        while (count1 > 0) {
            s32 val = *p1;
            if (val < 0) {
                *p1 = 0;
            } else {
                *p1 = (s32)(ligh_data2 + val * 0x20);
            }
            p1++;
            count1--;
        }

        count2 = *(s32 *)(ligh + 0xc);
        p2 = ligh_data2;
        while (count2 > 0) {
            s32 val = *(s32 *)(p2 + 0x1c);
            if (val < 0) {
                *(s32 *)(p2 + 0x1c) = 0;
            } else {
                *(s32 *)(p2 + 0x1c) = (s32)(ligh_data2 + val * 0x20);
            }
            p2 += 0x20;
            count2--;
        }
    }

    track_sun_light_init(sunI);
    D_001F1EC0 = (s32)sunI;   /* sw $v0(=sunI), 0x7d0($gp) in the jal delay slot; the return value is unused */
    track_resolve_env_textures();

    {
        s32 count = (s32)*(u8 *)(curv + 0x10);
        if (count > 0) {
            u8 *entry = *(u8 **)(curv + 0x14);
            do {
                *(u8 **)(entry + 0x0c) = ligh_data1;
                *(u8 **)(entry + 0x1c) = ligh_data2;
                ligh_data1 += (u32)*(u8 *)(entry + 0x39) * 0x20;
                ligh_data2 += (u32)*(u8 *)(entry + 0x3a) * 0x20;
                entry += 0x40;
                count--;
            } while (count > 0);
        }
    }

    {
        s32 count = (s32)*(u8 *)(curv + 0x11);
        if (count > 0) {
            u8 *entry = *(u8 **)(curv + 0x18);
            do {
                if (*(u8 *)(entry + 0x35) != 0xff) {
                    *(f32 *)(entry + 0x38) = 4.5763335f / *(f32 *)(entry + 0x38);
                }
                entry += 0x40;
                count--;
            } while (count > 0);
        }
    }

    track_init_light_ribbons();
    return 1;
}
