/* modules/stg09/drop_target.c: a row of three targets that drop when hit */
#include "check.h"

#include "stg09/drop_target.c"

#include "src/object/objects.h"

static struct task_work camera;
struct task_work *camera_work = &camera;
static int act = 2;

#define PIECE_TASK(i) (&MADE(i)->task)
#define UP                                                                     \
    (CASINO_DROP_TARGET_0_UP | CASINO_DROP_TARGET_1_UP |                       \
     CASINO_DROP_TARGET_2_UP)
#define BOTH (CASINO_COUNTDOWN_ACT2_4 | CASINO_COUNTDOWN_ACT3_2)

Uint16 stage_get_stage_act(void)
{
    return STAGE_ACT(STAGE_CASINO, act);
}

Float pinball_player_speed(void)
{
    return 3.0F;
}

void pinball_give_rings(Uint8 rings)
{
    say("rings %d;", rings);
}

void pinball_history_restore(void)
{
    say("back;");
}

void player_send_flying(Uint8 player, NJS_VECTOR *speed, const Angle *ang,
                        Sint16 steps)
{
    CHECK_INT(player, 0);
    CHECK_INT(steps, 0);
    CHECK_INT(ang[0] | ang[2], 0);
    CHECK_VEC(*speed, 1.5F, 0.0F, 0.0F, 0.0F);
    say("fly %d;", (int)ang[1]);
}

static void begin(void (*start)(struct task *task))
{
    int i;

    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    casino_flags = CASINO_COUNTDOWNS_HELD;
    pinball_target_bonuses = 0;
    pinball_view = 0;
    memset(&WORK->vars, 0, sizeof WORK->vars);
    WORK->flags = DROP_TARGET_ALL_DOWN;
    WORK->tick = 0;
    WORK->submode = 7;
    start(SELF);
    CHECK_INT(casino_flags, UP | CASINO_HISTORY_RECORDING);
    CHECK_INT(WORK->flags, 0);
    CHECK_INT(made, 4);
    for (i = 0; i < 3; i++) {
        CHECK_PTR(PIECE_TASK(i)->step, drop_target_piece_run);
        CHECK_INT(MADE(i)->body.work.collision->shapes->flags & SHAPE_OFF, 0);
        MADE(i)->body.work.collision->flags = 0;
    }
    world_log[0] = 0;
}

static void hit(int piece)
{
    struct task *task = PIECE_TASK(piece);

    touch(task->work->collision, &players[0].task);
    task->step(task);
    task->work->collision->flags = 0;
}

/* a step of the row, whose log leaves out its children's */
static void row(void)
{
    world_log[0] = 0;
    SELF->step(SELF);
    CHECK(strncmp(world_log, "step children;", 14) == 0);
    memmove(world_log, world_log + 14, strlen(world_log + 14) + 1);
}

TEST(a_hit_piece_sinks_and_sends_the_player_off)
{
    static const Uint32 up[3] = {CASINO_DROP_TARGET_0_UP,
                                 CASINO_DROP_TARGET_1_UP,
                                 CASINO_DROP_TARGET_2_UP};
    static const int sinking[3] = {DROP_TARGET_0_SINKING, DROP_TARGET_1_SINKING,
                                   DROP_TARGET_2_SINKING};
    static const int down[3] = {DROP_TARGET_0_DOWN, DROP_TARGET_1_DOWN,
                                DROP_TARGET_2_DOWN};
    int piece, i;
    Float *sunk;

    for (piece = 0; piece < 3; piece++) {
        begin(drop_target_step);
        sunk = piece == 0   ? &VARS(WORK)->sunk
               : piece == 1 ? &SUNK_1(WORK)
                            : &SUNK_2(WORK);
        PLAYER(0)->ang.y = 0x1234;
        hit(piece);
        CHECK_LOG("fly %d;sound 242;rings 1;", -0x1234);
        CHECK_INT(WORK->flags, sinking[piece]);
        hit(piece); /* once is enough */
        CHECK_LOG("%s", "");
        for (i = 1; i <= 8; i++) {
            row();
            CHECK_FLOAT(*sunk, -1.0F * i);
            CHECK_INT(WORK->flags, sinking[piece]);
        }
        row();
        CHECK_FLOAT(*sunk, -8.0F);
        CHECK_INT(WORK->flags, down[piece]);
        CHECK_INT(WORK->tick, 1 << piece);
        CHECK_INT(casino_flags & UP, UP & ~up[piece]);
        CHECK_FLOAT(VARS(WORK)->sunk + SUNK_1(WORK) + SUNK_2(WORK), -8.0F);
        row();
        CHECK_INT(WORK->tick, 0);
        hit(piece); /* it can't be touched now */
        CHECK_LOG("%s", "");
        CHECK_INT(PIECE_TASK(piece)->work->collision->shapes->flags & SHAPE_OFF,
                  SHAPE_OFF);
        CHECK_INT(PIECE_TASK((piece + 1) % 3)->work->collision->shapes->flags &
                      SHAPE_OFF,
                  0);
    }
}

TEST(all_three_pay_and_stand_again)
{
    int i;

    begin(drop_target_step);
    casino_flags |= CASINO_COUNTDOWNS_HELD;
    casino_flags &= ~CASINO_HISTORY_RECORDING;
    WORK->flags = DROP_TARGET_ALL_DOWN;
    VARS(WORK)->sunk = SUNK_1(WORK) = SUNK_2(WORK) = -8.0F;
    casino_flags &= ~UP;
    row();
    CHECK_LOG("rings 15;");
    CHECK_INT(casino_flags, CASINO_HISTORY_RECORDING);
    CHECK_INT(pinball_view, PINBALL_VIEW_MOVING | PINBALL_VIEW_TABLE);
    CHECK_VEC(camera.scl, 9.0F, 120.0F, 204.0F, 0.0F);
    CHECK_VEC(CAMERA_VARS(camera_work)->target, 9.0F, -33.0F, 26.0F, 0.0F);
    for (i = 80; i > 1; i--) {
        row();
        CHECK_LOG("%s", "");
        CHECK_INT(WORK->flags,
                  DROP_TARGET_ALL_DOWN | (i & 8 ? DROP_TARGET_LIT : 0));
        CHECK_PTR(drawn[draws > DRAWS ? DRAWS - 1 : draws - 1].what,
                  &drop_target_piece_model);
        CHECK_INT(casino_flags & UP, 0);
    }
    row();
    CHECK_INT(WORK->flags, 0);
    CHECK_INT(casino_flags & UP, UP);
    CHECK_FLOAT(VARS(WORK)->sunk + SUNK_1(WORK) + SUNK_2(WORK), 0.0F);
    row();
    CHECK_LOG("%s", "");
}

TEST(a_countdown_pays_more_each_time_and_fires_the_cannons)
{
    static const Uint32 runs[2] = {CASINO_COUNTDOWN_ACT2_4,
                                   CASINO_COUNTDOWN_ACT3_2};
    int which, i;

    for (which = 0; which < 2; which++) {
        begin(drop_target_step);
        casino_flags |= runs[which];
        for (i = 1; i <= 10; i++) {
            casino_flags &= ~(CASINO_HOUDAI_L_FIRES | CASINO_HOUDAI_R_FIRES);
            VARS(WORK)->rising = 0;
            WORK->flags = DROP_TARGET_ALL_DOWN;
            row(); /* the ninth's 270 leaves 14 */
            CHECK_LOG("rings %d;", (30 * i) & 0xff);
            CHECK_INT(casino_flags &
                          (CASINO_HOUDAI_L_FIRES | CASINO_HOUDAI_R_FIRES),
                      CASINO_HOUDAI_L_FIRES | CASINO_HOUDAI_R_FIRES);
        }
    }
}

TEST(act_3_raises_the_left_stopper)
{
    int i;

    for (i = 1; i < 5; i++) {
        act = i;
        begin(drop_target_step);
        WORK->flags = DROP_TARGET_ALL_DOWN;
        row();
        CHECK_INT(casino_flags & CASINO_STOPPER_L_UP,
                  i == 3 ? CASINO_STOPPER_L_UP : 0);
    }
}

/* the stage never runs both countdowns, so this is the code's alone */
TEST(both_countdowns_would_take_three_views)
{
    static const NJS_POINT3 from[3] = {{50.41F, 18.05F, 22.02F},
                                       {60.12F, 14.49F, -36.45F},
                                       {84.93F, 7.82F, 27.52F}};
    int i;

    begin(drop_target_step);
    casino_flags |= BOTH;
    WORK->flags = DROP_TARGET_ALL_DOWN;
    SUNK_1(WORK) = -8.0F;
    for (i = 1; i <= 3; i++) {
        WORK->flags &= ~(i == 2 ? DROP_TARGET_1_DOWN : DROP_TARGET_0_DOWN);
        hit(i == 2 ? 1 : 0);
        CHECK_LOG(i == 1 ? "fly 0;sound 242;rings 1;" : "fly 0;sound 242;");
        VARS(WORK)->sunk = SUNK_1(WORK) = -8.0F;
        SUNK_2(WORK) = -8.0F;
        row();
        CHECK_LOG("back;");
        CHECK_INT(VARS(WORK)->views, i);
        CHECK_VEC(camera.scl, from[i - 1].x, from[i - 1].y, from[i - 1].z,
                  0.0F);
        CHECK_INT(pinball_view,
                  PINBALL_VIEW_MOVING | (i == 1   ? PINBALL_VIEW_TARGETS_1
                                         : i == 2 ? PINBALL_VIEW_TARGETS_2
                                                  : PINBALL_VIEW_TARGETS_3));
        CHECK_INT(casino_flags & CASINO_COUNTDOWNS_HELD,
                  CASINO_COUNTDOWNS_HELD);
        /* the piece that went down stands again */
        CHECK_FLOAT(VARS(WORK)->sunk, i == 2 ? -8.0F : 0.0F);
        CHECK_FLOAT(SUNK_1(WORK), i == 2 ? 0.0F : -8.0F);
        CHECK_FLOAT(SUNK_2(WORK), -8.0F);
        WORK->flags |= DROP_TARGET_ALL_DOWN;
    }
    row();
    CHECK_LOG("rings 30;");
    CHECK_INT(VARS(WORK)->views, 0);
}

TEST(it_draws_its_housing_and_pieces)
{
    int doubled, i;
    Float size;

    for (doubled = 0; doubled < 2; doubled++) {
        begin(doubled ? drop_target2_step : drop_target_step);
        size = doubled ? 2.0F : 1.0F;
        CHECK_FLOAT(PIECE_TASK(2)->work->collision->shapes->center.x,
                    12.0F * size);
        CHECK_FLOAT(PIECE_TASK(0)->work->collision->shapes->center.x,
                    -12.0F * size);
        CHECK_FLOAT(PIECE_TASK(1)->work->collision->shapes->radius,
                    5.0F * size);
        VARS(WORK)->sunk = -1.0F;
        SUNK_1(WORK) = -2.0F;
        SUNK_2(WORK) = -3.0F;
        WORK->ang.y = 0;
        draws = 0;
        SELF->draw(SELF);
        CHECK_INT(draws, 4);
        CHECK_PTR(drawn[0].what, &drop_target_model);
        CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
        for (i = 0; i < 4; i++) {
            CHECK_VEC(drawn[i].x, size, 0.0F, 0.0F, 1e-5F);
            if (i) {
                CHECK_VEC(drawn[i].at, 10.0F + (12.0F * size * (i - 2)),
                          20.0F - (size * i), 30.0F, 1e-4F);
            }
        }
        WORK->flags = DROP_TARGET_LIT;
        SELF->draw(SELF);
        CHECK_PTR(drawn[4].what, &drop_target_lit_model);
        CHECK_POPPED();
    }
    SELF->destructor(SELF);
    CHECK_LOG("destroy children;");
}
