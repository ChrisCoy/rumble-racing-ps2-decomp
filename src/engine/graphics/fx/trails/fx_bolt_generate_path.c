/* @orig func_001A9FC0 0x001A9FC0 */
#include "ps2types.h"

extern s32 math_rand_next_a(void);

struct PathNode {
    f32 x;
    f32 y;
    f32 progress;
    f32 param;
};

struct PathContext {
    u8 pad[0x60];
    struct PathNode *nodes;
    s32 count;
    s32 currentCount;
};

/* Convert random integer to float in [0.0, 1.0) using standard Metrowerks IEEE 754 bit-trick */
static inline f32 random_unit_float(void) {
    union {
        u32 u;
        f32 f;
    } conv;
    conv.u = (((u32)math_rand_next_a() << 9) >> 9) | 0x3F800000;
    return conv.f - 1.0f;
}

/*
 * func_001A9FC0: Generates a randomized path / spline node sequence.
 * Takes a float parameter (passed in $f12) and context pointer in $a0.
 */
void fx_bolt_generate_path(f32 param, struct PathContext *ctx) {
    s32 i;
    f32 curProgress = 0.0f;
    f32 curX = 0.0f;
    f32 curY = 0.0f;
    f32 stepRemaining = 0.0f;
    f32 stepBase = 1.0f / (f32)(ctx->count - 1);
    f32 stepQuarter = 0.25f;
    f32 stepMin = stepBase / 2.0f;
    f32 stepMax = stepBase * 2.0f;

    ctx->currentCount = 0;

    for (i = 0; i < ctx->count; i++) {
        struct PathNode *node = &ctx->nodes[i];
        f32 dx;
        f32 dy;
        f32 step;

        node->progress = curProgress;
        node->x = curX;
        node->y = curY;
        node->param = param;

        if (node->progress >= 1.0f) {
            node->progress = 1.0f;
            node->x = 0.0f;
            node->y = 0.0f;
            ctx->currentCount++;
            return;
        }

        step = stepMin + (stepMax - stepMin) * random_unit_float();

        if (stepRemaining > 0.0f) {
            step += stepRemaining;
        }

        stepRemaining = stepBase - step;
        if (stepRemaining < 0.0f) {
            stepRemaining = 0.0f;
        }

        curProgress += step;

        if (curProgress > 0.75f) {
            if (curX > 0.0f) {
                dx = -random_unit_float() * stepQuarter;
            } else {
                dx = random_unit_float() * stepQuarter;
            }

            if (curY > 0.0f) {
                dy = -random_unit_float() * stepQuarter;
            } else {
                dy = random_unit_float() * stepQuarter;
            }
        } else {
            if (curX > 1.0f) {
                dx = -random_unit_float() * stepQuarter;
            } else if (curX < -1.0f) {
                dx = random_unit_float() * stepQuarter;
            } else {
                dx = (1.0f - random_unit_float() * 2.0f) * stepQuarter;
            }

            if (curY > 1.0f) {
                dy = -random_unit_float() * stepQuarter;
            } else if (curY < -1.0f) {
                dy = random_unit_float() * stepQuarter;
            } else {
                dy = (1.0f - random_unit_float() * 2.0f) * stepQuarter;
            }
        }

        curX += dx;
        curY += dy;
        ctx->currentCount++;
    }

    {
        struct PathNode *lastNode = &ctx->nodes[ctx->currentCount];
        lastNode[-1].progress = 1.0f;
        lastNode[-1].x = 0.0f;
        lastNode[-1].y = 0.0f;
        lastNode[-1].param = param;
    }
}
