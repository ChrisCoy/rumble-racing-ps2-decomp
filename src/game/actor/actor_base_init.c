/* @orig func_0016CB10 0x0016CB10 */
#include "ps2types.h"

/* Unknown callees */
extern void render_obj_init(void *a0, u32 a1, u32 a2); /* func_00168230 */
extern void actor_align_to_ground(void *a0); /* func_0016D3C0 */
extern f32 track_query_ground(void *a0, void *a1, void *a2); /* func_00162670 */
extern void actor_snap_to_track(void *a0); /* func_0016CA40 */

/**
 * func_0016CB10 (0x0016CB10)
 *
 * Initializes an entity/physics instance from descriptor data (param_2).
 * Unpacks transform coordinates, sets up configuration flags and bounds,
 * updates rotation matrices and performs initial position transformation.
 *
 * Stack layout as the original (frame 0x40, sq: 16 bytes per register): s0 at sp+0x00, s1 at 0x10, s2 at 0x20,
 * ra at 0x30. Never-initialised stack qwords below this frame are copied to the heap later (tree 0017F0E0).
 */
/* $s0-$s2 reserved: GCC never allocates or saves them, so they are saved by hand in the original's layout. */
register u64 r_s0 __asm__("$16");   /* s0_sub */
register u64 r_s1 __asm__("$17");   /* src_data */
register u64 r_s2 __asm__("$18");   /* obj */
/* $ra is saved by hand too. The dead frame's qword at sp+0x30 is copied into an emitter struct (0016CB10 -> 001705A0 ->
 * 001300F0) and 0012F310 tests it as a float duration, so the slot is left with the original program's return address. */
register u64 r_ra __asm__("$31");
#define obj ((u8 *)(u32)r_s2)
#define src_data ((u8 *)(u32)r_s1)
#define s0_sub ((u8 *)(u32)r_s0)
void actor_base_init(void *param_1, void *param_2) {
    volatile u64 save[8];
    u8 *desc = (u8 *)param_2;
    void *target_sub;
    s32 i;
    s16 val_s16;
    u32 flags;
    u32 call_flags;
    u32 sub_val;

    save[0] = r_s0;
    save[1] = 0;
    save[2] = r_s1;
    save[3] = 0;
    save[4] = r_s2;
    save[5] = 0;
    save[6] = r_ra;
    save[7] = 0;
    r_s2 = (u64)(s64)(s32)param_1;

    *(u32 *)(obj + 0xe8) = 0;

    for (i = 0; i < 4; i++) {
        *(u8 *)(obj + 0xb8 + (i * 2)) = 0;
    }

    target_sub = *(void **)(desc + 0xc);
    r_s1 = (u64)(s64)(s32)*(u8 **)(desc + 0x8);

    if (target_sub != NULL) {
        *(u32 *)(obj + 0xdc) = *(u32 *)((u8 *)target_sub + 0x28);
        *(u32 *)(obj + 0xe0) = *(u32 *)((u8 *)target_sub + 0x2c);
        *(u32 *)(obj + 0xe4) = *(u32 *)((u8 *)target_sub + 0x30);
    } else {
        *(u32 *)(obj + 0xe0) = 0;
        *(u32 *)(obj + 0xdc) = 0;
        *(u32 *)(obj + 0xe4) = 0;
    }

    if (*(u8 *)(src_data + 4) != 1 && *(u8 *)(src_data + 4) != 7) {
        if (*(u8 *)(src_data + 0x1c) == 0) {
            *(u8 *)(src_data + 0x1c) = 0xff;
        }
    }

    *(u8 *)(obj + 0xc8) = *(u8 *)(src_data + 0x1c);
    *(s16 *)(obj + 0xc0) = *(s16 *)(src_data + 0);
    *(u8 *)(obj + 0xc7) = *(u8 *)(src_data + 0x1d);
    *(u8 *)(obj + 0xc6) = *(u8 *)(src_data + 4);
    *(u32 *)(obj + 0xd0) = *(u8 *)(src_data + 0x20);

    val_s16 = *(s16 *)(src_data + 0x22);
    if (val_s16 < 0) {
        val_s16 = 0;
    }
    *(s16 *)(obj + 0xcc) = val_s16;
    *(s16 *)(obj + 0xce) = -1;

    *(s16 *)(obj + 0xc4) = *(s16 *)(src_data + 0x18);
    *(s16 *)(obj + 0xc2) = *(s16 *)(src_data + 0x1a);

    flags = *(u32 *)(src_data + 0x14);
    flags &= 0xfeffffff;
    if (flags & 4) {
        flags |= 0x04000000;
    }
    if (flags & 0x00000400) {
        flags |= 0x02000000;
    }
    *(u32 *)(obj + 0xd4) = flags;

    r_s0 = 0;
    if (*(void **)(desc + 4) != NULL) {
        r_s0 = (u64)(s64)(s32)*(u8 **)(*(u8 **)(desc + 4) + 8);
    }

    call_flags = 0;
    if (*(u32 *)(obj + 0xd4) & 0x80) {
        call_flags |= 0x11;
    }
    if (*(u32 *)(obj + 0xd4) & 0x200) {
        call_flags |= 0x40;
    }

    sub_val = 0;
    if (s0_sub != NULL) {
        sub_val = *(u32 *)s0_sub;
    }

    render_obj_init(obj + 0x10, sub_val, call_flags);

    *(f32 *)(obj + 0x40) = *(f32 *)(src_data + 8);
    *(f32 *)(obj + 0x44) = *(f32 *)(src_data + 0xc);
    *(f32 *)(obj + 0x48) = *(f32 *)(src_data + 0x10);
    *(u32 *)(obj + 0xb4) = 0;

    if (*(f32 *)(obj + 0x44) == 0.0f) {
        actor_align_to_ground(obj);
    } else {
        track_query_ground(obj + 0xb4, obj + 0x40, NULL);
    }

    if ((*(u32 *)(obj + 0xd4) & 0x00800000) == 0) {
        actor_snap_to_track(obj);
    }

    *(f32 *)(obj + 0x00) = 0.0f;
    *(f32 *)(obj + 0x04) = 0.0f;
    *(f32 *)(obj + 0x08) = 0.0f;
    *(u32 *)(obj + 0x0c) = 0x3f800000; /* 1.0f */
    *(u32 *)(obj + 0xd8) = 0;

    if (s0_sub != NULL) {
        /* VU0 transform: matrix at obj + 0x10 multiplied by vector at *(obj + 0x80) + 0x50 */
        f32 *m = (f32 *)(obj + 0x10);
        f32 *v = (f32 *)(*(u8 **)(obj + 0x80) + 0x50);
        f32 *out = (f32 *)(obj + 0x50);

        out[0] = m[0] * v[0] + m[4] * v[1] + m[8]  * v[2] + m[12] * v[3];
        out[1] = m[1] * v[0] + m[5] * v[1] + m[9]  * v[2] + m[13] * v[3];
        out[2] = m[2] * v[0] + m[6] * v[1] + m[10] * v[2] + m[14] * v[3];
        out[3] = m[3] * v[0] + m[7] * v[1] + m[11] * v[2] + m[15] * v[3];
        *(u32 *)(obj + 0xa8) = 0;
    } else {
        /* Direct 128-bit vector copy from obj + 0x40 to obj + 0x50 */
        *(f32 *)(obj + 0x50) = *(f32 *)(obj + 0x40);
        *(f32 *)(obj + 0x54) = *(f32 *)(obj + 0x44);
        *(f32 *)(obj + 0x58) = *(f32 *)(obj + 0x48);
        *(u32 *)(obj + 0x5c) = *(u32 *)(obj + 0x4c);
        *(u32 *)(obj + 0xa8) = 0;
    }

    r_s2 = save[4];
    r_s1 = save[2];
    r_s0 = save[0];
    r_ra = save[6];
    save[6] = 0x0016D0EC;   /* the original's only return address (jal at 0016D0E4): what it leaves at sp+0x30 */
}
