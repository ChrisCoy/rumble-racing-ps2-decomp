/* @orig func_001BF720 0x001BF720 */
#include "ps2types.h"

typedef void (*VertexCallback)(f32 y, f32 x, f32 z, void *out_vertex);

typedef struct ParamStruct {
    VertexCallback callback; /* 0x00 */
    f32 scale;               /* 0x04 */
    f32 x_start;             /* 0x08 */
    f32 x_end;               /* 0x0c */
    f32 y_start;             /* 0x10 */
    f32 y_end;               /* 0x14 */
    s32 width;               /* 0x18 */
    s32 height;              /* 0x1c */
    f32 color[4];            /* 0x20 */
    f32 border_mult_x;       /* 0x30 */
    f32 border_mult_y;       /* 0x34 */
    u8 pad38[8];             /* 0x38 */
    f32 matrix_row3[4];      /* 0x40 */
    u32 flags;               /* 0x50 */
    u8 sub_flag;             /* 0x54 */
    u8 pad55[3];             /* 0x55 */
    u32 field_58;            /* 0x58 */
} ParamStruct;

typedef struct MeshGrid {
    f32 transform[4][4];     /* 0x00 */
    void *vertices;          /* 0x40 */
    u8 *colors;              /* 0x44 */
    void *indices;           /* 0x48 */
    u8 pad4c[4];             /* 0x4c */
    s32 width;               /* 0x50 */
    s32 height;              /* 0x54 */
    u8 pad58[8];             /* 0x58 */
    f32 color[4];            /* 0x60 */
    f32 border_mult_x;       /* 0x70 */
    f32 border_mult_y;       /* 0x74 */
    f32 scale;               /* 0x78 */
    u8 pad7c[4];             /* 0x7c */
    f32 scale_vec[4];        /* 0x80 */
    f32 scaled_dim[4];       /* 0x90 */
    f32 inv_scaled_dim[4];   /* 0xa0 */
    u8 padb0[16];            /* 0xb0 */
    u32 flags;               /* 0xc0 */
    u8 sub_flag;             /* 0xc4 */
    u8 padc5[3];             /* 0xc5 */
    u32 field_c8;            /* 0xc8 */
    u8 padcc[4];             /* 0xcc */
} MeshGrid;

extern void *heap_alloc(u32 size, u32 align, u32 flags);
extern void heap_free(void *ptr);
extern void fx_mesh_grid_build_vif(MeshGrid *mesh);

/*
 * Allocates and initializes a 2D mesh grid, generating vertex positions via callback
 * and baking border/interior vertex color RGBA buffers.
 */
MeshGrid *fx_mesh_grid_create(const ParamStruct *params) {
    MeshGrid *mesh = (MeshGrid *)heap_alloc(0xd0, 2, 0x40);
    if (mesh == NULL) {
        return NULL;
    }

    s32 width = params->width;
    s32 height = params->height;

    mesh->vertices = heap_alloc((u32)(width * height * 16), 2, 0x40);
    if (mesh->vertices == NULL) {
        heap_free(mesh);
        return NULL;
    }

    mesh->colors = (u8 *)heap_alloc((u32)(width * height * 4), 2, 0x40);
    if (mesh->colors == NULL) {
        heap_free(mesh->vertices);
        heap_free(mesh);
        return NULL;
    }

    mesh->indices = heap_alloc(0x1f40, 2, 0x40);
    if (mesh->indices == NULL) {
        heap_free(mesh->colors);
        heap_free(mesh->vertices);
        heap_free(mesh);
        return NULL;
    }

    /* Initialize transform matrix: identity with row 3 copied from params */
    mesh->transform[0][0] = 1.0f;
    mesh->transform[0][1] = 0.0f;
    mesh->transform[0][2] = 0.0f;
    mesh->transform[0][3] = 0.0f;

    mesh->transform[1][0] = 0.0f;
    mesh->transform[1][1] = 1.0f;
    mesh->transform[1][2] = 0.0f;
    mesh->transform[1][3] = 0.0f;

    mesh->transform[2][0] = 0.0f;
    mesh->transform[2][1] = 0.0f;
    mesh->transform[2][2] = 1.0f;
    mesh->transform[2][3] = 0.0f;

    mesh->transform[3][0] = params->matrix_row3[0];
    mesh->transform[3][1] = params->matrix_row3[1];
    mesh->transform[3][2] = params->matrix_row3[2];
    mesh->transform[3][3] = params->matrix_row3[3];

    mesh->width = width;
    mesh->height = height;

    mesh->color[0] = params->color[0];
    mesh->color[1] = params->color[1];
    mesh->color[2] = params->color[2];
    mesh->color[3] = params->color[3];

    mesh->border_mult_x = params->border_mult_x;
    mesh->border_mult_y = params->border_mult_y;

    mesh->flags = params->flags;
    mesh->sub_flag = params->sub_flag;
    mesh->field_c8 = params->field_58;
    mesh->scale = params->scale;

    mesh->scale_vec[0] = 1.0f;
    mesh->scale_vec[1] = 1.0f;
    mesh->scale_vec[2] = 1.0f;
    mesh->scale_vec[3] = 0.0f;

    mesh->scaled_dim[0] = mesh->scale_vec[0] * mesh->scale;
    mesh->scaled_dim[1] = mesh->scale_vec[1] * mesh->scale;
    mesh->scaled_dim[2] = mesh->scale_vec[2] * mesh->scale;
    mesh->scaled_dim[3] = 0.0f;

    mesh->inv_scaled_dim[0] = 1.0f / mesh->scaled_dim[0];
    mesh->inv_scaled_dim[1] = 1.0f / mesh->scaled_dim[1];
    mesh->inv_scaled_dim[2] = 1.0f / mesh->scaled_dim[2];
    mesh->inv_scaled_dim[3] = 1.0f;

    f32 step_x = (params->x_end - params->x_start) / (f32)(width - 1);
    f32 step_y = (params->y_end - params->y_start) / (f32)(height - 1);

    if (mesh->flags & 1) {
        u8 c_interior[4];
        u8 c_side[4];
        u8 c_top_bot[4];

        c_interior[0] = (u8)(s32)(mesh->color[0] * 255.0f);
        c_interior[1] = (u8)(s32)(mesh->color[1] * 255.0f);
        c_interior[2] = (u8)(((s32)(mesh->color[2] * 255.0f)) | 1);
        c_interior[3] = (u8)(s32)(mesh->color[3] * 255.0f);

        c_side[0] = (u8)(s32)(mesh->color[0] * mesh->border_mult_x * 255.0f);
        c_side[1] = (u8)(s32)(mesh->color[1] * mesh->border_mult_x * 255.0f);
        c_side[2] = (u8)(((s32)(mesh->color[2] * mesh->border_mult_x * 255.0f)) | 1);
        c_side[3] = (u8)(s32)(mesh->color[3] * mesh->border_mult_x * 255.0f);

        /* Fill left and right column borders */
        s32 left_idx = 0;
        s32 right_idx = width - 1;
        for (s32 row = 0; row < height; row++) {
            s32 l_byte = left_idx * 4;
            s32 r_byte = right_idx * 4;

            mesh->colors[l_byte + 0] = c_side[0];
            mesh->colors[l_byte + 1] = c_side[1];
            mesh->colors[l_byte + 2] = c_side[2];
            mesh->colors[l_byte + 3] = c_side[3];

            mesh->colors[r_byte + 0] = c_side[0];
            mesh->colors[r_byte + 1] = c_side[1];
            mesh->colors[r_byte + 2] = c_side[2];
            mesh->colors[r_byte + 3] = c_side[3];

            left_idx += width;
            right_idx += width;
        }

        c_top_bot[0] = (u8)(s32)(mesh->color[0] * mesh->border_mult_y * 255.0f);
        c_top_bot[1] = (u8)(s32)(mesh->color[1] * mesh->border_mult_y * 255.0f);
        c_top_bot[2] = (u8)(((s32)(mesh->color[2] * mesh->border_mult_y * 255.0f)) | 1);
        c_top_bot[3] = (u8)(s32)(mesh->color[3] * mesh->border_mult_y * 255.0f);

        /* Fill top and bottom row borders (excluding corners) */
        s32 top_idx = 1;
        s32 bot_idx = (height - 1) * width + 1;
        for (s32 col = 1; col < width - 1; col++) {
            s32 t_byte = top_idx * 4;
            s32 b_byte = bot_idx * 4;

            mesh->colors[t_byte + 0] = c_top_bot[0];
            mesh->colors[t_byte + 1] = c_top_bot[1];
            mesh->colors[t_byte + 2] = c_top_bot[2];
            mesh->colors[t_byte + 3] = c_top_bot[3];

            mesh->colors[b_byte + 0] = c_top_bot[0];
            mesh->colors[b_byte + 1] = c_top_bot[1];
            mesh->colors[b_byte + 2] = c_top_bot[2];
            mesh->colors[b_byte + 3] = c_top_bot[3];

            top_idx++;
            bot_idx++;
        }

        /* Fill interior grid colors */
        for (s32 row = 1; row < height - 1; row++) {
            for (s32 col = 1; col < width - 1; col++) {
                s32 idx = (row * width + col) * 4;
                mesh->colors[idx + 0] = c_interior[0];
                mesh->colors[idx + 1] = c_interior[1];
                mesh->colors[idx + 2] = c_interior[2];
                mesh->colors[idx + 3] = c_interior[3];
            }
        }
    }

    /* Generate vertices across grid using caller callback */
    f32 y_pos = params->y_start;
    for (s32 row = 0; row < height; row++) {
        f32 x_pos = params->x_start;
        for (s32 col = 0; col < width; col++) {
            u8 *v_out = ((u8 *)mesh->vertices) + (row * width + col) * 16;
            params->callback(y_pos, x_pos, 1.0f, v_out);   /* EABI: f12=y, f13=x, f14=1.0, a0=out (as the original) */
            x_pos += step_x;
        }
        y_pos += step_y;
    }

    fx_mesh_grid_build_vif(mesh);
    return mesh;
}
