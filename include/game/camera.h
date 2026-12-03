#ifndef READABLE_CAMERA_H
#define READABLE_CAMERA_H
/*
 * Camera / view object (0x660 bytes; active instance at g_camera = D_001F1AA0, $gp+0x3B0).
 * Used by camera_* (00154750..00155760), frustum_test_sphere(_world), render_build_draw_constants,
 * and render_load_matrix_block.
 * TYPES ONLY (headers are not alias-mapped, see include/engine/graphics/text.h).
 */
#include "ps2types.h"

#define CAMERA_OBJECT_SIZE 0x660u

typedef struct CameraVec4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} __attribute__((aligned(16))) CameraVec4;

typedef struct CameraMat4 {
    f32 m[4][4];
} CameraMat4;

typedef struct Camera {
    CameraVec4 mvp_matrix[4];     /* 0x000: base_matrices[0] * model_matrix */
    CameraVec4 view_matrix[4];    /* 0x040: base_matrices[1] * model_matrix */
    CameraVec4 derived_mat2[4];   /* 0x080: base_matrices[2] * model_matrix */
    CameraVec4 derived_mat3[4];   /* 0x0C0: base_matrices[3] * model_matrix */
    CameraVec4 derived_mat4[4];   /* 0x100: base_matrices[4] * model_matrix */
    CameraVec4 base_mvp[4];       /* 0x140: base projection * view */
    CameraVec4 base_view[4];      /* 0x180: base view matrix */
    CameraVec4 base_mat2[4];      /* 0x1C0 */
    CameraVec4 base_mat3[4];      /* 0x200 */
    CameraVec4 base_mat4[4];      /* 0x240 */
    u8 _unk_280[0x40];            /* 0x280 */
    union {
        CameraMat4 world_mat;     /* 0x2C0..0x2FF: 4x4 camera world matrix (row 3 = eye_pos) */
        struct {
            CameraVec4 world_rows[3]; /* 0x2C0..0x2EF: right / up / forward */
            CameraVec4 eye_pos;       /* 0x2F0..0x2FF: world-space eye position */
        };
    };
    u8 _unk_300[0xC0];            /* 0x300 */
    u128 model_matrix[4];         /* 0x3C0..0x3FF: current object model matrix */
    u8 _unk_400[0x20];            /* 0x400 */
    f32 _unk_420;                 /* 0x420 */
    f32 _unk_424;                 /* 0x424 */
    f32 vp_w;                     /* 0x428: viewport width */
    f32 vp_h;                     /* 0x42C: viewport height */
    f32 _unk_430;                 /* 0x430 */
    f32 _unk_434;                 /* 0x434 */
    f32 vp_x;                     /* 0x438: viewport X */
    f32 vp_y;                     /* 0x43C: viewport Y */
    f32 _unk_440;                 /* 0x440 */
    f32 _unk_444;                 /* 0x444 */
    f32 vp_half_w;                /* 0x448 */
    f32 vp_half_h;                /* 0x44C */
    f32 _unk_450;                 /* 0x450 */
    f32 _unk_454;                 /* 0x454 */
    f32 vp_aspect;                /* 0x458 */
    f32 _unk_45C;                 /* 0x45C */
    u8 _unk_460[0x0C];            /* 0x460 */
    f32 fov;                      /* 0x46C: vertical FOV in radians (default 80 deg) */
    f32 tan_half_fov;             /* 0x470: tanf(fov * 0.5f) */
    f32 inv_tan_half_fov;         /* 0x474: 1.0f / tan_half_fov */
    f32 pixel_aspect_x;           /* 0x478: default 1.0f */
    f32 pixel_aspect_y;           /* 0x47C: default 7/6 (1.1666666f) */
    f32 inv_pixel_aspect_x;       /* 0x480 */
    f32 inv_pixel_aspect_y;       /* 0x484 */
    f32 screen_w;                 /* 0x488: default 512.0f */
    f32 screen_h;                 /* 0x48C: default 224.0f */
    f32 aspect_w;                 /* 0x490: default 1.0f */
    f32 aspect_h;                 /* 0x494: default 0.5f */
    f32 aspect_ratio;             /* 0x498: aspect_w / aspect_h */
    f32 inv_aspect_ratio;         /* 0x49C: aspect_h / aspect_w */
    f32 screen_half_w;            /* 0x4A0 */
    f32 screen_half_h;            /* 0x4A4 */
    f32 screen_aspect;            /* 0x4A8: screen_w / screen_h */
    f32 near_limit;               /* 0x4AC: frustum near clip depth */
    u8 _unk_4B0[0x10];            /* 0x4B0 */
    CameraVec4 frustum_planes[3]; /* 0x4C0 (set 0), 0x4D0 (set 1), 0x4E0 (set 2) */
    CameraVec4 vu1_matrices[12];  /* 0x4F0..0x5AF: 12 vectors copied by render_load_matrix_block */
    f32 yaw_angle;                /* 0x5B0: heading in [0, 2*pi) */
    u8 _unk_5B4[0x08];            /* 0x5B4 */
    s32 sector_id;                /* 0x5BC: track sector / ground query handle */
    u8 _unk_5C0[0x10];            /* 0x5C0 */
    f32 ground_y;                 /* 0x5D0: ground height at eye_pos */
    u32 _unk_5D4;                 /* 0x5D4 */
    s32 cam_id;                   /* 0x5D8: id passed to camera_create */
    u32 _unk_5DC;                 /* 0x5DC */
    CameraMat4 extra_mat;         /* 0x5E0..0x61F */
    f32 extra_vec[4];             /* 0x620..0x62F */
    u8 _unk_630[0x20];            /* 0x630 */
    u32 mode_flags;               /* 0x650: init 4 */
    u8 _unk_654[0x0C];            /* 0x654 */
} Camera;

#define CAMERA_ASSERT_OFFSET(field, off) \
    _Static_assert(__builtin_offsetof(Camera, field) == (off), "Camera." #field " is not at " #off)

_Static_assert(sizeof(Camera) == CAMERA_OBJECT_SIZE, "Camera size is not 0x660");
CAMERA_ASSERT_OFFSET(mvp_matrix, 0x000);
CAMERA_ASSERT_OFFSET(view_matrix, 0x040);
CAMERA_ASSERT_OFFSET(base_mvp, 0x140);
CAMERA_ASSERT_OFFSET(base_view, 0x180);
CAMERA_ASSERT_OFFSET(world_mat, 0x2C0);
CAMERA_ASSERT_OFFSET(eye_pos, 0x2F0);
CAMERA_ASSERT_OFFSET(model_matrix, 0x3C0);
CAMERA_ASSERT_OFFSET(vp_w, 0x428);
CAMERA_ASSERT_OFFSET(fov, 0x46C);
CAMERA_ASSERT_OFFSET(pixel_aspect_x, 0x478);
CAMERA_ASSERT_OFFSET(screen_w, 0x488);
CAMERA_ASSERT_OFFSET(near_limit, 0x4AC);
CAMERA_ASSERT_OFFSET(frustum_planes, 0x4C0);
CAMERA_ASSERT_OFFSET(vu1_matrices, 0x4F0);
CAMERA_ASSERT_OFFSET(yaw_angle, 0x5B0);
CAMERA_ASSERT_OFFSET(sector_id, 0x5BC);
CAMERA_ASSERT_OFFSET(ground_y, 0x5D0);
CAMERA_ASSERT_OFFSET(cam_id, 0x5D8);
CAMERA_ASSERT_OFFSET(extra_mat, 0x5E0);
CAMERA_ASSERT_OFFSET(extra_vec, 0x620);
CAMERA_ASSERT_OFFSET(mode_flags, 0x650);

#endif /* READABLE_CAMERA_H */
