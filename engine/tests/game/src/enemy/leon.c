/* src/enemy/leon.c: the chameleon that hides, stalks and licks */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "enemy/enemy.c"
#include "enemy/leon.c"
#undef rand

#include "src/enemy/enemies.h"

static Bool held; /* the game is paused */
static int untimed, untimed_begins;

Bool stage_paused(void)
{
    return held;
}

void present_untimed(int begin)
{
    untimed += begin ? 1 : -1;
    untimed_begins += begin ? 1 : 0;
    CHECK(untimed >= 0);
}

Float njFraction(Float n)
{
    return n - floorf(n);
}

/* a pose puts the waist at slide times the frame, and on by lick_waist in a
 * lick, and the jaw at jaw_at */
static NJS_VECTOR slide;
static NJS_POINT3 lick_waist;
static NJS_POINT3 jaw_at;

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, &_unit_matrix_);
    njPushMatrix(base);
    if (action == leon_jaw_action) {
        CHECK_INT(node, 0);
        njTranslateV(NULL, &jaw_at);
    } else {
        CHECK_INT(node, 1);
        njTranslate(NULL, slide.x * frame, slide.y * frame, slide.z * frame);
        if (action == &leon_lick_action) {
            njTranslateV(NULL, &lick_waist);
        }
    }
    njGetMatrix(out);
    njPopMatrix(1);
    return TRUE;
}

static NJS_MOTION walk_motion, lick_motion;
static NJS_OBJECT walk_object, lick_object;

static void data_setup(void)
{
    walk_motion.nbFrame = 20;
    lick_motion.nbFrame = 30;
    leon_walk_action[0].motion = &walk_motion;
    leon_walk_action[0].object = &walk_object;
    leon_lick_action.motion = &lick_motion;
    leon_lick_action.object = &lick_object;
    memset(&slide, 0, sizeof slide);
    memset(&jaw_at, 0, sizeof jaw_at);
    memset(&lick_waist, 0, sizeof lick_waist);
    held = FALSE;
    untimed = untimed_begins = 0;
}

/* a leon at the origin, far above the ground */
static void start(void)
{
    world_setup();
    data_setup();
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    work.ang.z = 5;
    leon_start(&self);
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    place(&record->home, 0.0F, 0.0F, 0.0F);
    TASK_TIMER(&work) = 0;
    draws = 0;
}

static void step(void)
{
    draws = registers = 0;
    self.step(&self);
}

TEST(a_leon_starts)
{
    world_setup();
    data_setup();
    random_count = 1;
    randoms[0] = UNIT / 2;
    floor_y = 100.0F;
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    place(&work.scl, 7.0F, 8.0F, 9.0F);
    work.ang.y = 0x1234;
    work.ang.z = 5;
    work.mode = work.submode = 9;
    work.tick = 9;
    work.flags = LEON_TONGUE_OUT | LEON_LICKING;
    leon_start(&self);
    CHECK_INT(collision.kind, COLLISION_ENEMY);
    CHECK_INT(collision.count, 3);
    CHECK_FLOAT(collision.radius, 60.0F);
    CHECK_INT(work.mode, LEON_WAIT);
    CHECK_INT(work.submode, LEON_PLAYING);
    CHECK_INT(work.tick, 0);
    CHECK_INT(TASK_TIMER(&work), 50);
    CHECK_INT(work.flags, LEON_SOLID | LEON_HIDDEN);
    check_point(&work.pos, 1.0F, 100.5F, 3.0F);
    check_point(&record->home, 1.0F, 100.5F, 3.0F);
    check_point(&work.scl, 1.0F, 1.0F, 0.0F);
    CHECK_INT(work.ang.z, 0); /* the piece's number gives way to the slope */
    CHECK_INT(PIECE(record), 5);
    CHECK_INT(piece_found, 5);
    CHECK_FLOAT(SEARCH_RANGE(record), 108.0F);
    CHECK_FLOAT(MOVE_RANGE(record), 109.0F);
    CHECK_INT((int)SPOT(record), 1);
    CHECK_INT(record->turn_speed, 0xe0);
    CHECK_INT(record->aim_y, 0x1234);
    CHECK_INT(record->angles[LEON_HEAD_PITCH], 0);
    CHECK_INT(record->angles[LEON_HEAD_YAW], 0);
    CHECK_FLOAT(TONGUE_LENGTH(record), 1.0F);
    CHECK_FLOAT(TONGUE_SPEED(record), 0.0F);
    CHECK_FLOAT(record->frame, 0.0F);
    CHECK_FLOAT(HEAD_FRAME(record), 0.0F);
    CHECK_PTR(record->action, leon_walk_action);
    CHECK_PTR(record->next_action, leon_walk_action);
    CHECK_INT(TAIL_LIFT(record), 0x1100);
    CHECK_FLOAT(BLEND(record), 0.0F);
    CHECK_FLOAT(FADE(record), -1.0F);
    check_point(&record->probe_offset, 0.0F, 8.0F, 0.0F);
    CHECK_FLOAT(record->top, 6.0F);
    CHECK_FLOAT(record->radius, 15.0F);
    CHECK_FLOAT(record->bottom, -8.0F);
    CHECK_FLOAT(record->wall_bounce, 1.0F);
    CHECK_FLOAT(record->floor_bounce, 0.2F);
    CHECK_FLOAT(record->friction, 1.0F);
    CHECK_FLOAT(record->unk_c4, 1.0F);
    CHECK((record->flags & ENEMY_KEEP_ON_LEDGE) == ENEMY_KEEP_ON_LEDGE);
    CHECK_PTR(self.step, leon_step);
    CHECK_PTR(self.destructor, leon_destroy);
    self.destructor(&self);
}

TEST(which_spot_a_leon_picks)
{
    int i;
    static const int picks[4] = {0, UNIT / 3, UNIT * 2 / 3, UNIT - 1};

    for (i = 0; i < 4; i++) {
        world_setup();
        data_setup();
        random_count = 1;
        randoms[0] = picks[i];
        leon_start(&self);
        CHECK_INT((int)SPOT(record), i);
    }
}

TEST(how_a_leon_creeps_and_walks)
{
    start();
    work.ang.y = 0x2000;
    leon_creep(&work, record);
    check_point(&record->motion.accel, 0.0707F, 0.0F, -0.0707F);
    place(&record->target, 0.0F, 0.0F, 40.1F);
    record->motion.speed.y = 1.0F;
    leon_walk(&work, record);
    check_point(&record->motion.speed, 0.35355F, 0.82F, -0.35355F);
    check_point(&work.pos, 0.35355F, 0.82F, -0.35355F);
    CHECK_FLOAT(PACE(record), 2.5F);
    /* slower within 40 */
    place(&work.pos, 0.0F, 0.0F, 0.1F);
    leon_walk(&work, record);
    check_point(&record->motion.speed, 0.28284F, 0.64F, -0.28284F);
    check_point(&work.pos, 0.28284F, 0.64F, -0.18284F);
    CHECK_FLOAT(PACE(record), 1.1F);
}

TEST(how_a_leons_scale_springs)
{
    start();
    place(&work.scl, 9.0F, 1.5F, 0.1F);
    leon_spring_scale(&work);
    CHECK_NEAR(work.scl.z, 0.1F - 0.02F - 0.16F, 0.0001F);
    CHECK_NEAR(work.scl.y, 1.42F, 0.0001F);
    CHECK_NEAR(work.scl.x, 0.58F, 0.0001F);
}

TEST(how_a_tongue_shoots)
{
    int i;
    Float longest = 0.0F;

    start();
    record->frame = 14.5F;
    leon_shoot_tongue(&work, record);
    CHECK_INT(work.flags & LEON_TONGUE_OUT, 0);
    TONGUE_LENGTH(record) = 1.0F;
    TONGUE_SPEED(record) = 0.0F;
    record->frame = 15.0F;
    leon_shoot_tongue(&work, record);
    CHECK_INT(work.flags & LEON_TONGUE_OUT, 0);
    TONGUE_LENGTH(record) = 1.0F;
    TONGUE_SPEED(record) = 0.0F;
    record->frame = 14.6F;
    leon_shoot_tongue(&work, record);
    CHECK_INT(work.flags & LEON_TONGUE_OUT, LEON_TONGUE_OUT);
    CHECK_NEAR(TONGUE_SPEED(record), 3.9945F, 0.0001F);
    CHECK_NEAR(TONGUE_LENGTH(record), 4.9945F, 0.0001F);
    LICKS(&work) = 1;
    for (i = 1; work.flags & LEON_TONGUE_OUT; i++) {
        CHECK(i < 99);
        leon_shoot_tongue(&work, record);
        if (TONGUE_LENGTH(record) > longest) {
            longest = TONGUE_LENGTH(record);
        }
    }
    CHECK_NEAR(longest, 54.0F, 2.0F);
    CHECK_NEAR(i, 43, 2);
    CHECK_FLOAT(TONGUE_LENGTH(record), 1.0F);
    CHECK_FLOAT(TONGUE_SPEED(record), 0.0F);
    CHECK_INT(LICKS(&work), 2);
}

TEST(how_a_leon_animates)
{
    start();
    work.mode = LEON_WAIT;
    HEAD_FRAME(record) = 3.0F;
    PACE(record) = 2.5F;
    leon_animate(&work, record);
    CHECK_FLOAT(record->frame, 0.0F);
    CHECK_FLOAT(HEAD_FRAME(record), 3.0F);
    CHECK_INT(record->phase, 0x880);
    work.mode = LEON_STALK;
    record->frame = 17.0F;
    leon_animate(&work, record);
    CHECK_FLOAT(record->frame, 19.5F);
    CHECK_FLOAT(HEAD_FRAME(record), 0.0F);
    CHECK_INT(record->phase, 0x1100);
    leon_animate(&work, record);
    CHECK_FLOAT(record->frame, 2.0F);
    record->frame = 17.5F;
    leon_animate(&work, record);
    CHECK_FLOAT(record->frame, 0.0F);
}

TEST(how_a_lick_animates)
{
    start();
    work.mode = LEON_LICK;
    record->action = &leon_lick_action;
    TASK_TIMER(&work) = 20;
    leon_animate(&work, record);
    CHECK_INT(work.flags & LEON_LICKING, 0);
    CHECK_FLOAT(record->frame, 0.0F);
    TASK_TIMER(&work) = 21;
    leon_animate(&work, record);
    CHECK_INT(work.flags & LEON_LICKING, LEON_LICKING);
    CHECK_NEAR(record->frame, 0.3F, 0.0001F);
    CHECK_NEAR(HEAD_FRAME(record), 0.3F, 0.0001F);
    TONGUE_LENGTH(record) = 20.0F;
    TONGUE_SPEED(record) = 0.0F;
    /* it holds while the tongue is out */
    work.flags |= LEON_TONGUE_OUT;
    record->frame = HEAD_FRAME(record) = 14.9F;
    leon_animate(&work, record);
    CHECK_NEAR(record->frame, 15.2F, 0.0001F);
    leon_animate(&work, record);
    CHECK_NEAR(record->frame, 15.2F, 0.0001F);
    CHECK_NEAR(HEAD_FRAME(record), 15.2F, 0.0001F);
    work.flags &= ~LEON_TONGUE_OUT;
    leon_animate(&work, record);
    CHECK_NEAR(record->frame, 15.5F, 0.0001F);
    /* and ends with the head's action */
    record->frame = HEAD_FRAME(record) = 29.8F;
    TASK_TIMER(&work) = 99;
    leon_animate(&work, record);
    CHECK_NEAR(record->frame, 0.1F, 0.0001F);
    CHECK_NEAR(HEAD_FRAME(record), 0.1F, 0.0001F);
    CHECK_INT(TASK_TIMER(&work), 0);
    CHECK_INT(work.flags & LEON_LICKING, 0);
}

/* the head's angles once it has turned all it will toward a target */
static void check_head(Float x, Float y, Float z, Angle pitch, Angle yaw)
{
    int i;

    place(&record->target, work.pos.x + x, work.pos.y + y, work.pos.z + z);
    record->angles[LEON_HEAD_PITCH] = record->angles[LEON_HEAD_YAW] = 0;
    leon_aim_head(&work, record);
    if (pitch > 0x160) {
        CHECK_INT(record->angles[LEON_HEAD_PITCH], 0x160);
    } else if (pitch < -0x160) {
        CHECK_INT(record->angles[LEON_HEAD_PITCH], -0x160);
    }
    if (yaw > 0x1a0) {
        CHECK_INT(record->angles[LEON_HEAD_YAW], 0x1a0);
    } else if (yaw < -0x1a0) {
        CHECK_INT(record->angles[LEON_HEAD_YAW], -0x1a0);
    }
    for (i = 0; i < 99; i++) {
        leon_aim_head(&work, record);
    }
    CHECK_NEAR((Sint16)record->angles[LEON_HEAD_PITCH], pitch, 1);
    CHECK_NEAR((Sint16)record->angles[LEON_HEAD_YAW], yaw, 1);
}

TEST(how_a_leon_aims_its_head)
{
    start();
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    check_head(50.0F, 0.0F, 0.0F, 0, 0);
    /* up and down */
    check_head(50.0F, 50.0F, 0.0F, -0x2000, 0);
    check_head(50.0F, 99999.0F, 0.0F, -0x37ff, 0);
    check_head(50.0F, -20.71F, 0.0F, 0x1000, 0);
    check_head(50.0F, -10.0F, 0.0F, 0x80a, 0);
    check_head(50.0F, -99999.0F, 0.0F, 0x1000, 0);
    /* and to its sides, not as far one way as the other */
    check_head(50.0F, 0.0F, -20.71F, 0, 0x1000);
    check_head(0.0F, 0.0F, -50.0F, 0, 0x2000);
    check_head(50.0F, 0.0F, 50.0F, 0, -0x2000);
    check_head(0.0F, 0.0F, 50.0F, 0, -0x2fff);
    check_head(-50.0F, 0.0F, 1.0F, 0, -0x2fff);
    /* from the body's own heading. its slope counts the wrong way: a body
     * tilted up looks further up at a target level with it */
    work.ang.y = 0x4000;
    work.ang.z = 0x1000;
    check_head(0.0F, 0.0F, -50.0F, -0x1000, 0);
    /* not in a lick */
    record->angles[LEON_HEAD_PITCH] = record->angles[LEON_HEAD_YAW] = 7;
    work.flags |= LEON_LICKING;
    leon_aim_head(&work, record);
    CHECK_INT(record->angles[LEON_HEAD_PITCH], 7);
    CHECK_INT(record->angles[LEON_HEAD_YAW], 7);
}

/* the tail's last ten draws, each segment turned from the one before */
static void check_tail(int at, int yaw, const int *pitches)
{
    int i, heading = 0x4000, pitch = 0;

    CHECK_PTR(drawn[at].what, &leon_tail_segment_model);
    check_point(&drawn[at].x, 0.0F, 0.0F, -3.0F);
    check_point(&drawn[at].y, 0.0F, 3.0F, 0.0F);
    check_point(&drawn[at].z, 1.5F, 0.0F, 0.0F);
    for (i = 0; i < 9; i++) {
        const struct drawn *link = &drawn[at + 1 + i];
        Float size = 1.5F * (2.0F - (0.13F * (i + 1)));

        CHECK_PTR(link->what, &leon_tail_segment_model);
        /* each sits 2.7 behind the last */
        CHECK_NEAR(link->at.x, link[-1].at.x - (2.7F * link[-1].z.x), 0.01F);
        CHECK_NEAR(link->at.y, link[-1].at.y - (2.7F * link[-1].z.y), 0.01F);
        CHECK_NEAR(link->at.z, link[-1].at.z - (2.7F * link[-1].z.z), 0.01F);
        heading += yaw;
        pitch += pitches[i];
        if (yaw == 0) {
            check_point(&link->z, 1.5F * njCos(pitch), -1.5F * njSin(pitch),
                        0.0F);
        } else {
            check_point(&link->z, 1.5F * njSin(heading), 0.0F,
                        1.5F * njCos(heading));
        }
        CHECK_NEAR(njSqrt((link->y.x * link->y.x) + (link->y.y * link->y.y) +
                          (link->y.z * link->y.z)),
                   size, 0.001F);
        CHECK_NEAR(njSqrt((link->x.x * link->x.x) + (link->x.y * link->x.y) +
                          (link->x.z * link->x.z)),
                   size, 0.001F);
        CHECK_FLOAT(link->material[0], FADE(record));
    }
}

static const int flat[9];

/* a leon at (1, 2, 3), its tail about to come out straight */
static void pose(Bool blending)
{
    start();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    place(&record->target, 1.0F, 2.0F, 3.0F);
    CURL(record) = blending ? -0.25F : -0.4F;
    TAIL_LIFT(record) = 0;
    FADE(record) = -0.5F;
    draws = 0;
}

TEST(how_a_leon_draws)
{
    pose(FALSE);
    HEAD_FRAME(record) = 7.0F;
    leon_draw_body(&work, record);
    CHECK_INT(draws, 12);
    CHECK_PTR(drawn[0].what, leon_walk_action);
    CHECK_FLOAT(drawn[0].frame, 0.0F);
    CHECK_PTR(drawn[0].texlist, &e_leon_texlist);
    CHECK_FLOAT(drawn[0].material[0], -0.5F);
    CHECK_FLOAT(material[0], 0.0F);
    check_point(&drawn[0].at, 5.5F, 2.0F, 3.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.5F);
    check_point(&drawn[0].y, 0.0F, 1.5F, 0.0F);
    check_point(&drawn[0].z, 1.5F, 0.0F, 0.0F);
    CHECK_PTR(drawn[1].what, leon_jaw_action);
    CHECK_FLOAT(drawn[1].frame, 7.0F);
    check_point(&drawn[1].at, 7.3F, -2.35F, 3.0F);
    check_point(&drawn[2].at, 5.5F - 8.25F, 5.3F, 3.0F);
    check_tail(2, 0, flat);
    CHECK_FLOAT(CURL(record), 0.0F);
    CHECK_INT(TAIL_LIFT(record), 0x80);
    CHECK_FLOAT(view_radius, 10.0F);
    CHECK_INT(_stack_size_, DEPTH);
    CHECK_INT(own_shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
    CHECK_INT(own_shapes[2].flags & SHAPE_OFF, SHAPE_OFF);
    /* the capsule lies along the tongue, unscaled */
    check_point(&own_shapes[2].center, 1.0F + 6.6F + 0.8F, 5.7F, 3.0F);
    CHECK_INT(own_shapes[2].ang.x, 0x4000);
    CHECK_INT(own_shapes[2].ang.y, 0x4000);
    CHECK_INT(own_shapes[2].ang.z, 0);
    CHECK_FLOAT(own_shapes[2].size_y, 0.85F);
}

TEST(how_a_leon_leans)
{
    pose(FALSE);
    work.ang.x = 0x4000;
    leon_draw_body(&work, record);
    check_point(&drawn[0].y, 0.0F, 0.0F, 1.5F);
    check_point(&own_shapes[2].center, 8.4F, 2.0F, 6.7F);
    CHECK_INT(own_shapes[2].ang.x, 0x8000);
    pose(FALSE);
    work.ang.z = 0x4000;
    leon_draw_body(&work, record);
    check_point(&drawn[0].z, 0.0F, 1.5F, 0.0F);
    check_point(&own_shapes[2].center, 1.0F - 3.7F, 9.4F, 3.0F);
    CHECK_INT(own_shapes[2].ang.z, 0x4000);
    pose(FALSE);
    work.ang.y = 0x4000;
    leon_draw_body(&work, record);
    check_point(&drawn[0].z, 0.0F, 0.0F, -1.5F);
    check_point(&own_shapes[2].center, 1.0F, 5.7F, 3.0F - 7.4F);
    CHECK_INT(own_shapes[2].ang.y, 0x8000);
    pose(FALSE);
    place(&work.scl, 1.0F, 1.5F, 0.16F); /* which springs back at once */
    leon_draw_body(&work, record);
    check_point(&drawn[0].y, 0.0F, 1.5F * 1.468F, 0.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.5F * 0.532F);
    check_point(&drawn[0].z, 1.5F * 0.532F, 0.0F, 0.0F);
}

TEST(where_a_leons_head_goes)
{
    /* its place comes between two frames of the action, the last wrapping */
    pose(FALSE);
    place(&slide, 0.1F, 0.2F, 0.3F);
    record->frame = 4.25F;
    leon_draw_body(&work, record);
    /* the waist at 4.25 and at 5.25, a quarter of the way: at 4.5 */
    check_point(&drawn[1].at, 7.3F + (1.5F * 1.35F), -2.35F + (1.5F * 0.9F),
                3.0F - (1.5F * 0.45F));
    check_point(&own_shapes[2].center, 8.4F + 1.35F, 5.7F + 0.9F, 3.0F - 0.45F);
    pose(FALSE);
    place(&slide, 0.1F, 0.2F, 0.3F);
    record->frame = 19.5F;
    leon_draw_body(&work, record);
    /* half of 19.5 and half of 0.5 */
    check_point(&drawn[1].at, 7.3F + (1.5F * 3.0F), -2.35F + (1.5F * 2.0F),
                3.0F - (1.5F * 1.0F));
    check_point(&own_shapes[2].center, 8.4F + 3.0F, 5.7F + 2.0F, 3.0F - 1.0F);
    /* a frame past the last wraps to the first */
    pose(FALSE);
    place(&slide, 0.1F, 0.2F, 0.3F);
    record->frame = 19.0F;
    leon_draw_body(&work, record);
    check_point(&drawn[1].at, 7.3F + (1.5F * 5.7F), -2.35F + (1.5F * 3.8F),
                3.0F - (1.5F * 1.9F));
}

TEST(how_a_leons_head_turns)
{
    pose(FALSE);
    record->angles[LEON_HEAD_YAW] = 0x2000;
    leon_draw_body(&work, record);
    check_point(&drawn[1].z, 1.06066F, 0.0F, -1.06066F);
    check_tail(2, -0x400, flat);
    CHECK_INT(own_shapes[2].ang.y, 0x6000);
    check_point(&own_shapes[2].center, 1.0F + 0.4F + (7.0F * 0.70711F), 5.7F,
                3.0F - (7.0F * 0.70711F));
    pose(FALSE);
    record->angles[LEON_HEAD_YAW] = -0x2000;
    leon_draw_body(&work, record);
    check_tail(2, 0x400, flat);
    {
        /* its pitch, a quarter of the head's, in every segment's turn */
        static const int up[9] = {-0x400, -0x400, -0x400, -0x400, -0x400,
                                  -0x400, -0x400, -0x400, -0x400};
        static const int curled[9] = {182,  364,  546,  728, 910,
                                      1092, 1274, 1456, 1638};

        pose(FALSE);
        record->angles[LEON_HEAD_PITCH] = 0x1000;
        leon_draw_body(&work, record);
        check_tail(2, 0, up);
        check_point(&drawn[1].z, 1.5F * njCos(0x1000), -1.5F * njSin(0x1000),
                    0.0F);
        CHECK_INT(own_shapes[2].ang.x, 0x5000);
        check_point(&own_shapes[2].center,
                    1.4F + (7.0F * njCos(0x1000)) + (1.8F * njSin(0x1000)),
                    3.9F + (1.8F * njCos(0x1000)) - (7.0F * njSin(0x1000)),
                    3.0F);
        /* and its curl, more in each */
        pose(FALSE);
        CURL(record) = 0.6F;
        leon_draw_body(&work, record);
        CHECK_NEAR(CURL(record), 1.0F, 0.0001F);
        check_tail(2, 0, curled);
        /* the sway adds to it */
        pose(FALSE);
        CURL(record) = 0.0F;
        record->phase = 0x4000;
        leon_draw_body(&work, record);
        check_tail(2, 0, curled);
    }
}

TEST(how_the_tongue_draws)
{
    int blending;

    for (blending = 0; blending < 2; blending++) {
        Float tip = blending ? 11.0F : 10.95F;

        pose(blending);
        CURL(record) = 0.8F;
        TAIL_LIFT(record) = 0x500;
        place(&jaw_at, 0.0F, 1.0F, 2.0F);
        work.flags |= LEON_TONGUE_OUT;
        own_shapes[1].flags |= SHAPE_OFF;
        own_shapes[2].flags |= SHAPE_OFF;
        TONGUE_LENGTH(record) = 10.0F;
        if (blending) {
            leon_draw_blend(&work, record);
        } else {
            leon_draw_body(&work, record);
        }
        CHECK_INT(draws, 14);
        /* from the jaw's node, a little down */
        CHECK_PTR(drawn[2].what, &leon_tongue_model);
        check_point(&drawn[2].at, 7.3F + 5.4F + (7.5F * njCos(0x400)),
                    -2.35F - 0.9F - (7.5F * njSin(0x400)), 3.0F);
        check_point(&drawn[2].z, 15.0F * njCos(0x400), -15.0F * njSin(0x400),
                    0.0F);
        CHECK_NEAR(drawn[2].z.y, -15.0F * njSin(0x400), 3.0e-4F);
        check_point(&drawn[2].x, 0.0F, 0.0F, -1.5F);
        CHECK_PTR(drawn[3].what, &leon_tongue_tip_model);
        check_point(&drawn[3].at,
                    7.3F + 5.4F + (1.5F * (tip + 1.0F) * njCos(0x400)),
                    -2.35F - 0.9F - (1.5F * (tip + 1.0F) * njSin(0x400)), 3.0F);
        check_point(&drawn[3].x, 0.0F, 0.0F, -1.5F);
        CHECK_NEAR(CURL(record), 0.0F, 0.0001F);
        CHECK_INT(TAIL_LIFT(record), 0x300);
        CHECK_INT(own_shapes[1].flags & SHAPE_OFF, blending ? SHAPE_OFF : 0);
        CHECK_INT(own_shapes[2].flags & SHAPE_OFF, blending ? SHAPE_OFF : 0);
        if (!blending) {
            check_point(&own_shapes[2].center, 1.0F + 6.6F + 8.0F, 5.7F, 3.0F);
            CHECK_FLOAT(own_shapes[2].size_y, 8.5F);
        }
        CHECK_INT(_stack_size_, DEPTH);
        /* the tail straightens as far as it goes */
        if (blending) {
            leon_draw_blend(&work, record);
        } else {
            leon_draw_body(&work, record);
        }
        CHECK_FLOAT(CURL(record), -0.6F);
        CHECK_INT(TAIL_LIFT(record), 0x200);
        /* and curls again */
        work.flags &= ~LEON_TONGUE_OUT;
        CURL(record) = 6.4F;
        TAIL_LIFT(record) = 0x1090;
        if (blending) {
            leon_draw_blend(&work, record);
            CHECK_INT(TAIL_LIFT(record), 0x10b0);
            TAIL_LIFT(record) = 0x10f0;
            leon_draw_blend(&work, record);
        } else {
            leon_draw_body(&work, record);
        }
        CHECK_FLOAT(CURL(record), 6.5F);
        CHECK_INT(TAIL_LIFT(record), 0x1100);
    }
}

TEST(how_a_leon_blends)
{
    pose(TRUE);
    record->next_action = &leon_lick_action;
    record->frame = 4.0F;
    BLEND(record) = 0.18F;
    HEAD_FRAME(record) = 7.0F;
    place(&slide, 0.1F, 0.2F, 0.3F);
    work.submode = LEON_BLENDING;
    leon_draw_blend(&work, record);
    CHECK_INT(draws, 12);
    CHECK_PTR(drawn[0].what, &walk_object);
    CHECK_NEAR(link_ratio, 0.18F, 0.0001F);
    CHECK_PTR(linked.motion[0], &walk_motion);
    CHECK_PTR(linked.motion[1], &lick_motion);
    CHECK_FLOAT(linked.frame[0], 4.0F);
    CHECK_FLOAT(linked.frame[1], 0.0F);
    CHECK_PTR(drawn[0].texlist, &e_leon_texlist);
    CHECK_FLOAT(drawn[0].material[0], -0.5F);
    CHECK_FLOAT(material[0], 0.0F);
    check_point(&drawn[0].at, 5.5F, 2.0F, 3.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.5F);
    CHECK_NEAR(BLEND(record), 0.25F, 0.0001F);
    CHECK_INT(work.submode, LEON_BLENDING);
    CHECK_PTR(drawn[1].what, leon_jaw_action);
    CHECK_FLOAT(drawn[1].frame, 7.0F);
    /* three quarters of the waist at 4 */
    check_point(&drawn[1].at, 7.3F + (1.5F * 0.9F), -2.35F + (1.5F * 0.6F),
                3.0F - (1.5F * 0.3F));
    check_tail(2, 0, flat);
    CHECK_FLOAT(CURL(record), 0.0F);
    CHECK_INT(TAIL_LIFT(record), 0x20);
    CHECK_INT(_stack_size_, DEPTH);
    /* the end of the blend starts the next action */
    BLEND(record) = 0.94F;
    draws = 0;
    leon_draw_blend(&work, record);
    CHECK_FLOAT(BLEND(record), 0.0F);
    CHECK_FLOAT(record->frame, 0.0F);
    CHECK_INT(work.submode, LEON_PLAYING);
    CHECK_PTR(record->action, &leon_lick_action);
}

TEST(how_a_blending_leon_leans)
{
    static const int up[9] = {-0x400, -0x400, -0x400, -0x400, -0x400,
                              -0x400, -0x400, -0x400, -0x400};
    static const int curled[9] = {182,  364,  546,  728, 910,
                                  1092, 1274, 1456, 1638};

    pose(TRUE);
    work.ang.x = 0x4000;
    leon_draw_blend(&work, record);
    check_point(&drawn[0].y, 0.0F, 0.0F, 1.5F);
    pose(TRUE);
    work.ang.z = 0x4000;
    leon_draw_blend(&work, record);
    check_point(&drawn[0].z, 0.0F, 1.5F, 0.0F);
    pose(TRUE);
    work.ang.y = 0x4000;
    leon_draw_blend(&work, record);
    check_point(&drawn[0].z, 0.0F, 0.0F, -1.5F);
    pose(TRUE);
    place(&work.scl, 1.0F, 1.5F, 0.16F);
    leon_draw_blend(&work, record);
    check_point(&drawn[0].y, 0.0F, 1.5F * 1.468F, 0.0F);
    check_point(&drawn[0].x, 0.0F, 0.0F, -1.5F * 0.532F);
    check_point(&drawn[0].z, 1.5F * 0.532F, 0.0F, 0.0F);
    pose(TRUE);
    record->angles[LEON_HEAD_YAW] = 0x2000;
    leon_draw_blend(&work, record);
    check_point(&drawn[1].z, 1.06066F, 0.0F, -1.06066F);
    check_tail(2, -0x400, flat);
    pose(TRUE);
    record->angles[LEON_HEAD_PITCH] = 0x1000;
    leon_draw_blend(&work, record);
    check_point(&drawn[1].z, 1.5F * njCos(0x1000), -1.5F * njSin(0x1000), 0.0F);
    check_tail(2, 0, up);
    pose(TRUE);
    CURL(record) = 0.75F;
    leon_draw_blend(&work, record);
    check_tail(2, 0, curled);
    pose(TRUE);
    CURL(record) = 0.15F;
    record->phase = 0x4000;
    leon_draw_blend(&work, record);
    check_tail(2, 0, curled);
}

/* only a frame's first step draws, or its second into the split frame's
 * later picture, from copies the step after knows nothing of */
TEST(which_steps_draw_a_leon)
{
    int blending;

    for (blending = 0; blending < 2; blending++) {
        void (*draw)(struct task_work *of, struct lockon_target *its) =
            blending ? leon_draw_blend : leon_draw_body;

        pose(blending);
        work.submode = LEON_BLENDING;
        work.flags |= LEON_TONGUE_OUT;
        own_shapes[1].flags |= SHAPE_OFF;
        own_shapes[2].flags |= SHAPE_OFF;
        place(&own_shapes[1].center, 5.0F, 5.0F, 5.0F);
        place(&own_shapes[2].center, 7.0F, 7.0F, 7.0F);
        work.scl.y = 1.5F;
        in_view_any = FALSE;
        draw(&work, record);
        CHECK_INT(draws, 0);
        frame_step = 1;
        frame_later_draws = TRUE;
        draw(&work, record);
        CHECK_INT(draws, 0);
        CHECK_INT(untimed, 0);
        CHECK_INT(untimed_begins, 1);
        in_view_any = TRUE;
        draw(&work, record);
        CHECK_INT(draws, 14);
        CHECK_INT(untimed, 0);
        CHECK_INT(untimed_begins, 2);
        CHECK_FLOAT(CURL(record), blending ? -0.25F : -0.4F);
        CHECK_FLOAT(BLEND(record), 0.0F);
        CHECK_FLOAT(work.scl.y, 1.5F);
        CHECK_INT(own_shapes[1].flags & SHAPE_OFF, SHAPE_OFF);
        CHECK_INT(own_shapes[2].flags & SHAPE_OFF, SHAPE_OFF);
        CHECK_FLOAT(own_shapes[1].center.x, 5.0F);
        CHECK_FLOAT(own_shapes[2].center.x, 7.0F);
        frame_step = 2;
        draw(&work, record);
        frame_step = 1;
        frame_later_draws = FALSE;
        draw(&work, record);
        CHECK_INT(draws, 14);
        CHECK_INT(untimed_begins, 2);
        frame_step = 0;
        draw(&work, record);
        CHECK_INT(draws, 28);
        CHECK_INT(untimed_begins, 2);
        CHECK(work.scl.y != 1.5F);
    }
}

#ifdef SA_US
TEST(a_paused_leon_holds_its_tail)
{
    pose(FALSE);
    held = TRUE;
    own_shapes[1].flags &= ~SHAPE_OFF;
    leon_draw_body(&work, record);
    CHECK_FLOAT(CURL(record), -0.4F);
    CHECK_INT(TAIL_LIFT(record), 0);
    CHECK_INT(own_shapes[1].flags & SHAPE_OFF, 0);
    CHECK_INT(draws, 12);
    pose(TRUE);
    held = TRUE;
    BLEND(record) = 0.94F;
    work.submode = LEON_BLENDING;
    leon_draw_blend(&work, record);
    CHECK_FLOAT(CURL(record), -0.25F);
    CHECK_INT(TAIL_LIFT(record), 0);
    CHECK_NEAR(BLEND(record), 0.94F, 0.0001F);
    CHECK_INT(work.submode, LEON_BLENDING);
    CHECK_INT(draws, 12);
}
#endif

TEST(how_a_leon_fades)
{
    start();
    FADE(record) = -0.5F;
    leon_fade(&work, record);
    CHECK_NEAR(FADE(record), -0.518F, 0.0001F);
    FADE(record) = -0.99F;
    leon_fade(&work, record);
    CHECK_FLOAT(FADE(record), -1.0F);
    work.flags &= ~LEON_HIDDEN;
    leon_fade(&work, record);
    CHECK_NEAR(FADE(record), -0.988F, 0.0001F);
    FADE(record) = -0.01F;
    leon_fade(&work, record);
    CHECK_FLOAT(FADE(record), 0.0F);
}

TEST(a_leon_waits)
{
    start();
    step();
    CHECK_INT(work.mode, LEON_WAIT);
    CHECK_NEAR(work.pos.x, 0.4F, 0.0001F);
    CHECK_NEAR(work.pos.y, -0.18F, 0.0001F);
    CHECK_INT(draws, 12);
    CHECK_INT(record->phase, 0x880);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(registers, 0);
    CHECK_INT(piece_found, 5);
    CHECK_FLOAT(leave_range, 490000.0F);
    CHECK_NEAR(record->last_pos.x, 0.4F, 0.0001F);
#ifdef SA_US
    CHECK_PTR(self.draw, leon_body_draw);
    draws = 0;
    self.draw(&self);
    CHECK_INT(draws, 12);
#endif
    place(&players[0].pos, 300.8F, 0.0F, 0.0F);
    step();
    CHECK_INT(work.mode, LEON_WAIT);
    place(&players[0].pos, 300.8F, 0.0F, 0.0F);
    step();
    CHECK_INT(work.mode, LEON_STALK);
    CHECK_INT(record->last_mode, LEON_WAIT);
    CHECK_INT(TASK_TIMER(&work), 1);
    leaving = TRUE;
    step();
    CHECK_INT(draws, 0);
    CHECK_INT(TASK_TIMER(&work), 1);
}

TEST(whom_a_leon_targets)
{
    start();
    place(&players[0].pos, 100.0F, 20.0F, 30.0F);
    MOVE_RANGE(record) = 50.0F;
    SPOT(record) = 1;
    work.flags |= LEON_FOUND;
    place(&on_screen_at, 320.0F, 240.0F, 0.0F);
    leon_pick_target(&work, record);
    check_point(&record->target, 100.0F, 20.0F, 30.0F);
    CHECK_INT(work.flags & LEON_ON_SCREEN, LEON_ON_SCREEN);
    CHECK_INT(work.flags & LEON_FOUND, LEON_FOUND);
    place(&on_screen_at, FAR_OFF, 240.0F, 0.0F);
    leon_pick_target(&work, record);
    check_point(&record->target, 120.0F, 20.0F, -10.0F);
    CHECK_INT(work.flags & (LEON_ON_SCREEN | LEON_FOUND), 0);
    /* home, too far from it */
    place(&record->home, 0.0F, 0.0F, 150.0F);
    leon_pick_target(&work, record);
    check_point(&record->target, 120.0F, 20.0F, -10.0F);
    place(&record->home, 0.0F, 0.0F, 150.1F);
    leon_pick_target(&work, record);
    check_point(&record->target, 0.0F, 0.0F, 150.1F);
}

/* a leon stalking, on screen, its player along -z */
static void stalk(void)
{
    start();
    work.mode = LEON_STALK;
    place(&on_screen_at, 320.0F, 240.0F, 0.0F);
    place(&players[0].pos, -20.0F, 0.0F, -60.0F);
    MOVE_RANGE(record) = 1000.0F;
    SPOT(record) = 1; /* 20 along x and -40 along z from the player */
}

TEST(a_leon_stalks)
{
    stalk();
    step();
    CHECK_INT(work.mode, LEON_STALK);
    CHECK_INT(work.ang.y, 0xe0);
    CHECK_INT(record->angles[LEON_HEAD_YAW], 0x1a0);
    CHECK_FLOAT(record->frame, 2.5F);
    CHECK_NEAR(work.pos.x, 0.5F, 0.001F);
    CHECK(record->motion.accel.x > 0.09F);
    CHECK_INT(draws, 0); /* wholly hidden */
#ifdef SA_US
    CHECK_PTR(self.draw, leon_body_draw);
#endif
    FADE(record) = -0.98F;
    step();
    CHECK_INT(draws, 12);
    FADE(record) = -0.99F;
    step();
    CHECK_INT(draws, 0);
    work.submode = LEON_BLENDING;
    step();
    CHECK_INT(draws, 12);
    CHECK_PTR(drawn[0].what, &walk_object);
#ifdef SA_US
    CHECK_PTR(self.draw, leon_blend_draw);
    draws = 0;
    self.draw(&self);
    CHECK_INT(draws, 12);
#endif
}

TEST(when_a_leon_shows_itself)
{
    stalk();
    TASK_TIMER(&work) = 60;
    step();
    CHECK_INT(work.flags & LEON_HIDDEN, LEON_HIDDEN);
    place(&on_screen_at, FAR_OFF, 0.0F, 0.0F);
    SEARCH_RANGE(record) = 110.0F;
    step();
    CHECK_INT(work.flags & LEON_HIDDEN, LEON_HIDDEN);
    place(&on_screen_at, 320.0F, 240.0F, 0.0F);
    SEARCH_RANGE(record) = 90.0F;
    step();
    CHECK_INT(work.flags & LEON_HIDDEN, LEON_HIDDEN);
    SEARCH_RANGE(record) = 110.0F;
    step();
    CHECK_INT(work.flags & (LEON_HIDDEN | LEON_FOUND), LEON_FOUND);
    /* it faces the player at once */
    CHECK_INT(work.ang.y, record->aim_y);
    CHECK(angle_distance(work.ang.y, 0x4000) > 0x700);
    CHECK(angle_distance(work.ang.y, 0x4000) < 0x1800);
    CHECK_INT(work.mode, LEON_STALK);
    /* and licks once it shows */
    TASK_TIMER(&work) = 9;
    FADE(record) = -0.1F;
    step();
    CHECK_INT(work.mode, LEON_STALK);
    FADE(record) = -0.099F;
    LICKS(&work) = 9;
    work.flags |= LEON_LICKING;
    step();
    CHECK_INT(work.mode, LEON_LICK);
    CHECK_INT(record->last_mode, LEON_STALK);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(LICKS(&work), 0);
    CHECK_PTR(record->action, leon_walk_action);
    CHECK_PTR(record->next_action, &leon_lick_action);
    CHECK_INT(work.submode, LEON_BLENDING);
    CHECK_INT(work.flags & LEON_LICKING, 0);
#ifdef SA_US
    CHECK_PTR(self.draw, leon_blend_draw);
#endif
}

/* a leon that has just shown itself */
static void lick(void)
{
    stalk();
    work.mode = LEON_LICK;
    work.submode = LEON_BLENDING;
    work.flags &= ~LEON_HIDDEN;
    record->next_action = &leon_lick_action;
    FADE(record) = 0.0F;
}

TEST(a_leon_licks)
{
    int i, licked = 0;
    int out = 0;

    lick();
    /* two steps to a frame, as the stages run: the blend, drawn on each
     * first one, outlasts the wait for a lick */
    for (i = 0; work.mode == LEON_LICK; i++) {
        CHECK(i < 2000);
        frame_step = i % 2;
        step();
        if (work.flags & LEON_TONGUE_OUT) {
            out = 1;
        } else if (out) {
            out = 0;
            licked++;
        }
        check_point(&record->target, -20.0F, 0.0F, -60.0F);
    }
    CHECK_INT(licked, 1);
    CHECK_INT(work.mode, LEON_STALK);
    CHECK_INT(record->last_mode, LEON_LICK);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(LICKS(&work), 0);
    CHECK_PTR(record->next_action, leon_walk_action);
    CHECK_INT(work.submode, LEON_BLENDING);
    CHECK_INT(work.flags & (LEON_LICKING | LEON_HIDDEN), LEON_HIDDEN);
#ifdef SA_US
    CHECK_PTR(self.draw, leon_blend_draw);
#endif
}

/* with one step to a frame, the blend ends at step 15, before the lick may
 * start at 21, and the leon hides again without one */
TEST(a_leon_drawn_each_step_never_licks)
{
    int i;

    lick();
    for (i = 0; work.mode == LEON_LICK; i++) {
        CHECK(i < 2000);
        step();
        CHECK_INT(work.flags & (LEON_TONGUE_OUT | LEON_LICKING), 0);
    }
    CHECK_INT(i, 16);
}

TEST(three_licks_end_it)
{
    lick();
    work.submode = LEON_PLAYING;
    work.flags |= LEON_LICKING;
    record->action = &leon_lick_action;
    LICKS(&work) = 2;
    step();
    CHECK_INT(work.mode, LEON_LICK);
    CHECK_INT(draws, 12);
#ifdef SA_US
    CHECK_PTR(self.draw, leon_body_draw);
#endif
    LICKS(&work) = 3;
    step();
    CHECK_INT(work.mode, LEON_STALK);
}

TEST(when_a_leon_can_be_touched)
{
    static const Float fades[4] = {-0.79F, -0.77F, -0.1F, 0.0F};
    int i;

    for (i = 0; i < 4; i++) {
        lick();
        FADE(record) = fades[i];
        work.flags |= i < 2 ? LEON_HIDDEN : 0;
        own_shapes[0].levels = SHAPE_HURTS_PLAYERS | ATTACK(2) | GUARD(1);
        step();
        CHECK_INT(registers, i == 0 ? 0 : 1);
        CHECK_INT(own_shapes[0].levels & ~(SHAPE_ATTACK | SHAPE_GUARD),
                  SHAPE_HURTS_PLAYERS);
        CHECK_INT(own_shapes[0].levels & (SHAPE_ATTACK | SHAPE_GUARD),
                  i == 0   ? (ATTACK(2) | GUARD(1))
                  : i == 3 ? ATTACK(1)
                           : GUARD(3));
    }
    lick();
    work.flags &= ~LEON_SOLID;
    step();
    CHECK_INT(registers, 0);
}

TEST(a_leon_is_beaten)
{
    lick();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    hit_by(COLLISION_PLAYER);
    self.work->collision->owner = &self;
    work.flags &= ~COLLISION_DAMAGED;
    collision.flags |= COLLISION_HIT;
    leon_take_hit(&work, record);
    CHECK_INT(work.mode, LEON_LICK);
#ifndef SA_US
    work.flags |= COLLISION_DAMAGED;
    collision.flags &= ~COLLISION_HIT;
    leon_take_hit(&work, record);
    CHECK_INT(work.mode, LEON_LICK);
#endif
    work.flags |= COLLISION_DAMAGED;
    collision.flags |= COLLISION_HIT;
    self.draw = leon_destroy;
    step();
    CHECK_INT(work.vars.b[1], 0);
    CHECK_INT(work.vars.b[2], 1);
    CHECK_FLOAT(work.scl.z, 0.35F);
    CHECK_INT(work.flags & LEON_SOLID, 0);
    CHECK_INT(explosions, 1);
    check_point(&explosion_at, 1.0F, 7.0F, 3.0F);
    CHECK_FLOAT(explosion_scale, 1.4F);
    CHECK_INT(animals, 1);
    CHECK_INT(animal_kind, 15);
    check_point(&animal_at, 1.0F, 17.0F, 3.0F);
    CHECK_INT(made, DEBRIS_COUNT);
    CHECK_INT(piece_taken, 5);
    CHECK_INT(kills, 1);
    CHECK_INT(registers, 0);
#ifdef SA_US
    CHECK(self.draw == NULL);
#endif
}

TEST(a_hit_leon_walks_on)
{
    int i;

    start();
    work.mode = LEON_HIT;
    for (i = 0; work.mode == LEON_HIT; i++) {
        CHECK(i < 99);
        step();
        CHECK_INT(draws, 12);
    }
    CHECK_INT(i, 12);
    CHECK_INT(work.mode, LEON_BURST);
    CHECK_NEAR(work.pos.x, 12 * 0.4F, 0.01F);
#ifdef SA_US
    CHECK_PTR(self.draw, leon_body_draw);
#endif
}

static void check_ring(int from, Float radius, Float y)
{
    int i;

    for (i = 0; i < 32; i++) {
        check_point(&lines[from + i].from, 100.0F + (radius * njCos(i * 0x800)),
                    200.0F + y, 300.0F - (radius * njSin(i * 0x800)));
        check_point(&lines[from + i].to,
                    100.0F + (radius * njCos((i + 1) * 0x800)), 200.0F + y,
                    300.0F - (radius * njSin((i + 1) * 0x800)));
    }
}

TEST(a_leon_in_the_editor)
{
    static const char *const off[6] = {"->             ", "-> ROT Y       ",
                                       "-> EMERALD     ", "->             ",
                                       "->             ", "-> MOVE RANGE "};
    static const char *const on[6] = {"->             ", "-> ROT Y       ",
                                      "-> EMERALD     ", "->             ",
                                      "-> SEARCH RANGE", "-> MOVE RANGE "};

    start();
    edit_mode = 1;
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    place(&work.scl, 1.0F, 10.0F, 20.0F);
    work.ang.y = 0x4000;
    step();
    CHECK_INT(line_count, 32);
    check_ring(0, 120.0F, 0.0F);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, leon_walk_action);
    CHECK_FLOAT(drawn[0].frame, 1.0F);
    CHECK_PTR(drawn[0].texlist, &e_leon_texlist);
    check_point(&drawn[0].at, 100.0F, 200.0F, 300.0F);
    check_point(&drawn[0].z, 0.0F, 0.0F, -1.0F);
    CHECK_INT(prints, 0);
    placing = TRUE;
    line_count = 0;
    work.tick = 25;
    step();
    CHECK_INT(prints, 7);
    check_print(0, 8, 8, "<      >");
    check_notes(1, off);
    CHECK_INT(line_count, 32);
    CHECK_INT(work.tick, 26);
    line_count = 0;
    step();
    CHECK_INT(prints, 14);
    check_print(7, 8, 8, "< LEON >");
    check_notes(8, on);
    CHECK_INT(line_count, 64);
    check_ring(0, 110.0F, 3.0F);
    check_ring(32, 120.0F, 0.0F);
    work.tick = 50;
    step();
    CHECK_INT(work.tick, 51);
    step();
    CHECK_INT(work.tick, 0);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(a_leon_creeps_along_an_axis)
{
    int i;

    for (i = 0; i < 2; i++) {
        start();
        work.ang.y = i * 0x4000;
        leon_creep(&work, record);
        check_point(&record->motion.accel, i ? 0.0F : 0.1F, 0.0F,
                    i ? -0.1F : 0.0F);
    }
}

TEST(a_tongue_just_back)
{
    start();
    work.flags |= LEON_TONGUE_OUT;
    TONGUE_SPEED(record) = 0.0055F;
    leon_shoot_tongue(&work, record);
    CHECK_FLOAT(TONGUE_LENGTH(record), 1.0F);
    CHECK_INT(work.flags & LEON_TONGUE_OUT, LEON_TONGUE_OUT);
    CHECK_INT(LICKS(&work), 0);
}

TEST(just_at_a_licks_frames)
{
    start();
    work.mode = LEON_LICK;
    record->action = &leon_lick_action;
    work.flags |= LEON_TONGUE_OUT | LEON_LICKING;
    TONGUE_LENGTH(record) = 20.0F;
    record->frame = 15.0F;
    leon_animate(&work, record);
    CHECK_FLOAT(record->frame, 15.0F);
    work.flags &= ~LEON_TONGUE_OUT;
    HEAD_FRAME(record) = just_before(30.0F, 0.3F);
    leon_animate(&work, record);
    CHECK_FLOAT(HEAD_FRAME(record), 0.0F);
    CHECK_INT(work.flags & LEON_LICKING, 0);
}

/* to the angle, by the body's own turn from a target along x */
TEST(how_far_a_head_turns)
{
    static const int turns[8] = {-0x3000, -0x1001, -0x1000, -0xfff,
                                 0x37fe,  0x37ff,  0x3800,  0x3801};
    int i, k;

    for (i = 0; i < 8; i++) {
        start();
        place(&record->target, 50.0F, 0.0F, 0.0F);
        work.ang.z = turns[i];
        for (k = 0; k < 99; k++) {
            leon_aim_head(&work, record);
        }
        CHECK_INT((Sint16)record->angles[LEON_HEAD_PITCH],
                  turns[i] < -0x1000  ? 0x1000
                  : turns[i] > 0x37ff ? -0x37ff
                                      : -turns[i]);
    }
    for (i = -2; i < 3; i++) {
        start();
        place(&record->target, 50.0F, 0.0F, 0.0F);
        work.ang.y = 0x2fff + i;
        for (k = 0; k < 99; k++) {
            leon_aim_head(&work, record);
        }
        CHECK_INT((Sint16)record->angles[LEON_HEAD_YAW],
                  i > 0 ? -0x2fff : -0x2fff - i);
        work.ang.y = -0x2000 + i;
        for (k = 0; k < 99; k++) {
            leon_aim_head(&work, record);
        }
        CHECK_INT((Sint16)record->angles[LEON_HEAD_YAW],
                  i < 0 ? 0x2000 : 0x2000 - i);
    }
}

/* too small a turn of the head to share leaves the tail straight */
TEST(a_head_just_off)
{
    int blending;

    for (blending = 0; blending < 2; blending++) {
        pose(blending);
        record->angles[LEON_HEAD_PITCH] = 3;
        record->angles[LEON_HEAD_YAW] = 7;
        if (blending) {
            leon_draw_blend(&work, record);
        } else {
            leon_draw_body(&work, record);
        }
        CHECK_NEAR(drawn[11].z.x, 1.5F, 3.0e-4F);
        CHECK_NEAR(drawn[11].z.y, 0.0F, 3.0e-4F);
        CHECK_NEAR(drawn[11].z.z, 0.0F, 3.0e-4F);
    }
}

TEST(between_two_waists)
{
    pose(TRUE);
    record->next_action = &leon_lick_action;
    BLEND(record) = 0.18F;
    place(&lick_waist, 4.0F, 8.0F, 12.0F);
    leon_draw_blend(&work, record);
    check_point(&drawn[1].at, 7.3F + (1.5F * 3.0F), -2.35F + (1.5F * 2.0F),
                3.0F - (1.5F * 1.0F));
    /* one just whole still blends */
    work.submode = LEON_BLENDING;
    BLEND(record) = just_before(1.0F, 0.07F);
    leon_draw_blend(&work, record);
    CHECK_FLOAT(BLEND(record), 1.0F);
    CHECK_INT(work.submode, LEON_BLENDING);
}

TEST(just_at_a_leons_ranges)
{
    NJS_POINT3 at;

    start();
    step();
    at = work.pos;
    start();
    players[0].pos = at;
    players[0].pos.z += 300.0F;
    step();
    CHECK_FLOAT(enemy_player_distance2(&work, 0), 90000.0F);
    CHECK_INT(work.mode, LEON_WAIT);
    /* a target it has found, straight ahead */
    at.x = at.y = 0.0F;
    for (;;) {
        stalk();
        work.flags |= LEON_FOUND;
        TASK_TIMER(&work) = 61;
        players[0].pos = at;
        players[0].pos.x += 100.0F;
        SEARCH_RANGE(record) = 0.0F;
        if (at.x != 0.0F) {
            break;
        }
        step();
        at = work.pos;
    }
    SEARCH_RANGE(record) = players[0].pos.x - at.x;
    step();
    CHECK_FLOAT(work.pos.x, at.x);
    CHECK_FLOAT(enemy_target_distance2(&work, record),
                SEARCH_RANGE(record) * SEARCH_RANGE(record));
    CHECK_INT(work.flags & LEON_HIDDEN, LEON_HIDDEN);
    /* and it shows at 61 */
    SEARCH_RANGE(record) = 200.0F;
    TASK_TIMER(&work) = 61;
    step();
    CHECK_INT(work.flags & LEON_HIDDEN, 0);
    /* one that shows looks for no one */
    stalk();
    work.flags &= ~LEON_HIDDEN;
    SEARCH_RANGE(record) = 200.0F;
    TASK_TIMER(&work) = 61;
    step();
    CHECK_INT(work.flags & LEON_FOUND, 0);
}

TEST(a_leon_just_seen_is_no_touch)
{
    lick();
    FADE(record) = just_before(-0.8F, 0.012F);
    step();
    CHECK_FLOAT(FADE(record), -0.8F);
    CHECK_INT(registers, 0);
}
