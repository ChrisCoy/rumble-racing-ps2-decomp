/* @orig func_0017ED20 0x0017ED20 */
#include "ps2types.h"

extern void tex_slot_set_base(s32 index, u32 value);
extern void render_obj_init(void *p1, void *p2, u32 size);
extern u32 car_table_get_tune_entry(u8 val);
extern u32 car_table_get_spec_entry(u8 val);
extern void car_build_attach_desc(void *p1, void *p2, u32 p3, void *p4);
extern u32 car_attach_mesh_create(void *p);
extern void car_build_body_desc_b(void *p1, void *p2, u32 p3, void *p4);
extern void *car_mesh_anim_create(void *p);
extern void car_build_body_desc_a(void *p1, void *p2, u32 p3, void *p4);
extern void *car_mesh_ext_create(void *p);
extern void car_build_chassis_desc(void *p1, void *p2, u32 p3, void *p4);
extern void *car_mesh_create(void *p);
extern void *car_create(void *p);

/*
 * func_0017ED20: builds a car body/mesh object (sub-mesh builder chosen by the car's config entry, then the
 * 00145050 physics/render object) for the car actor param_1.
 *
 * Stack/register fidelity: the original's locals live at fixed offsets of its 1040-byte frame and heap objects
 * keep pointers to them (and to unwritten stale parts), so this C function builds them in place:
 *   sp+160  params for 00145050 (item 0x00, &p1->0xB4 0x04, transform 0x10, palette 0x20, p1 0x2C, ids 0x30/0x34)
 *   sp+224  mesh slot table (13 entries cleared)       sp+288  0x21 sub-buffer
 *   sp+320  0x23 builder buffer   sp+512  0x1F builder buffer   sp+704  type 0 buffer   sp+848  type 1/2 buffer
 * Its own frame holds only register saves (< 160 bytes) and frame_parity grows it to 1040 at the top.
 * Like the original, every callee-saved register holds the same value at every call:
 *   s5 = p1, s7 = p3, s4 = p4, s0 = p2 / list walk -> p1+0x10, s3 = 0 -> 0x21 result, s1 = sub type,
 *   s2 = config index, s8 = &descriptor[1], s6 = config entry -> palette index.
 */
void *car_build_body_and_physics(u8 *param_1, u8 *param_2, u128 *param_3, u32 param_4) {
    register u32 rs5 __asm__("$21") = (u32)param_1;
    register u32 rs0 __asm__("$16") = (u32)param_2;
    register u32 rs7 __asm__("$23") = (u32)param_3;
    register u32 rs4 __asm__("$20") = param_4;
    register u32 rs3 __asm__("$19");
    register u32 rs1 __asm__("$17");
    register u32 rs2 __asm__("$18");
    register u32 rs8 __asm__("$30");
    register u32 rs6 __asm__("$22");
    u8 *fr;   /* = $sp: the original frame layout, see above */
    u8 *ent;
    s32 i;
#define PIN_ALL() __asm__ volatile("" :: "r"(rs0), "r"(rs1), "r"(rs2), "r"(rs3), "r"(rs4), \
                                      "r"(rs5), "r"(rs6), "r"(rs7), "r"(rs8))
#define PIN_EARLY() __asm__ volatile("" :: "r"(rs0), "r"(rs3), "r"(rs4), "r"(rs5), "r"(rs7))
#define FR32(o) (*(u32 *)(fr + (o)))

    fr = (__typeof__(fr))__builtin_stack_address(); __asm__ volatile("" : "+r"(fr));   /* opaque $sp: no visible N($sp) for frame_parity */

    rs3 = 0;
    PIN_EARLY();
    tex_slot_set_base(2, 0);
    for (i = 0; i < 13; i++) {
        FR32(224 + i * 4) = 0;
    }
    for (; rs0 != 0; rs0 = *(u32 *)(rs0 + 8)) {
        FR32(224 + *(s8 *)(rs0 + 0x6E) * 4) = rs0;
    }
    *(u128 *)(fr + 176) = *(const u128 *)(rs5 + 0x40);
    PIN_EARLY();
    render_obj_init((void *)(rs5 + 0x10), (void *)FR32(228), (*(u8 *)(rs5 + 0xC6) == 1) ? 128 : 256);

    {
        u8 *desc = (u8 *)(ps2_gp + 0xA80 + ((u32)*(u16 *)(rs5 + 0xC0) - 10000) * 8);
        rs1 = desc[3];
        rs2 = desc[2];
        rs8 = (u32)(desc + 1);
        rs6 = (u32)(ps2_gp - 27248 + rs2 * 28);
    }
    rs0 = rs5 + 0x10;
    PIN_ALL();
    FR32(208) = car_table_get_tune_entry(*(u8 *)(rs6 + 12));
    PIN_ALL();
    FR32(212) = car_table_get_spec_entry(*(u8 *)(rs6 + 11));
    rs6 = *(u8 *)(*(u8 *)(rs8 + 2) + rs6 + 20);

    if (rs2 == 0x21) {
        PIN_ALL();
        car_build_attach_desc((void *)rs0, fr + 224, 0, fr + 288);
        PIN_ALL();
        rs3 = car_attach_mesh_create(fr + 288);
    }
    if (rs2 == 0x23) {
        FR32(444) = rs4;
        PIN_ALL();
        car_build_body_desc_b((void *)rs0, fr + 224, rs2, fr + 320);
        /* original: s3/s1 are stored in the delay slots after the builder call; s4 before */
        FR32(448) = rs3; FR32(452) = rs1;
        PIN_ALL();
        FR32(160) = (u32)car_mesh_anim_create(fr + 320);
    } else if (rs2 == 0x1F) {
        FR32(636) = rs4;
        PIN_ALL();
        car_build_body_desc_b((void *)rs0, fr + 224, rs2, fr + 512);
        /* original: s3/s1 are stored in the delay slots after the builder call; s4 before */
        FR32(640) = rs3; FR32(644) = rs1;
        PIN_ALL();
        FR32(160) = (u32)car_mesh_anim_create(fr + 512);
    } else if (rs1 == 2 || rs1 == 1) {
        FR32(972) = rs4;
        PIN_ALL();
        car_build_body_desc_a((void *)rs0, fr + 224, rs2, fr + 848);
        /* original: s3/s1 are stored in the delay slots after the builder call; s4 before */
        FR32(976) = rs3; FR32(980) = rs1;
        PIN_ALL();
        FR32(160) = (u32)car_mesh_ext_create(fr + 848);
    } else if (rs1 == 0) {
        FR32(828) = rs4;
        PIN_ALL();
        car_build_chassis_desc((void *)rs0, fr + 224, rs2, fr + 704);
        /* original: s3/s1 are stored in the delay slots after the builder call; s4 before */
        FR32(832) = rs3; FR32(836) = rs1;
        PIN_ALL();
        FR32(160) = (u32)car_mesh_create(fr + 704);
    }
    /* (no builder matched: the original leaves sp+160 stale and uses it as is) */
    FR32(164) = rs5 + 0xB4;
    FR32(204) = rs5;
    if (*(u32 *)(FR32(160) + 0x1B0) != 0) {
        FR32(192) = ps2_gp - 25744 + (rs6 << 5);
    } else {
        FR32(192) = 0;
    }
    PIN_ALL();
    ent = (u8 *)car_create(fr + 160);
    *(u8 **)(rs5 + 0xA8) = ent;

    {
        u8 *ec = *(u8 **)(ent + 0x0C);
        const f32 *b, *c;
        f32 *o;
        *(u128 *)(ec + 0xC0) = *(const u128 *)rs7;
        *(u128 *)(ec + 0xB0) = *(const u128 *)(*(u8 **)(ent + 0x10) + 0x120);
        /* vopmula/vopmsub: ec+0xA0 = cross(ec+0xB0, ec+0xC0), w = 0 */
        b = (const f32 *)(ec + 0xB0);
        c = (const f32 *)(ec + 0xC0);
        o = (f32 *)(ec + 0xA0);
        {
            f32 x = b[1] * c[2] - c[1] * b[2];
            f32 y = b[2] * c[0] - c[2] * b[0];
            f32 z = b[0] * c[1] - c[0] * b[1];
            o[0] = x;
            o[1] = y;
            o[2] = z;
            o[3] = 0.0f;
        }
    }
    /* callers (0017EBD0, 00175790) use the returned object */
    return ent;
}
