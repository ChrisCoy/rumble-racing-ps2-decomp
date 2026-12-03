/* @orig func_0015A310 0x0015A310 */
#include "ps2types.h"

/*
 * func_0015A310:
 * Initializes a sound/render/object state buffer using helper allocations,
 * sets up default bounding/collision boxes and lighting/material tables,
 * and copies parameters from input config struct.
 */

/* Callee declarations */
extern void *heap_alloc(s32 size, s32 align, s32 flags);
extern void cam_rig_copy_params(void *obj, void *param);
extern void *phys_box_collider_create(void *data);
extern void *phys_body_create_sphere(void *param1);
extern void cam_hover_update(f32 param_1, s32 *param_2, s32 param_3);
extern void cam_hover_reset_pose(void *actor);

void *cam_hover_rig_create(void *param_1)
{
    u8 stack_buf[0x160] __attribute__((aligned(16)));   /* sp+0x40 .. sp+0x1A0 (second block at +0x120) */
    void *obj;
    void *child;
    u8 *s0;
    u8 *dst;
    u8 *src;
    s32 i;

    for (i = 0; i < (s32)sizeof(stack_buf); i++) stack_buf[i] = 0;

    /* Allocate main structure of size 0x100 */
    obj = heap_alloc(0x100, 2, 0x40);
    cam_rig_copy_params(obj, param_1);

    /* Allocate sub-block of size 4 */
    child = heap_alloc(4, 2, 0x40);

    s0 = &stack_buf[0]; /* sp + 0x40 */
    *(void **)(s0 + 0x00) = child;
    *(u32 *)(s0 + 0x70) = 0x80000047;

    /* Fill min/max box coordinates */
    *(f32 *)(s0 + 0x20) = -0.1875f; /* 0xbe400000 */
    *(f32 *)(s0 + 0x24) =  0.1875f; /* 0x3e400000 */
    *(f32 *)(s0 + 0x28) = -0.1875f;
    *(f32 *)(s0 + 0x2c) =  0.1875f;
    *(f32 *)(s0 + 0x30) = -0.1875f;
    *(f32 *)(s0 + 0x34) =  0.1875f;
    *(f32 *)(s0 + 0x38) =  0.1875f;
    *(f32 *)(s0 + 0x3c) =  0.1875f;
    *(f32 *)(s0 + 0x40) =  0.1875f;

    /* Copy vector registers / initialize color/matrix tables */
    ((f32 *)(s0 + 0x10))[0] = 0.0f;   /* sqc2 $vf0: (0,0,0,1) */
    ((f32 *)(s0 + 0x10))[1] = 0.0f;
    ((f32 *)(s0 + 0x10))[2] = 0.0f;
    ((f32 *)(s0 + 0x10))[3] = 1.0f;

    *(f32 *)(s0 + 0x74) = 0.5f; /* 0x3f000000 */
    *(u32 *)(s0 + 0x78) = 0;
    *(f32 *)(s0 + 0x7c) = *(f32 *)(s0 + 0x74);
    *(u32 *)(s0 + 0x80) = 0x43160000;
    *(f32 *)(s0 + 0x84) = *(f32 *)(s0 + 0x78) / 4.0f;
    *(f32 *)(s0 + 0x88) = 0.5f;
    *(f32 *)(s0 + 0x8c) = *(f32 *)(s0 + 0x74);
    *(u32 *)(s0 + 0x90) = 0x43160000;
    *(f32 *)(s0 + 0x94) = *(f32 *)(s0 + 0x78);
    *(f32 *)(s0 + 0x98) = 0.5f;

    /* 8 corner vertices of the bounding box on stack (sp + 0xe0 .. 0x15c) */
    {
        f32 *corners = (f32 *)&stack_buf[0xa0]; /* sp + 0xe0 */

        /* Vertex 0 */
        corners[0]  = *(f32 *)(s0 + 0x24);
        corners[1]  = *(f32 *)(s0 + 0x2c);
        corners[2]  = *(f32 *)(s0 + 0x34);
        corners[3]  = 1.0f;

        /* Vertex 1 */
        corners[4]  = *(f32 *)(s0 + 0x20);
        corners[5]  = *(f32 *)(s0 + 0x2c);
        corners[6]  = *(f32 *)(s0 + 0x34);
        corners[7]  = 1.0f;

        /* Vertex 2 */
        corners[8]  = *(f32 *)(s0 + 0x20);
        corners[9]  = *(f32 *)(s0 + 0x28);
        corners[10] = *(f32 *)(s0 + 0x34);
        corners[11] = 1.0f;

        /* Vertex 3 */
        corners[12] = *(f32 *)(s0 + 0x24);
        corners[13] = *(f32 *)(s0 + 0x28);
        corners[14] = *(f32 *)(s0 + 0x34);
        corners[15] = 1.0f;

        /* Vertex 4 */
        corners[16] = *(f32 *)(s0 + 0x20);
        corners[17] = *(f32 *)(s0 + 0x28);
        corners[18] = *(f32 *)(s0 + 0x30);
        corners[19] = 1.0f;

        /* Vertex 5 */
        corners[20] = *(f32 *)(s0 + 0x24);
        corners[21] = *(f32 *)(s0 + 0x28);
        corners[22] = *(f32 *)(s0 + 0x30);
        corners[23] = 1.0f;

        /* Vertex 6 */
        corners[24] = *(f32 *)(s0 + 0x24);
        corners[25] = *(f32 *)(s0 + 0x2c);
        corners[26] = *(f32 *)(s0 + 0x30);
        corners[27] = 1.0f;

        /* Vertex 7 */
        corners[28] = *(f32 *)(s0 + 0x20);
        corners[29] = *(f32 *)(s0 + 0x2c);
        corners[30] = *(f32 *)(s0 + 0x30);
        corners[31] = 1.0f;
    }

    dst = (u8 *)obj;
    *(void **)(dst + 0x88) = phys_box_collider_create(s0);

    /* Setup transformation / lighting packet at sp + 0x160 */
    {
        u32 *packet = (u32 *)&stack_buf[0x120]; /* sp + 0x160 */
        packet[0] = 0x44e2b519;
        packet[1] = 0x41b43950;
        packet[2] = 0x4000bce5;
        packet[3] = 0;
        packet[4] = 0x3f800000; /* 1.0f */
        packet[5] = 0;

        /* Copy 16 bytes from s0 + 0x10 to sp + 0x180 */
        *(u128 *)&stack_buf[0x140] = *(u128 *)(s0 + 0x10);
        *(f32 *)&stack_buf[0x150] = 0.625f; /* 0x3f200000, sp + 0x190 */

        *(void **)(dst + 0x84) = phys_body_create_sphere(packet);
    }

    /* Copy parameters from source */
    src = (u8 *)param_1;
    *(f32 *)(dst + 0x90) = *(f32 *)(src + 0x28);
    *(f32 *)(dst + 0x8c) = *(f32 *)(src + 0x28);
    *(f32 *)(dst + 0x98) = *(f32 *)(src + 0x2c);
    *(f32 *)(dst + 0xdc) = *(f32 *)(src + 0x30);
    *(f32 *)(dst + 0xe0) = *(f32 *)(src + 0x34);
    *(f32 *)(dst + 0xe4) = *(f32 *)(src + 0x38);
    *(f32 *)(dst + 0xe8) = *(f32 *)(src + 0x3c);
    *(f32 *)(dst + 0xec) = *(f32 *)(src + 0x40);
    *(f32 *)(dst + 0xf0) = *(f32 *)(src + 0x44);
    *(f32 *)(dst + 0xf4) = *(f32 *)(src + 0x48);
    *(f32 *)(dst + 0xf8) = *(f32 *)(src + 0x4c);

    /* Function callbacks / pointers */
    *(void (**)(void))(dst + 0x20) = cam_hover_update;
    *(void (**)(void))(dst + 0x24) = cam_hover_reset_pose;

    *(f32 *)(dst + 0x9c) = *(f32 *)(src + 0x1c);
    *(f32 *)(dst + 0xa0) = *(f32 *)(src + 0x20);
    *(u32 *)(dst + 0xd8) = *(u32 *)(src + 0x24);

    return obj;
}
