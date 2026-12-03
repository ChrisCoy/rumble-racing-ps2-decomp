/* @orig func_001513C0 0x001513C0 */
#include "ps2types.h"

typedef struct Vec4 {
    f32 x, y, z, w;
} Vec4;

typedef struct Matrix4x4 {
    Vec4 row[4];
} Matrix4x4;

typedef struct SubObj {
    u8 pad_00[0x10];
    Vec4 pos;          /* 0x10 */
    u8 pad_20[0x30];
    Vec4 extents;      /* 0x50 */
    s32 axis_idx;      /* 0x60 */
    u8 pad_64[0x84];
    u8 flag_e4;        /* 0x1e4 */
} SubObj;

typedef struct CollTransform {
    u8 pad_00[0x50];
    Vec4 vel;          /* 0x50 */
    u8 pad_60[0x40];
    Matrix4x4 mat;     /* 0xa0 */
    u8 pad_e0[0x64];
    u32 flags;         /* 0x144 */
} CollTransform;

typedef struct CollObject {
    u8 pad_00[0x0c];
    CollTransform *transform; /* 0x0c */
    SubObj *sub;             /* 0x10 */
} CollObject;

extern s32 phys_ray_intersect_box(void *a0, void *a1, void *a2, void *a3, void *t0);

static inline Vec4 mat_mul_vec(const Matrix4x4 *m, const Vec4 *v) {
    Vec4 out;
    out.x = m->row[0].x * v->x + m->row[1].x * v->y + m->row[2].x * v->z + m->row[3].x * v->w;
    out.y = m->row[0].y * v->x + m->row[1].y * v->y + m->row[2].y * v->z + m->row[3].y * v->w;
    out.z = m->row[0].z * v->x + m->row[1].z * v->y + m->row[2].z * v->z + m->row[3].z * v->w;
    out.w = m->row[0].w * v->x + m->row[1].w * v->y + m->row[2].w * v->z + m->row[3].w * v->w;
    return out;
}

static inline Vec4 mat_mul_transpose_dir(const Matrix4x4 *m, const Vec4 *v) {
    Vec4 out;
    out.x = m->row[0].x * v->x + m->row[0].y * v->y + m->row[0].z * v->z;
    out.y = m->row[1].x * v->x + m->row[1].y * v->y + m->row[1].z * v->z;
    out.z = m->row[2].x * v->x + m->row[2].y * v->y + m->row[2].z * v->z;
    out.w = v->w;   /* vcallms 0x160 passes v.w through */
    return out;
}

/*
 * func_001513C0:
 * Performs narrowphase collision detection and contact point / normal
 * generation between two oriented bounding volume collision objects.
 */
s32 phys_collide_box_box(CollObject *obj1, Vec4 *out_p1, Vec4 *out_dir1, Vec4 *out_sep,
                  CollObject *obj2, Vec4 *out_p2, Vec4 *out_dir2, Vec4 *out_normal) {
    f32 min_dist_sq;
    SubObj *sub1;
    SubObj *sub2;
    CollTransform *trans1;
    CollTransform *trans2;
    Vec4 world_pos1;
    Vec4 world_pos2;
    f32 ext1[4];
    f32 neg_ext1[4];
    f32 ext2[4];
    f32 neg_ext2[4];
    Vec4 pts1[3];
    Vec4 pts2[3];
    Vec4 diff_grid[3][3];
    f32 dist_sq_grid[3][3];
    s32 best_i;
    s32 best_j;
    s32 i, j;
    s32 axis1, axis2;
    Vec4 test_vec;
    Vec4 temp_v;
    Vec4 sep;
    f32 dot;
    f32 len;

    min_dist_sq = 1e21f;
    sub1 = obj1->sub;
    trans1 = obj1->transform;
    trans2 = obj2->transform;
    sub2 = obj2->sub;

    best_i = 0;
    best_j = 0;

    /* Transform sub-object positions to world space */
    world_pos1 = mat_mul_vec(&trans1->mat, &sub1->pos);
    world_pos2 = mat_mul_vec(&trans2->mat, &sub2->pos);

    ext1[0] = sub1->extents.x;
    ext1[1] = sub1->extents.y;
    ext1[2] = sub1->extents.z;
    ext1[3] = sub1->extents.w;
    neg_ext1[0] = -ext1[0];
    neg_ext1[1] = -ext1[1];
    neg_ext1[2] = -ext1[2];
    neg_ext1[3] = -ext1[3];

    axis1 = sub1->axis_idx;
    pts1[0].x = world_pos1.x + trans1->mat.row[axis1].x * ext1[axis1];
    pts1[0].y = world_pos1.y + trans1->mat.row[axis1].y * ext1[axis1];
    pts1[0].z = world_pos1.z + trans1->mat.row[axis1].z * ext1[axis1];
    pts1[0].w = world_pos1.w + trans1->mat.row[axis1].w * ext1[axis1];

    pts1[1] = world_pos1;

    pts1[2].x = world_pos1.x + trans1->mat.row[axis1].x * neg_ext1[axis1];
    pts1[2].y = world_pos1.y + trans1->mat.row[axis1].y * neg_ext1[axis1];
    pts1[2].z = world_pos1.z + trans1->mat.row[axis1].z * neg_ext1[axis1];
    pts1[2].w = world_pos1.w + trans1->mat.row[axis1].w * neg_ext1[axis1];

    ext2[0] = sub2->extents.x;
    ext2[1] = sub2->extents.y;
    ext2[2] = sub2->extents.z;
    ext2[3] = sub2->extents.w;
    neg_ext2[0] = -ext2[0];
    neg_ext2[1] = -ext2[1];
    neg_ext2[2] = -ext2[2];
    neg_ext2[3] = -ext2[3];

    axis2 = sub2->axis_idx;
    pts2[0].x = world_pos2.x + trans2->mat.row[axis2].x * ext2[axis2];
    pts2[0].y = world_pos2.y + trans2->mat.row[axis2].y * ext2[axis2];
    pts2[0].z = world_pos2.z + trans2->mat.row[axis2].z * ext2[axis2];
    pts2[0].w = world_pos2.w + trans2->mat.row[axis2].w * ext2[axis2];

    pts2[1] = world_pos2;

    pts2[2].x = world_pos2.x + trans2->mat.row[axis2].x * neg_ext2[axis2];
    pts2[2].y = world_pos2.y + trans2->mat.row[axis2].y * neg_ext2[axis2];
    pts2[2].z = world_pos2.z + trans2->mat.row[axis2].z * neg_ext2[axis2];
    pts2[2].w = world_pos2.w + trans2->mat.row[axis2].w * neg_ext2[axis2];

    /* Find closest sample points between the two bounding representations */
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            diff_grid[i][j].x = pts2[j].x - pts1[i].x;
            diff_grid[i][j].y = pts2[j].y - pts1[i].y;
            diff_grid[i][j].z = pts2[j].z - pts1[i].z;
            diff_grid[i][j].w = pts2[j].w - pts1[i].w;

            dist_sq_grid[i][j] = diff_grid[i][j].x * diff_grid[i][j].x +
                                 diff_grid[i][j].y * diff_grid[i][j].y +
                                 diff_grid[i][j].z * diff_grid[i][j].z +
                                 diff_grid[i][j].w * diff_grid[i][j].w;

            if (dist_sq_grid[i][j] < min_dist_sq) {
                min_dist_sq = dist_sq_grid[i][j];
                best_i = i;
                best_j = j;
            }
        }
    }

    {
        static const f32 zero_vec[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        Vec4 hit_norm1, hit_norm2;
        const f32 *plane1 = (best_i == 0) ? ext1 : (best_i == 1 ? zero_vec : neg_ext1);
        const f32 *plane2 = (best_j == 0) ? ext2 : (best_j == 1 ? zero_vec : neg_ext2);

        test_vec = diff_grid[best_i][best_j];
        test_vec = mat_mul_transpose_dir(&trans1->mat, &test_vec);

        if (!phys_ray_intersect_box((u8 *)sub1 + 0x10, &test_vec, (void *)plane1, (u8 *)sub1 + 0x150, &hit_norm1)) {
            return 0;
        }

        diff_grid[best_i][best_j].x = -diff_grid[best_i][best_j].x;
        diff_grid[best_i][best_j].y = -diff_grid[best_i][best_j].y;
        diff_grid[best_i][best_j].z = -diff_grid[best_i][best_j].z;
        diff_grid[best_i][best_j].w = -diff_grid[best_i][best_j].w;

        test_vec = diff_grid[best_i][best_j];
        test_vec = mat_mul_transpose_dir(&trans2->mat, &test_vec);

        if (!phys_ray_intersect_box((u8 *)sub2 + 0x10, &test_vec, (void *)plane2, (u8 *)sub2 + 0x150, &hit_norm2)) {
            return 0;
        }

        /* Transform contact normals and positions (3x3 direction, preserve w) */
        out_p1->x = trans1->mat.row[0].x * ((Vec4 *)((u8 *)sub1 + 0x150))->x + trans1->mat.row[1].x * ((Vec4 *)((u8 *)sub1 + 0x150))->y + trans1->mat.row[2].x * ((Vec4 *)((u8 *)sub1 + 0x150))->z;
        out_p1->y = trans1->mat.row[0].y * ((Vec4 *)((u8 *)sub1 + 0x150))->x + trans1->mat.row[1].y * ((Vec4 *)((u8 *)sub1 + 0x150))->y + trans1->mat.row[2].y * ((Vec4 *)((u8 *)sub1 + 0x150))->z;
        out_p1->z = trans1->mat.row[0].z * ((Vec4 *)((u8 *)sub1 + 0x150))->x + trans1->mat.row[1].z * ((Vec4 *)((u8 *)sub1 + 0x150))->y + trans1->mat.row[2].z * ((Vec4 *)((u8 *)sub1 + 0x150))->z;
        out_p1->w = ((Vec4 *)((u8 *)sub1 + 0x150))->w;

        out_dir1->x = trans1->mat.row[0].x * hit_norm1.x + trans1->mat.row[1].x * hit_norm1.y + trans1->mat.row[2].x * hit_norm1.z;
        out_dir1->y = trans1->mat.row[0].y * hit_norm1.x + trans1->mat.row[1].y * hit_norm1.y + trans1->mat.row[2].y * hit_norm1.z;
        out_dir1->z = trans1->mat.row[0].z * hit_norm1.x + trans1->mat.row[1].z * hit_norm1.y + trans1->mat.row[2].z * hit_norm1.z;
        out_dir1->w = hit_norm1.w;

        out_p2->x = trans2->mat.row[0].x * ((Vec4 *)((u8 *)sub2 + 0x150))->x + trans2->mat.row[1].x * ((Vec4 *)((u8 *)sub2 + 0x150))->y + trans2->mat.row[2].x * ((Vec4 *)((u8 *)sub2 + 0x150))->z;
        out_p2->y = trans2->mat.row[0].y * ((Vec4 *)((u8 *)sub2 + 0x150))->x + trans2->mat.row[1].y * ((Vec4 *)((u8 *)sub2 + 0x150))->y + trans2->mat.row[2].y * ((Vec4 *)((u8 *)sub2 + 0x150))->z;
        out_p2->z = trans2->mat.row[0].z * ((Vec4 *)((u8 *)sub2 + 0x150))->x + trans2->mat.row[1].z * ((Vec4 *)((u8 *)sub2 + 0x150))->y + trans2->mat.row[2].z * ((Vec4 *)((u8 *)sub2 + 0x150))->z;
        out_p2->w = ((Vec4 *)((u8 *)sub2 + 0x150))->w;

        out_dir2->x = trans2->mat.row[0].x * hit_norm2.x + trans2->mat.row[1].x * hit_norm2.y + trans2->mat.row[2].x * hit_norm2.z;
        out_dir2->y = trans2->mat.row[0].y * hit_norm2.x + trans2->mat.row[1].y * hit_norm2.y + trans2->mat.row[2].y * hit_norm2.z;
        out_dir2->z = trans2->mat.row[0].z * hit_norm2.x + trans2->mat.row[1].z * hit_norm2.y + trans2->mat.row[2].z * hit_norm2.z;
        out_dir2->w = hit_norm2.w;
    }

    temp_v.x = out_p1->x + trans1->mat.row[3].x;
    temp_v.y = out_p1->y + trans1->mat.row[3].y;
    temp_v.z = out_p1->z + trans1->mat.row[3].z;
    temp_v.w = 1.0f;
    *(Vec4 *)((u8 *)sub1 + 0x160) = temp_v;

    temp_v.x = out_p2->x + trans2->mat.row[3].x;
    temp_v.y = out_p2->y + trans2->mat.row[3].y;
    temp_v.z = out_p2->z + trans2->mat.row[3].z;
    temp_v.w = 1.0f;
    *(Vec4 *)((u8 *)sub2 + 0x160) = temp_v;

    sep.x = (*(Vec4 *)((u8 *)sub2 + 0x160)).x - (*(Vec4 *)((u8 *)sub1 + 0x160)).x;
    sep.y = (*(Vec4 *)((u8 *)sub2 + 0x160)).y - (*(Vec4 *)((u8 *)sub1 + 0x160)).y;
    sep.z = (*(Vec4 *)((u8 *)sub2 + 0x160)).z - (*(Vec4 *)((u8 *)sub1 + 0x160)).z;
    sep.w = (*(Vec4 *)((u8 *)sub2 + 0x160)).w - (*(Vec4 *)((u8 *)sub1 + 0x160)).w;
    *out_sep = sep;

    dot = diff_grid[best_i][best_j].x * out_sep->x +
          diff_grid[best_i][best_j].y * out_sep->y +
          diff_grid[best_i][best_j].z * out_sep->z;

    if (dot <= 0.0f) {
        return 0;
    }

    if ((trans1->flags & 1) && !(trans2->flags & 1)) {
        out_normal->x = -out_sep->x;
        out_normal->y = -out_sep->y;
        out_normal->z = -out_sep->z;
        out_normal->w = out_sep->w;
        out_sep->x = 0.0f;
        out_sep->y = 0.0f;
        out_sep->z = 0.0f;
        out_sep->w = 0.0f;
    } else if (!(trans1->flags & 1) && (trans2->flags & 1)) {
        out_normal->x = 0.0f;
        out_normal->y = 0.0f;
        out_normal->z = 0.0f;
        out_normal->w = 0.0f;
    } else {
        out_sep->x *= 0.5f;
        out_sep->y *= 0.5f;
        out_sep->z *= 0.5f;
        out_sep->w = 0.0f;

        out_normal->x = -out_sep->x;
        out_normal->y = -out_sep->y;
        out_normal->z = -out_sep->z;
        out_normal->w = 0.0f;

        {
            /* the original ORs the 128-bit velocity words (so -0.0f counts as moving) */
            u64 v1lo = *(const u64 *)&trans1->vel, v1hi = *((const u64 *)&trans1->vel + 1);
            u64 v2lo = *(const u64 *)&trans2->vel, v2hi = *((const u64 *)&trans2->vel + 1);
            s32 moving1 = (v1lo | v1hi) != 0;
            s32 moving2 = (v2lo | v2hi) != 0;
            Vec4 *src = NULL;
            const Vec4 *vel = NULL;

            if (moving1 && !moving2) {
                src = out_sep;
                vel = &trans1->vel;
            } else if (!moving1 && moving2) {
                src = out_normal;
                vel = &trans2->vel;
            }
            if (src != NULL) {
                Vec4 norm;   /* left unset (stale in the original) when len <= 1e-6; then unused */
                len = ps2_sqrtf(src->x * src->x + src->y * src->y + src->z * src->z + src->w * src->w);
                if (!(len <= 1e-6f)) {
                    f32 inv_len = 1.0f / len;
                    norm.x = src->x * inv_len;
                    norm.y = src->y * inv_len;
                    norm.z = src->z * inv_len;
                    norm.w = src->w * inv_len;
                }
                if (!(len <= 0.001f)) {
                    f32 vdot = vel->x * norm.x + vel->y * norm.y + vel->z * norm.z + vel->w * norm.w;
                    if (vdot < 0.0f) {
                        Vec4 delta;
                        delta.x = norm.x * vdot;
                        delta.y = norm.y * vdot;
                        delta.z = norm.z * vdot;
                        delta.w = norm.w * vdot;

                        out_sep->x += delta.x;
                        out_sep->y += delta.y;
                        out_sep->z += delta.z;
                        out_sep->w += delta.w;

                        out_normal->x += delta.x;
                        out_normal->y += delta.y;
                        out_normal->z += delta.z;
                        out_normal->w += delta.w;
                    }
                }
            }
        }
    }

    /* Project outputs along contact directions (xyz dot, xyzw scale) */
    dot = (out_sep->x * out_dir2->x + out_sep->y * out_dir2->y) + out_sep->z * out_dir2->z;
    out_sep->x = out_dir2->x * dot;
    out_sep->y = out_dir2->y * dot;
    out_sep->z = out_dir2->z * dot;
    out_sep->w = out_dir2->w * dot;

    dot = (out_normal->x * out_dir1->x + out_normal->y * out_dir1->y) + out_normal->z * out_dir1->z;
    out_normal->x = out_dir1->x * dot;
    out_normal->y = out_dir1->y * dot;
    out_normal->z = out_dir1->z * dot;
    out_normal->w = out_dir1->w * dot;

    return 1;
}
