/* the targets a falling player steers onto, what players hold, and the
 * invincibility a player is granted */
#include <mathf.h>
#include <ninja.h>
#include <sg_xpt.h>

#include "object/common.h"
#include "player/player.h"
#include "player/target.h"
#include "system/task.h"
#include "system/util.h"
#ifdef SA_US
#include "collision/collision.h"
#include "event/play.h"
#include "sound/stream.h"
#include "stage/stage.h"
#endif

#define INVINCIBLE_STEPS 120

/* player_add_target offers a target to players 0 and 1. a player takes it
 * only within TARGET_REACH of the target's surface */
#define TARGET_PLAYERS 2
#define TARGET_REACH 120.0F
/* steering needs its target within TARGET_ARC of the player's facing, and
 * a pushed stick within TARGET_ARC of the target */
#define TARGET_ARC 0x1800
/* a steered player facing within TURN_ARC of its target turns toward it by
 * TURN_STEP a step */
#define TURN_ARC 0x1000
#define TURN_STEP 0x100
/* steering follows the fall for up to FALL_STEPS steps, and gives up on a
 * fall its end test doesn't end within them */
#define FALL_STEPS 120
/* where steering aims a landing, in radii short of the target's center. a
 * landing past the center moves back to LONG_AIM short of it, and one more
 * than LONG_AIM short moves up to SHORT_AIM short */
#define LONG_AIM 0.75F
#define SHORT_AIM 0.5F

#ifdef SA_US
/* new in the US release: the idle voices, by stage. each list holds, for a
 * character, its id, how many voices follow, and the voices, one for each
 * act, and ends at -1 */
static Sint16 idle_voices_0[4] = {
    5, 1, 347,
    -1,
};
static Sint16 idle_voices_1[11] = {
    0, 2, 227, 229,
    6, 1, 228,
    7, 1, 230,
    -1,
};
static Sint16 idle_voices_2[12] = {
    0, 3, 231, 233, 234,
    6, 1, 232,
    2, 1, 235,
    -1,
};
static Sint16 idle_voices_9[8] = {
    0, 2, 236, 238,
    3, 1, 237,
    -1,
};
static Sint16 idle_voices_8[12] = {
    0, 3, 239, 240, 242,
    7, 1, 241,
    2, 1, 243,
    -1,
};
static Sint16 idle_voices_3[11] = {
    0, 2, 244, 245,
    7, 1, 246,
    5, 1, 247,
    -1,
};
static Sint16 idle_voices_4[12] = {
    0, 3, 248, 250, 251,
    2, 1, 249,
    3, 1, 252,
    -1,
};
static Sint16 idle_voices_5[11] = {
    0, 2, 253, 254,
    6, 1, 255,
    3, 1, 256,
    -1,
};
static Sint16 idle_voices_6[12] = {
    0, 3, 257, 259, 260,
    2, 1, 258,
    3, 1, 261,
    -1,
};
static Sint16 idle_voices_7[8] = {
    0, 2, 262, 263,
    3, 1, 264,
    -1,
};
static Sint16 idle_voices_10[12] = {
    0, 3, 265, 267, 268,
    5, 1, 266,
    6, 1, 269,
    -1,
};
static Sint16 idle_voices_12[11] = {
    5, 2, 270, 272,
    7, 1, 271,
    6, 1, 273,
    -1,
};
static Sint16 idle_voices_26[49] = {
    0, 6, 274, 280, 286, 288, 294, 300,
    2, 6, 275, 281, 281, 289, 295, 301,
    3, 6, 276, 282, 282, 290, 296, 302,
    5, 6, 277, 283, 283, 291, 297, 303,
    6, 6, 279, 285, 285, 293, 299, 305,
    7, 6, 278, 284, 287, 292, 298, 304,
    -1,
};
static Sint16 idle_voices_33[37] = {
    0, 4, 306, 312, 315, 321,
    2, 4, 307, 307, 316, 322,
    3, 4, 308, 313, 317, 323,
    5, 4, 309, 309, 318, 324,
    6, 4, 311, 314, 320, 325,
    7, 4, 310, 310, 319, 319,
    -1,
};
static Sint16 idle_voices_34[31] = {
    0, 3, 331, 331, 331,
    2, 3, 326, 326, 326,
    3, 3, 327, 327, 332,
    5, 3, 328, 328, 328,
    6, 3, 330, 330, 330,
    7, 3, 329, 329, 329,
    -1,
};
static Sint16 idle_voices_29[19] = {
    0, 1, 333,
    2, 1, 334,
    3, 1, 335,
    5, 1, 336,
    6, 1, 337,
    7, 1, 338,
    -1,
};
static Sint16 idle_voices_32[19] = {
    0, 1, 339,
    2, 1, 340,
    3, 1, 341,
    5, 1, 342,
    6, 1, 343,
    7, 1, 344,
    -1,
};
static Sint16 idle_voices_38[7] = {
    0, 1, 345,
    2, 1, 346,
    -1,
};
static Sint16 idle_voices_39[33] = {
    0, 3, 348, 349, 350,
    2, 3, 351, 352, 353,
    3, 3, 354, 355, 356,
    5, 4, 357, 358, 359, 360,
    6, 3, 361, 362, 363,
    7, 4, 364, 365, 366, 367,
    -1,
};
static Sint16 idle_voices_15[4] = {
    0, 1, 368,
    -1,
};
static Sint16 idle_voices_16[4] = {
    3, 1, 380,
    -1,
};
static Sint16 idle_voices_17[10] = {
    0, 1, 373,
    2, 1, 377,
    3, 1, 382,
    -1,
};
static Sint16 idle_voices_18[7] = {
    0, 1, 373,
    3, 1, 383,
    -1,
};
static Sint16 idle_voices_19[4] = {
    0, 1, 388,
    -1,
};
static Sint16 idle_voices_20[7] = {
    0, 1, 369,
    2, 1, 375,
    -1,
};
static Sint16 idle_voices_21[4] = {
    2, 1, 379,
    -1,
};
static Sint16 idle_voices_22[4] = {
    0, 1, 374,
    -1,
};
static Sint16 idle_voices_23[4] = {
    5, 1, 384,
    -1,
};
static Sint16 idle_voices_24[4] = {
    6, 1, 385,
    -1,
};
static Sint16 idle_voices_25[4] = {
    6, 1, 387,
    -1,
};
/* Unlike the JP-sized stage tables, the US voice table ends at stage 42. */
static Sint16 *idle_voices[STAGE_COUNT] = {
    idle_voices_0, /* 0 */
    idle_voices_1, /* 1 */
    idle_voices_2, /* 2 */
    idle_voices_3, /* 3 */
    idle_voices_4, /* 4 */
    idle_voices_5, /* 5 */
    idle_voices_6, /* 6 */
    idle_voices_7, /* 7 */
    idle_voices_8, /* 8 */
    idle_voices_9, /* 9 */
    idle_voices_10, /* 10 */
    NULL, /* 11 */
    idle_voices_12, /* 12 */
    NULL, /* 13 */
    NULL, /* 14 */
    idle_voices_15, /* 15 */
    idle_voices_16, /* 16 */
    idle_voices_17, /* 17 */
    idle_voices_18, /* 18 */
    idle_voices_19, /* 19 */
    idle_voices_20, /* 20 */
    idle_voices_21, /* 21 */
    idle_voices_22, /* 22 */
    idle_voices_23, /* 23 */
    idle_voices_24, /* 24 */
    idle_voices_25, /* 25 */
    idle_voices_26, /* 26 */
    NULL, /* 27 */
    NULL, /* 28 */
    idle_voices_29, /* 29 */
    NULL, /* 30 */
    NULL, /* 31 */
    idle_voices_32, /* 32 */
    idle_voices_33, /* 33 */
    idle_voices_34, /* 34 */
    NULL, /* 35 */
    NULL, /* 36 */
    NULL, /* 37 */
    idle_voices_38, /* 38 */
    idle_voices_39, /* 39 */
    idle_voices_39, /* 40 */
    idle_voices_39, /* 41 */
    NULL, /* 42 */
};
#endif

static void player_invincible_step(struct task *task)
{
    struct task_work *work = task->work;
    struct player *record = player_records[PLAYER_VARS(work)->player];

    TASK_TIMER(work)++;
    if (TASK_TIMER(work) > INVINCIBLE_STEPS) {
        if (record != NULL) {
            record->effects &= ~PLAYER_INVINCIBLE;
        }
        task_kill(task);
    } else if (record != NULL) {
        /* @hack spelling: player_records[] read again, though record holds the
         * same pointer (MOV.L @(R0,R7),R2 at 0x8c08211a); through record, 26
         * of 35 words differ */
        player_records[PLAYER_VARS(work)->player]->effects |= PLAYER_INVINCIBLE;
    }
}

void player_grant_invincibility(Uint8 player)
{
    struct task *task;

    /* @bug memory: for a player above 7, the test reads player_work[player]
     * past the table's end (MOV.L at 0x8c082140). it holds only for such a
     * player (CMP/GT at 0x8c082136), so a player of 1 to 7 with no work keeps
     * its number */
    /* @hack redundant: player >= 1, the CMP/GE at 0x8c082130, adds nothing to
     * player > 7; without it, 28 of 31 words differ */
#ifdef NONMATCHING
    /* repairs the read the tag names, as player.c's
     * player_give_invincibility does */
    if (player > PLAYER_COUNT - 1) {
#else
    /* NOLINTNEXTLINE(misc-redundant-expression) */
    if (player >= 1 && player > 7 && player_work[player] == NULL) {
#endif
        player = 0;
    }
    task = task_create(TASK_WORK, 0, player_invincible_step);
    if (task != NULL) {
        PLAYER_VARS(task->work)->player = player;
    }
}

void player_set_held_kind(Uint8 player, Sint8 kind)
{
    struct task_work *work = player_work[player];

    player_held_kinds[PLAYER_VARS(work)->character] = kind;
}

int player_get_held_kind(Uint8 player)
{
    struct task_work *work = player_work[player];

    return player_held_kinds[PLAYER_VARS(work)->character];
}

void player_hand_task(Uint8 player, struct task *task)
{
    struct task_work *work = player_work[player];

    work->flags |= PLAYER_REQUEST;
    work->submode = PLAYER_MODE_HOLD;
    PLAYER_VARS(work)->arg.carry = task;
}

void player_drop_held(Uint8 player)
{
    struct task_work *work = player_work[player];
    struct player *record = player_records[player];

    if (work != NULL && (work->flags & PLAYER_HOLDING) &&
        record->held != NULL) {
        work->flags &= ~PLAYER_HOLDING;
        if (record->held->work != NULL) {
            record->held->work->flags &= ~CARRY_HELD;
        }
        record->held = NULL;
    }
}

void player_targets_alloc(struct player *record)
{
    record->targets = heap_calloc(PLAYER_TARGETS, sizeof(struct player_target));
    record->target_count = 0;
}

void player_targets_free(struct player *record)
{
    if (record->targets != NULL) {
        heap_free(record->targets);
        record->targets = NULL;
    }
}

void player_add_target(Float x, Float y, Float z, Float radius)
{
    int i;
    struct task_work *work;
    struct player *record;
    Float distance;
    int index;

    for (i = 0; i < TARGET_PLAYERS; i++) {
        work = player_work[i];
        if (work == NULL) {
            continue;
        }
        if (work->pos.y < y) {
            continue;
        }
        record = player_records[i];
        distance = (x - work->pos.x) * (x - work->pos.x);
        distance += (y - work->pos.y) * (y - work->pos.y);
        distance += (z - work->pos.z) * (z - work->pos.z);
        distance = njSqrt(distance) - radius;
        if (distance > TARGET_REACH) {
            continue;
        }
        if (record->target_count >= PLAYER_TARGETS) {
            continue;
        }
        index = record->target_count;
        record->targets[index].pos.x = x;
        record->targets[index].pos.y = y;
        record->targets[index].pos.z = z;
        record->targets[index].radius = radius;
        record->targets[index].distance = distance;
        record->target_count++;
        return;
    }
}

Bool player_steer_to_target(struct task_work *work, struct task_motion *motion,
                            struct player *record)
{
    NJS_POINT3 pos;
    NJS_VECTOR gravity;
    NJS_VECTOR speed;
    struct player_target *target;
    struct player_target *best;
    int i;
    Angle ang;
    Angle off;
    Angle facing;
    Angle aim;
    Float distance;
    Float steps;

#ifdef SA_US
    best = NULL;
    pos = work->pos;
#else
    pos = work->pos;
    best = NULL;
#endif
    for (i = 0; i < record->target_count; i++) {
        target = &record->targets[i];
        if (pos.y < target->pos.y) {
            continue;
        }
        ang = (Angle)(atan2f(target->pos.z - pos.z, target->pos.x - pos.x) *
                      ANGLE_PER_RADIAN);
        off = angle_difference(work->ang.y, ang);
        /* past TARGET_ARC, a target still competes while the player lies
         * within its radius in x and z */
        if (off > TARGET_ARC || off < -TARGET_ARC) {
            distance = (target->pos.z - pos.z) * (target->pos.z - pos.z);
            distance += (target->pos.x - pos.x) * (target->pos.x - pos.x);
            distance = njSqrt(distance);
            if (distance > target->radius) {
                continue;
            }
        }
        if (best != NULL && best->distance < target->distance) {
            continue;
        }
        target->off = off;
        target->ang = ang;
        best = target;
    }
    if (best == NULL) {
        return FALSE;
    }
    /* the nearest must lie within TARGET_ARC of the player's facing, and
     * the player must have been outside its sphere as player_add_target
     * listed it */
    off = best->off;
    if (off > TARGET_ARC || off < -TARGET_ARC || best->distance < 0.0F) {
        return FALSE;
    }
    /* player_turn_to_stick for the stick's aim alone: the player's facing
     * and aim go back as they were */
    facing = work->ang.y;
    aim = motion->aim.y;
    player_turn_to_stick(work, motion, record);
    work->ang.y = facing;
    ang = motion->aim.y;
    motion->aim.y = aim;
    off = angle_distance(ang, best->ang);
    if (off > TARGET_ARC) {
        return FALSE;
    }
    ang = best->ang;
    pos.x -= best->pos.x;
    pos.y -= best->pos.y;
    pos.z -= best->pos.z;
    best->across = njSqrt((pos.x * pos.x) + (pos.z * pos.z));
    speed = motion->speed;
    gravity.x = 0.0F;
    gravity.y = -record->consts.gravity;
    gravity.z = 0.0F;
    /* follow the fall step by step, by the player's constants, to the end
     * the test below takes. the speed in x and z that corrects the landing
     * is spread over the steps the fall takes. each axis of it is held
     * within ground_accel */
    i = 0;
    do {
        speed.x += (record->consts.air_resist * speed.x) + gravity.x;
        speed.y += (record->consts.resist.y * speed.y) + gravity.y;
        speed.z += (record->consts.resist.z * speed.z) + gravity.z;
        if (speed.y < -record->consts.fall_limit) {
            speed.y = -record->consts.fall_limit;
        }
        pos.x += speed.x;
        pos.y += speed.y;
        pos.z += speed.z;
        /* @bug logic: pos.y is the height above the target's center
         * (FSUB at 0x8c0824e0), but the test takes the center's own height,
         * best->pos.y, for the center (FCMP/GT at 0x8c0825f2). the fall ends
         * once the height above the center drops to the center's height,
         * not to 0 */
        if (pos.y > best->pos.y) {
            continue;
        }
        pos.x += best->pos.x - work->pos.x;
        pos.z += best->pos.z - work->pos.z;
        distance = njSqrt((pos.x * pos.x) + (pos.z * pos.z));
        if (distance > best->across) {
            distance = best->across - (best->radius * LONG_AIM) - distance;
            speed.x = distance * njCos(ang);
            speed.y = 0.0F;
            speed.z = distance * njSin(ang);
        } else if (distance > best->across - (best->radius * LONG_AIM)) {
            /* a landing less than LONG_AIM radii short of the center
             * stands. but where the square of the fall's speed in x and z
             * passes running_speed, steering aims it at the target's near
             * edge */
            if ((speed.x * speed.x) + (speed.z * speed.z) >
                record->consts.running_speed) {
                distance = best->across - best->radius - distance;
                speed.x = distance * njCos(ang);
                speed.y = 0.0F;
                speed.z = distance * njSin(ang);
            } else {
                speed.x = speed.y = speed.z = 0.0F;
            }
        } else {
            distance = best->across - (best->radius * SHORT_AIM) - distance;
            speed.x = distance * njCos(ang);
            speed.y = 0.0F;
            speed.z = distance * njSin(ang);
        }
        steps = (Float)i + 1.0F;
        speed.x /= steps;
        speed.z /= steps;
        if (speed.x > record->consts.ground_accel) {
            speed.x = record->consts.ground_accel;
        }
        if (speed.x < -record->consts.ground_accel) {
            speed.x = -record->consts.ground_accel;
        }
        if (speed.z > record->consts.ground_accel) {
            speed.z = record->consts.ground_accel;
        }
        if (speed.z < -record->consts.ground_accel) {
            speed.z = -record->consts.ground_accel;
        }
        motion->accel.x += speed.x;
        motion->accel.z += speed.z;
        off = best->off;
        if (off < TURN_ARC && off > -TURN_ARC) {
            work->ang.y = angle_approach(work->ang.y, best->ang, TURN_STEP);
        }
        player_accel_roll(work, motion, record);
        return TRUE;
    } while (++i < FALL_STEPS);
    return FALSE;
}

#ifdef SA_US
/* new in the US release (0x8c07dc2a): sets down what the player held clear
 * of the player, at the two's radii apart in x and z */
void player_put_down_held(struct task_work *work, struct task_work *held,
                          struct player *record)
{
    struct collision_work *collision;
    Float reach;
    NJS_VECTOR away;

    collision = held->collision;
    if (collision == NULL) {
        return;
    }
    reach = record->consts.radius + collision->shapes[1].radius;
    if (reach > njDistanceP2P(&work->pos, &held->pos)) {
        away = held->pos;
        njSubVector(&away, &work->pos);
        away.y = 0.0F;
        njUnitVector(&away);
        held->pos.x = work->pos.x + (reach * away.x);
        held->pos.z = work->pos.z + (reach * away.z);
    }
}

/* new in the US release (0x8c07dce0): asks for an idle voice for the
 * player, by the character and the stage. half the time it is the
 * character's own; else the stage's list gives it by the act, or at random
 * in the Chao gardens */
void player_idle_voice(struct task_work *work)
{
    Sint16 *list;
    int character;
    Sint16 voice;
    int stage;
    int act;

    character = (Uint8)work->vars.b[1];
    stage = stage_get_stage_act() >> 8;
    act = (Uint8)stage_get_stage_act();
    if (work->vars.b[0] != 0) {
        return;
    }
    if (event_in_control()) {
        return;
    }
    if (character == CHARACTER_AMY && stage == 32 && act == 2) {
        stage = 0;
    }
    list = stage < STAGE_COUNT ? idle_voices[stage] : NULL;
    switch (character) {
    case CHARACTER_SONIC:
        if (stage == 19) {
            voice = 396;
        } else {
            voice = 390;
        }
        break;
    case CHARACTER_TAILS:
        voice = 391;
        break;
    case CHARACTER_KNUCKLES:
        voice = 392;
        break;
    case CHARACTER_AMY:
        voice = 393;
        break;
    case CHARACTER_E102:
        voice = 394;
        break;
    case CHARACTER_BIG:
        voice = 395;
        break;
    }
    if (list != NULL && !(rand() * RAND_SCALE < 0.5F)) {
        while (*list != -1) {
            if (*list++ == character) {
                /* the count of voices, in voice until one is picked */
                voice = *list++;
                if (voice == 1) {
                    voice = *list;
                    break;
                }
                if (stage == STAGE_ALIFE_SS || stage == STAGE_ALIFE_EG ||
                    stage == STAGE_ALIFE_MR) {
                    act = (int)(rand() * (Float)voice * RAND_SCALE);
                    if (act == voice) {
                        act--;
                    }
                }
                voice--;
                if (voice < act) {
                    act = voice;
                }
                voice = list[act];
                break;
            }
            list += *list + 1;
        }
    }
    stream_request_voice(voice);
}
#endif
