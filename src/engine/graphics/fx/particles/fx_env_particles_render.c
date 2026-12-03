/* @orig func_001BBD60 0x001BBD60 */
#include "ps2types.h"

/*
 * func_001BBD60 (address 0x001BBD60)
 *
 * Matrix transforms and particle/effect generation based on camera and target state.
 * Contains VU0/COP2 matrix multiplication, vector math, random variations, and effect queueing.
 */

extern s32 math_rand_next_a(void); /* func_00127ED0 */
extern f32 acosf(f32); /* func_00116130 */
extern void fx_glare_render(f32, f32, f32, void *); /* func_001BB8F0 */

extern void *g_scene_mgr; /* D_001EB0A8 */
extern u8 *D_001ED120;
extern u8 *D_001F4A90;

typedef struct {
    f32 x, y, z, w;
} Vec4;

typedef struct {
    Vec4 row[4];
} Mat4;

typedef struct {
    Vec4 col0;     /* +0x00 */
    Vec4 col1;     /* +0x10 */
    f32 scale;     /* +0x20 */
    f32 sizeX;     /* +0x24 */
    f32 sizeY;     /* +0x28 */
    f32 rot;       /* +0x2C */
    u32 pad30;     /* +0x30 */
    u8 flag0;      /* +0x34 */
    u8 flag1;      /* +0x35 */
    u8 pad36[10];  /* +0x36..+0x3F */
} ParticleDef;

typedef struct {
    u32 transform[4]; /* +0x00 */
    u32 color0;       /* +0x10 */
    u32 color1;       /* +0x14 */
    f32 sizeX;        /* +0x18 */
    f32 sizeY;        /* +0x1C */
    f32 rot;          /* +0x20 */
    u8 flag0;         /* +0x24 */
    u8 flag1;         /* +0x25 */
    u8 flag2;         /* +0x26 */
    u8 pad[9];        /* +0x27..+0x2F */
} EffectEntry;

_Static_assert(sizeof(ParticleDef) == 0x40, "ParticleDef size");
_Static_assert(__builtin_offsetof(ParticleDef, flag0) == 0x34, "ParticleDef.flag0");
_Static_assert(__builtin_offsetof(ParticleDef, flag1) == 0x35, "ParticleDef.flag1");
_Static_assert(sizeof(EffectEntry) == 0x30, "EffectEntry size");
_Static_assert(__builtin_offsetof(EffectEntry, flag0) == 0x24, "EffectEntry.flag0");
_Static_assert(__builtin_offsetof(EffectEntry, flag1) == 0x25, "EffectEntry.flag1");
_Static_assert(__builtin_offsetof(EffectEntry, flag2) == 0x26, "EffectEntry.flag2");

static inline f32 get_rand_float(f32 div) {
    u32 r = (u32)math_rand_next_a();
    u32 val = (r & 0x007fffff) | 0x3f800000;
    f32 f = *(f32 *)&val - 1.0f;
    return ((f - 0.5f) / div) + 1.0f;
}

static inline u32 pack_color(f32 r, f32 g, f32 b, f32 a) {
    u32 ur = (u32)(s32)(r * 255.0f) & 0xff;
    u32 ug = (u32)(s32)(g * 255.0f) & 0xff;
    u32 ub = (u32)(s32)(b * 255.0f) & 0xff;
    u32 ua = (u32)(s32)(a * 255.0f);
    return ur | (ug << 8) | (ub << 16) | (ua << 25);
}

static inline f32 clamp_1(f32 val) {
    return (val <= 1.0f) ? val : 1.0f;
}

static inline void transform_vec(Vec4 *out, const Mat4 *m, const Vec4 *v) {
    out->x = m->row[0].x * v->x + m->row[1].x * v->y + m->row[2].x * v->z + m->row[3].x * v->w;
    out->y = m->row[0].y * v->x + m->row[1].y * v->y + m->row[2].y * v->z + m->row[3].y * v->w;
    out->z = m->row[0].z * v->x + m->row[1].z * v->y + m->row[2].z * v->z + m->row[3].z * v->w;
    out->w = m->row[0].w * v->x + m->row[1].w * v->y + m->row[2].w * v->z + m->row[3].w * v->w;
}

void fx_env_particles_render(void) {
    u8 *gp99b8_val;
    u8 *cam_ctx;
    u8 *obj_base;
    s32 obj_idx;
    Vec4 transformed_pos;
    f32 dist_z;
    f32 diff_x, diff_y;
    f32 base_x, base_y;
    f32 param_t;
    f32 factor_len;
    f32 abs_dx, abs_dy;
    f32 angle;
    f32 scaled_dx, scaled_dy;
    f32 bound;
    f32 intensity;
    f32 alpha_scale;
    f32 eff_dist;
    s32 i;

    gp99b8_val = *(u8 **)((u8 *)g_scene_mgr + 4);
    cam_ctx = *(u8 **)gp99b8_val;
    obj_idx = *(s32 *)(gp99b8_val + 0x1194);
    obj_base = &D_001ED120[obj_idx * 0x100 + 0x1980];

    transform_vec(&transformed_pos, (const Mat4 *)(cam_ctx + 0x180), (const Vec4 *)D_001ED120);
    dist_z = transformed_pos.z;

    if (dist_z < 0.0f) {
        return;
    }

    base_x = *(f32 *)(cam_ctx + 0x450);
    base_y = *(f32 *)(cam_ctx + 0x454);
    diff_x = (*(f32 *)(obj_base + 0xb4) - base_x) / base_x;
    diff_y = (*(f32 *)(obj_base + 0xb8) - base_y) / base_y;
    param_t = (*(f32 *)(obj_base + 0xbc) + *(f32 *)(obj_base + 0xc0)) * 0.5f;

    factor_len = 0.0f;
    abs_dx = (diff_x < 0.0f) ? -diff_x : diff_x;
    abs_dy = (diff_y < 0.0f) ? -diff_y : diff_y;

    if (diff_x >= -1.0f && diff_y >= -1.0f && diff_x <= 1.0f && diff_y <= 1.0f) {
        if (abs_dx < abs_dy) {
            factor_len = 1.0f - abs_dy;
        } else {
            factor_len = 1.0f - abs_dx;
        }
    }

    angle = acosf(diff_x / __builtin_sqrtf(diff_x * diff_x + diff_y * diff_y));
    if (diff_y < 0.0f) {
        angle = 6.2831855f - angle;
    }

    scaled_dx = diff_x * *(f32 *)(cam_ctx + 0x4b8);
    scaled_dy = diff_y * *(f32 *)(cam_ctx + 0x4bc);

    u8 sel_byte = D_001ED120[0x192c];
    bound = *(f32 *)(&D_001ED120[0x1938 + sel_byte * 4]);

    f32 abs_sdx = (scaled_dx < 0.0f) ? -scaled_dx : scaled_dx;
    f32 abs_sdy = (scaled_dy < 0.0f) ? -scaled_dy : scaled_dy;

    if (abs_sdx - bound > 1.0f) {
        return;
    }
    if (abs_sdy - bound > 1.0f) {
        return;
    }

    intensity = factor_len * (*(f32 *)&D_001ED120[0x1934] * param_t);
    eff_dist = dist_z + -200.0f;
    alpha_scale = (intensity <= 0.3f) ? intensity : 0.3f;

    if (alpha_scale != 0.0f) {
        u8 *grp_a = *(u8 **)&D_001ED120[0x1928] + sel_byte * 0xb50;
        s32 count_a = *(s32 *)(grp_a + 0xb40);
        ParticleDef *part = (ParticleDef *)grp_a;

        for (i = 0; i < count_a; i++, part++) {
            Vec4 in_pos, out_pos;
            Vec4 c0, c1;

            if (part->flag0 == 0) {
                in_pos.x = eff_dist * (part->scale * scaled_dx);
                in_pos.y = eff_dist * (part->scale * scaled_dy);
                in_pos.z = eff_dist;
                in_pos.w = 1.0f;
            } else {
                in_pos.x = part->scale * scaled_dx;
                in_pos.y = part->scale * scaled_dy;
                in_pos.z = 1.0f;
                in_pos.w = 1.0f;
            }

            transform_vec(&out_pos, (const Mat4 *)(cam_ctx + 0x2c0), &in_pos);

            const Vec4 *mod_color = (const Vec4 *)(D_001ED120 + 0x10);
            c0.x = part->col0.x * alpha_scale * mod_color->x;
            c0.y = part->col0.y * alpha_scale * mod_color->y;
            c0.z = part->col0.z * alpha_scale * mod_color->z;
            c0.w = part->col0.w * alpha_scale * mod_color->w;

            c1.x = part->col1.x * alpha_scale * mod_color->x;
            c1.y = part->col1.y * alpha_scale * mod_color->y;
            c1.z = part->col1.z * alpha_scale * mod_color->z;
            c1.w = part->col1.w * alpha_scale * mod_color->w;

            s32 queue_count = *(s32 *)(D_001F4A90 + 0x1e00);
            if (queue_count < 0xa0) {
                *(s32 *)(D_001F4A90 + 0x1e00) = queue_count + 1;
                EffectEntry *entry = (EffectEntry *)(D_001F4A90 + queue_count * 0x30);

                entry->color0 = pack_color(clamp_1(c0.x), clamp_1(c0.y), clamp_1(c0.z), clamp_1(c0.w));
                entry->color1 = pack_color(clamp_1(c1.x), clamp_1(c1.y), clamp_1(c1.z), clamp_1(c1.w));

                *(Vec4 *)entry->transform = out_pos;

                if (part->flag0 == 0) {
                    entry->sizeX = part->sizeX * eff_dist;
                    entry->sizeY = part->sizeY * eff_dist;
                    entry->rot = part->rot + angle;
                    entry->flag0 = 0;
                } else {
                    entry->sizeX = part->sizeX;
                    entry->sizeY = part->sizeY;
                    entry->rot = part->rot + angle;
                    entry->flag0 = 1;
                }
                entry->flag1 = part->flag1;
                entry->flag2 = 0;
            }
        }
    }

    u8 *grp_b = *(u8 **)&D_001ED120[0x1920] + sel_byte * 0x90;
    s32 count_b = *(s32 *)(grp_b + 0x80);
    ParticleDef *part_b = (ParticleDef *)grp_b;

    for (i = 0; i < count_b; i++, part_b++) {
        f32 rand1 = get_rand_float(20.0f);
        f32 rand2 = get_rand_float(20.0f);
        Vec4 in_pos, out_pos;
        Vec4 c0, c1;

        in_pos.x = eff_dist * (part_b->scale * scaled_dx);
        in_pos.y = eff_dist * (part_b->scale * scaled_dy);
        in_pos.z = eff_dist;
        in_pos.w = 1.0f;

        transform_vec(&out_pos, (const Mat4 *)(cam_ctx + 0x2c0), &in_pos);

        const Vec4 *mod_color = (const Vec4 *)(D_001ED120 + 0x10);
        c0.x = part_b->col0.x * mod_color->x;
        c0.y = part_b->col0.y * mod_color->y;
        c0.z = part_b->col0.z * mod_color->z;
        c0.w = part_b->col0.w * mod_color->w;

        c1.x = part_b->col1.x * mod_color->x;
        c1.y = part_b->col1.y * mod_color->y;
        c1.z = part_b->col1.z * mod_color->z;
        c1.w = part_b->col1.w * mod_color->w;

        s32 queue_count = *(s32 *)(D_001F4A90 + 0x1e00);
        if (queue_count < 0xa0) {
            *(s32 *)(D_001F4A90 + 0x1e00) = queue_count + 1;
            EffectEntry *entry = (EffectEntry *)(D_001F4A90 + queue_count * 0x30);

            entry->color0 = pack_color(clamp_1(c0.x), clamp_1(c0.y), clamp_1(c0.z), clamp_1(c0.w));
            entry->color1 = pack_color(clamp_1(c1.x), clamp_1(c1.y), clamp_1(c1.z), clamp_1(c1.w));

            *(Vec4 *)entry->transform = out_pos;

            entry->sizeX = rand1 * (part_b->sizeX * eff_dist);
            entry->sizeY = rand2 * (part_b->sizeY * eff_dist);
            entry->rot = part_b->rot;
            entry->flag0 = 0;
            entry->flag1 = part_b->flag1;
            entry->flag2 = 0;
        }
    }

    f32 scale_factor = *(f32 *)&D_001ED120[0x1934] * param_t;
    u8 *grp_c = *(u8 **)&D_001ED120[0x1924] + sel_byte * 0x190;
    f32 factor_c = factor_len;
    if (factor_c > 0.1f) {
        factor_c = 1.0f;
    } else {
        factor_c = factor_c / 0.1f;
    }

    f32 eff_intensity = factor_c * scale_factor;
    if (eff_intensity != 0.0f && param_t != 0.0f) {
        s32 count_c = *(s32 *)(grp_c + 0x180);
        ParticleDef *part_c = (ParticleDef *)grp_c;

        for (i = 0; i < count_c; i++, part_c++) {
            f32 rand1 = get_rand_float(6.0f);
            f32 rand2 = get_rand_float(6.0f);
            Vec4 in_pos, out_pos;
            Vec4 c0, c1;

            in_pos.x = part_c->scale * scaled_dx;
            in_pos.y = part_c->scale * scaled_dy;
            in_pos.z = 1.0f;
            in_pos.w = 1.0f;

            transform_vec(&out_pos, (const Mat4 *)(cam_ctx + 0x2c0), &in_pos);

            const Vec4 *mod_color = (const Vec4 *)(D_001ED120 + 0x10);
            c0.x = part_c->col0.x * eff_intensity * mod_color->x;
            c0.y = part_c->col0.y * eff_intensity * mod_color->y;
            c0.z = part_c->col0.z * eff_intensity * mod_color->z;
            c0.w = part_c->col0.w * eff_intensity * mod_color->w;

            c1.x = part_c->col1.x * eff_intensity * mod_color->x;
            c1.y = part_c->col1.y * eff_intensity * mod_color->y;
            c1.z = part_c->col1.z * eff_intensity * mod_color->z;
            c1.w = part_c->col1.w * eff_intensity * mod_color->w;

            s32 queue_count = *(s32 *)(D_001F4A90 + 0x1e00);
            if (queue_count < 0xa0) {
                *(s32 *)(D_001F4A90 + 0x1e00) = queue_count + 1;
                EffectEntry *entry = (EffectEntry *)(D_001F4A90 + queue_count * 0x30);

                entry->color0 = pack_color(clamp_1(c0.x), clamp_1(c0.y), clamp_1(c0.z), clamp_1(c0.w));
                entry->color1 = pack_color(clamp_1(c1.x), clamp_1(c1.y), clamp_1(c1.z), clamp_1(c1.w));

                *(Vec4 *)entry->transform = out_pos;

                entry->sizeX = rand1 * (part_c->sizeX * param_t);
                entry->sizeY = rand2 * (part_c->sizeY * param_t);
                entry->rot = part_c->rot + angle;
                entry->flag0 = 1;
                entry->flag1 = part_c->flag1;
                entry->flag2 = 0;
            }
        }

        fx_glare_render( factor_len * scale_factor, 0.5f * (1.0f + diff_x), 0.5f * (1.0f + diff_y), &D_001ED120[0x10]);
    }
}
