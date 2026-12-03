/* @orig func_0014A630 0x0014A630 */
#include "ps2types.h"

extern void *heap_alloc(s32, s32, s32);
extern void heap_free(void *);
extern void render_obj_init(void *, s32, s32);
extern void func_0014A590(void *arg0);
extern void func_0014A580(void *arg0);
extern void phys_obj_free_owned_res(void *ref);
extern void *phys_cyl_collider_create(s32 *);
extern void *phys_sphere_collider_create(s32 *);
extern void *phys_box_collider_create(s32 *);
extern void *phys_body_create_sphere(void *param1);
extern void *phys_body_create_cylinder(s32 *);
extern void *phys_body_create_box(s32 *);
extern void phys_collider_query_ground(void *, s32 *);
extern void phys_body_destroy(void *obj);
extern s32 phys_obj_update(f32 arg0, u8 *arg1);
extern void phys_body_init_surface_state(void *obj, s32 flag);

/* Indirect call of the object's hook with $f12 = f, $a0 = p0, $a1 = p1: an EABI function pointer typed
   (f32, void *, void *) passes exactly those registers. */
typedef void (*hook_f_pp)(f32 f, void *p0, void *p1);
static inline void call_eabi_f_pp(void *fn, f32 f, void *p0, void *p1)
{
    ((hook_f_pp)fn)(f, p0, p1);
}

/* The original never touches s6..s8 / $f20+ (callees spill whatever they hold). */
register u32 __res_s6 __asm__("$22");
register u32 __res_s7 __asm__("$23");
register u32 __res_s8 __asm__("$30");
register f32 __res_f20 __asm__("$f20");
register f32 __res_f21 __asm__("$f21");
register f32 __res_f22 __asm__("$f22");
register f32 __res_f23 __asm__("$f23");
register f32 __res_f24 __asm__("$f24");
register f32 __res_f25 __asm__("$f25");
register f32 __res_f26 __asm__("$f26");
register f32 __res_f27 __asm__("$f27");
register f32 __res_f28 __asm__("$f28");
register f32 __res_f29 __asm__("$f29");
register f32 __res_f30 __asm__("$f30");
register f32 __res_f31 __asm__("$f31");

/*
 * func_0014A630: creates a collision/physics object (0x50 bytes) from a descriptor: a shape (box 0, cylinder 1,
 * sphere 2 via 0014FE00 / 0014DE10 / 0014D640), a body (00149710 / 00149340 / 00148FB0), the transform hooks,
 * then initialises it (callback +4 via the sub object, 00148010).
 *
 * Stack/register fidelity: the shape/body descriptions are the original's fixed frame slots (partly unwritten,
 * read by the builders): sphere sp+112, box sp+272, cylinder sp+560, body descs sp+736 / sp+800 / sp+864, temp
 * vector sp+928. This C frame holds only register saves (< 112 bytes) and frame_parity grows it to 944 at the
 * top, so they are built in place. Callee-saved registers hold the original's values at every call:
 *   s5 = desc, s0 = shape buffer -> obj[4], s1 = obj, s4 = sub, s3 = mesh (desc[0] or allocated), s2 = allocated mesh.
 */
void *phys_obj_create(s32 *arg0) {
    register s32 *rs5 __asm__("$21") = arg0;
    register s32 *rs0 __asm__("$16");       /* buf */
    register u32 *rs1 __asm__("$17");       /* obj */
    register s32 *rs4 __asm__("$20");       /* sub */
    register u32 rs3 __asm__("$19");        /* mesh */
    register u32 rs2 __asm__("$18");        /* allocated mesh */
    u8 *fr;
    s32 *buf;
    s32 *geom;
    f32 *pos_ptr;
    s32 *ext_ptr;
    s8 type;
#define PIN() __asm__ volatile("" :: "r"(rs0), "r"(rs1), "r"(rs2), "r"(rs3), "r"(rs4), "r"(rs5))
#define PIN05() __asm__ volatile("" :: "r"(rs0), "r"(rs5))
#define PIN015() __asm__ volatile("" :: "r"(rs0), "r"(rs1), "r"(rs5))
#define F(p, i) (((f32 *)(p))[i])

    fr = (__typeof__(fr))__builtin_stack_address(); __asm__ volatile("" : "+r"(fr));   /* opaque $sp: no visible N($sp) for frame_parity */

    type = (s8)rs5[8];
    if (type == 2) {
        rs0 = (s32 *)(fr + 112);
    } else if (type == 1) {
        rs0 = (s32 *)(fr + 560);
    } else if (type == 0) {
        rs0 = (s32 *)(fr + 272);
    } else {
        return (void *)0;
    }
    buf = rs0;

    PIN05();
    rs1 = (u32 *)heap_alloc(0x50, 2, 0x40);
    if (rs1 == (u32 *)0) {
        return (void *)0;
    }
    rs1[0x13] = 0;
    rs1[0x0D] = rs5[0x14];
    rs1[0x11] = 0;
    rs1[0x0E] = rs5[0x15];
    rs1[0x10] = 0;
    rs1[0x12] = 0;

    PIN015();
    rs4 = (s32 *)heap_alloc(0x14, 2, 0x40);
    if (rs4 == (s32 *)0) {
        PIN015();
        heap_free(rs1);
        return (void *)0;
    }
    rs4[4] = 0;

    rs3 = (u32)rs5[0];
    rs2 = 0;
    if (rs3 == 0) {
        PIN();
        rs3 = (u32)heap_alloc(0x90, 2, 0x40);
        rs2 = rs3;
        if (rs3 == 0) {
            PIN();
            heap_free(rs1);
            PIN();
            heap_free(rs4);
            return (void *)0;
        }
        rs4[4] |= 1;
        PIN();
        render_obj_init((void *)rs3, rs5[1], rs5[0x16]);
    }

    rs4[0] = (s32)rs3;
    rs4[1] = (s32)&func_0014A590;
    rs4[2] = (s32)&func_0014A580;
    rs4[3] = (s32)&phys_obj_free_owned_res;
    rs1[5] = (u32)rs4;

    buf[0] = rs5[2];
    buf[0x1C] = 7;

    geom = *(s32 **)(*(s32 *)rs1[5] + 0x70);
    if ((*(u32 *)((u8 *)geom + 0x64) & 1) == 0) {
        pos_ptr = (f32 *)((u8 *)geom + 0x30);
        ext_ptr = (s32 *)((u8 *)geom + 0x40);
    } else {
        u8 *off_geom = (u8 *)geom + (u32)*((u8 *)geom + 0x6F) * 0x10;
        pos_ptr = (f32 *)(off_geom + 0x70);
        ext_ptr = (s32 *)(off_geom + 0x80);
    }
    buf[0x0E] = ext_ptr[0];
    buf[0x0F] = ext_ptr[1];
    buf[0x10] = ext_ptr[2];
    *(u128 *)(buf + 4) = *(const u128 *)pos_ptr;
    if (F(buf, 0x0E) < 0.00625f) buf[0x0E] = 0x3BCCCCCD;
    if (F(buf, 0x0F) < 0.00625f) buf[0x0F] = 0x3BCCCCCD;
    if (F(buf, 0x10) < 0.00625f) buf[0x10] = 0x3BCCCCCD;

    F(buf, 8) = pos_ptr[0] - F(buf, 0x0E);
    F(buf, 9) = pos_ptr[0] + F(buf, 0x0E);
    F(buf, 10) = pos_ptr[1] - F(buf, 0x0F);
    F(buf, 11) = pos_ptr[1] + F(buf, 0x0F);
    F(buf, 12) = pos_ptr[2] - F(buf, 0x10);
    F(buf, 13) = pos_ptr[2] + F(buf, 0x10);

    F(buf, 0x1D) = 2.0f * F(rs5, 0x12);
    buf[0x1E] = rs5[0x13];
    buf[0x1F] = buf[0x1D];
    buf[0x20] = 0x42960000;                 /* 75.0 */
    F(buf, 0x21) = F(buf, 0x1E) / 4.0f;
    buf[0x22] = 0x3E800000;                 /* 0.25 */
    buf[0x23] = buf[0x1D];
    buf[0x24] = 0x42960000;
    buf[0x25] = buf[0x1E];
    buf[0x26] = 0x3E800000;

    type = (s8)rs5[8];
    if (type == 2) {
        f32 dx = __builtin_fabsf(F(buf, 9) - F(buf, 8)) / 2.0f;
        f32 dy = __builtin_fabsf(F(buf, 11) - F(buf, 10)) / 2.0f;
        f32 dz = __builtin_fabsf(F(buf, 13) - F(buf, 12)) / 2.0f;
        if (dx <= dy) dy = dx;
        if (dy <= dz) dz = dy;
        F(fr, 268 / 4) = dz;                /* buf2[39] */
        PIN();
        rs1[4] = (u32)phys_cyl_collider_create((s32 *)(fr + 112));
    } else if (type == 1) {
        s32 *b1 = (s32 *)(fr + 560);
        b1[39] = buf[9];
        b1[40] = buf[10];
        b1[41] = buf[11];
        PIN();
        rs1[4] = (u32)phys_sphere_collider_create(b1);
    } else if (type == 0) {
        s32 *b0 = (s32 *)(fr + 272);
        static const u8 idx[8][3] = { {9, 11, 13}, {8, 11, 13}, {8, 10, 13}, {9, 10, 13},
                                      {8, 10, 12}, {9, 10, 12}, {9, 11, 12}, {8, 11, 12} };
        s32 v;
        for (v = 0; v < 8; v++) {
            b0[40 + v * 4 + 0] = buf[idx[v][0]];
            b0[40 + v * 4 + 1] = buf[idx[v][1]];
            b0[40 + v * 4 + 2] = buf[idx[v][2]];
            b0[40 + v * 4 + 3] = 0x3F800000;
        }
        PIN();
        rs1[4] = (u32)phys_box_collider_create(b0);
    }

    if (rs1[4] == 0) {
        PIN();
        heap_free(rs1);
        PIN();
        heap_free(rs4);
        if (rs2 != 0) {
            PIN();
            heap_free((void *)rs2);
        }
        return (void *)0;
    }

    type = (s8)rs5[8];
    if (type == 0) {
        s32 *p0 = (s32 *)(fr + 736);
        p0[5] = 0;
        p0[3] = 0;
        p0[0] = rs5[0x10];
        p0[1] = 0x41BA3B39;
        p0[2] = rs5[0x11];
        *(u128 *)(p0 + 8) = *(const u128 *)(buf + 4);
        p0[12] = (s32)(buf + 4);
        p0[4] = 0x3F800000;
        PIN();
        rs1[3] = (u32)phys_body_create_box(p0);
    } else if (type == 1) {
        s32 *p1 = (s32 *)(fr + 800);
        p1[5] = 0;
        p1[3] = 0;
        p1[0] = rs5[0x10];
        p1[1] = 0x41BA3B39;
        p1[2] = rs5[0x11];
        *(u128 *)(p1 + 8) = *(const u128 *)(buf + 4);
        p1[12] = *(s32 *)(fr + 716);
        p1[13] = *(s32 *)(fr + 720);
        p1[14] = *(s32 *)(fr + 724);
        p1[4] = 0x3F800000;
        PIN();
        rs1[3] = (u32)phys_body_create_cylinder(p1);
    } else if (type == 2) {
        s32 *p2 = (s32 *)(fr + 864);
        p2[5] = 0;
        p2[3] = 0;
        p2[0] = rs5[0x10];
        p2[1] = 0x41BA3B39;
        p2[2] = rs5[0x11];
        *(u128 *)(p2 + 8) = *(const u128 *)(buf + 4);
        p2[12] = *(s32 *)(fr + 268);
        p2[4] = 0x3F800000;
        PIN();
        rs1[3] = (u32)phys_body_create_sphere(p2);
    }

    rs0 = (s32 *)rs1[4];
    if (rs1[3] == 0) {
        PIN();
        heap_free(rs1);
        PIN();
        heap_free(rs4);
        if (rs2 != 0) {
            PIN();
            heap_free((void *)rs2);
        }
        if (rs0 != 0) {
            PIN();
            heap_free(rs0);
        }
        return (void *)0;
    }

    if (rs5[0] != 0) {
        u128 *src = (u128 *)rs5[0];
        u128 *dst = (u128 *)(rs1[3] + 0xA0);
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
    }
    PIN();
    phys_collider_query_ground((void *)rs1[4], rs5 + 4);
    *(u128 *)(rs1[3] + 0xD0) = *(const u128 *)(rs5 + 4);

    rs1[1] = (u32)&phys_body_destroy;
    rs1[2] = (u32)&phys_obj_update;
    rs1[0] = 0;
    PIN();
    call_eabi_f_pp((void *)*(u32 *)(rs1[5] + 4), 0.0f, rs1, (void *)rs1[5]);

    /* temp (sp+928) = (obj3+0xE0) + (obj3+0xF0), w = 1; obj3+0x100 = M(obj3+0xA0) * temp (vmula/vmadd chain) */
    {
        u8 *o3 = (u8 *)rs1[3];
        f32 *t = (f32 *)(fr + 928);
        const f32 *m = (const f32 *)(o3 + 0xA0);
        f32 *out = (f32 *)(o3 + 0x100);
        s32 k;
        for (k = 0; k < 4; k++) {
            t[k] = F(o3 + 0xE0, k) + F(o3 + 0xF0, k);
        }
        t[3] = 1.0f;
        ps2_vmul_mat4x4_v4(out, m, t);
    }

    PIN();
    phys_body_init_surface_state(rs1, 0);
    rs1[7] |= 0x22000000;
    return rs1;
}
