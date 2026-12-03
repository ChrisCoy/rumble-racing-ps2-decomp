/* @orig func_00178140 0x00178140 */
#include "ps2types.h"

/* Forward declarations of external functions */
extern void util_mem_move(s16 *p1, s16 *p2, s32 count); /* func_00120650 */
extern f32 math_angle_diff(f32 a, f32 b); /* func_00175710 */
extern void ai_calc_next_waypoint_dist(void *car, s16 param2, s16 *param3, f32 *param4); /* func_001780B0 */
extern void race_check_car_respawn(void *car); /* func_00179C70 */
extern f32 ai_cnet_calc_node_yaw(u8 *base, s32 idx1, s32 idx2); /* func_0017D930 */

/* Global variable at gp + 0xbc8 */
extern s32 D_001F22B8;

struct PathNode {
    u8 pad0[4];
    f32 x;
    u8 pad8[4];
    f32 z;
    u8 pad10[16];
};

struct TrackFollower {
    u8 pad0[0x10];
    struct PathNode *pathNodes; /* 0x10 */
    u32 flags;                  /* 0x14 */
    f32 distToTarget;           /* 0x18 */
    f32 currentLimit;           /* 0x1C */
    f32 lookaheadDist1;         /* 0x20 */
    f32 lookaheadDist2;         /* 0x24 */
    f32 lookaheadDist3;         /* 0x28 */
    u8 pad2C[0x39 - 0x2C];
    u8 unk39;                   /* 0x39 */
    u8 pad3A[0x4C - 0x3A];
    s16 historyNodes[1];        /* 0x4C */
    s16 currentNode;            /* 0x4E */
    s16 nextNode;               /* 0x50 */
    s16 lookaheadNode1;         /* 0x52 */
    s16 lookaheadNode2;         /* 0x54 */
    s16 lookaheadNode3;         /* 0x56 */
    s32 timer58;                /* 0x58 */
};

struct Car {
    u8 pad0[0x40];
    f32 posX;                   /* 0x40 */
    u8 pad44[4];
    f32 posZ;                   /* 0x48 */
    u8 pad4C[0xD8 - 0x4C];
    s32 unkD8;                  /* 0xD8 */
    u8 padDC[0x11C - 0xDC];
    f32 heading;                /* 0x11C */
    u8 pad120[0x158 - 0x120];
    struct TrackFollower *follower; /* 0x158 */
};

/*
 * func_00178140 - AI path following and waypoint advancement logic
 * Calculates distances to upcoming path nodes, checks alignment/reachability,
 * advances the waypoint tracking queue, and updates lookahead nodes.
 */
void ai_update_path_lookahead(struct Car *car) {
    struct TrackFollower *s0;
    f32 dx, dz;
    f32 next_dx, next_dz;
    f32 distToNext;
    struct PathNode *curr_p;
    struct PathNode *next_p;

    s0 = car->follower;
    curr_p = &s0->pathNodes[s0->currentNode];
    next_p = &s0->pathNodes[s0->nextNode];

    dz = curr_p->z - car->posZ;
    dx = curr_p->x - car->posX;
    __builtin_sqrtf(dx * dx + dz * dz);
    s0->distToTarget = __builtin_sqrtf(dx * dx + dz * dz);

    if (D_001F22B8 >= 0xE11) {
        if (s0->distToTarget >= s0->currentLimit) {
            next_dz = next_p->z - car->posZ;
            next_dx = next_p->x - car->posX;
            distToNext = __builtin_sqrtf(next_dx * next_dx + next_dz * next_dz);

            if (distToNext <= s0->distToTarget) {
                if (s0->distToTarget >= 2.0f * s0->currentLimit) {
                    f32 path_angle = ai_cnet_calc_node_yaw((u8 *)s0->pathNodes, s0->currentNode, s0->nextNode);
                    f32 angle_diff = math_angle_diff(path_angle, car->heading);
                    if (__builtin_fabsf(angle_diff) > 0.785398185f) {
                        race_check_car_respawn(car);
                        s0->unk39 = 0;
                        goto check_timeout;
                    }
                }

                if (s0->lookaheadNode1 < 0) {
                    ai_calc_next_waypoint_dist(car, s0->nextNode, &s0->lookaheadNode1, &s0->lookaheadDist1);
                    if (s0->lookaheadNode1 < 0) {
                        if (s0->lookaheadNode1 == -2) {
                            s0->flags |= 0x20;
                            return;
                        }
                        s0->flags |= 0x20;
                        car->unkD8 = 0;
                        s0->distToTarget = s0->currentLimit;
                        return;
                    }
                }

                util_mem_move(&s0->historyNodes[0], &s0->currentNode, 10);
                s0->lookaheadNode3 = -1;
                s0->currentLimit = s0->lookaheadDist1;
                s0->lookaheadDist1 = s0->lookaheadDist2;
                s0->lookaheadDist2 = s0->lookaheadDist3;
                s0->distToTarget = 0.0f;
                s0->timer58 = 0;
                s0->unk39 = 0;
            }
        }
    }

check_timeout:
    if (s0->timer58 >= 0x12C1) {
        race_check_car_respawn(car);
    }

    if (s0->lookaheadNode1 < 0) {
        ai_calc_next_waypoint_dist(car, s0->nextNode, &s0->lookaheadNode1, &s0->lookaheadDist1);
    }

    if (s0->lookaheadNode1 >= 0 && s0->lookaheadNode2 < 0) {
        ai_calc_next_waypoint_dist(car, s0->lookaheadNode1, &s0->lookaheadNode2, &s0->lookaheadDist2);
    }

    if (s0->lookaheadNode2 >= 0 && s0->lookaheadNode3 < 0) {
        ai_calc_next_waypoint_dist(car, s0->lookaheadNode2, &s0->lookaheadNode3, &s0->lookaheadDist3);
    }
}
