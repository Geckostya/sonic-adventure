/* src/object/balloon.c: the balloon Amy leaves a stage by */
#include <stdlib.h>

static int next_random;

static int test_rand(void)
{
    return next_random;
}

#include "check.h"

#define rand test_rand
#include "object/balloon.c"
#undef rand

#include "src/object/objects.h"

static int shadows;
static Float shadow_size;
static Bool event;

Float shadow_draw(struct task_work *work, Float scale)
{
    shadows++;
    shadow_size = scale;
    return 0.0F;
}

void time_stop(void)
{
    say("time stop;");
}

void stage_clear(void)
{
    say("clear;");
}

Bool event_in_control(void)
{
    return event;
}

static void begin(void)
{
    world_begin();
    character = CHARACTER_AMY;
    balloon_step(SELF);
    CHECK_INT(WORK->mode, BALLOON_WAIT);
}

TEST(starts_level_at_a_random_count)
{
    next_random = RAND_MAX / 2 + 1;
    WORK->ang.z = 5;
    begin();
    CHECK_INT(VARS(WORK)->move.steps, 50);
    CHECK_INT(WORK->ang.z, 0);
    CHECK_VEC(WORK->scl, 1.0F, 1.0F, 1.0F, 0.0F);
    CHECK_INT(units[0].collision.count, 2);
    CHECK_INT(units[0].shapes[0].flags, SHAPE_SPHERE);
    CHECK_INT(units[0].shapes[1].flags, SHAPE_CYLINDER);
    CHECK_PTR(SELF->draw, balloon_draw);
    SELF->destructor(SELF);
    CHECK_INT(draws, 4);
}

TEST(does_nothing_once_it_leaves)
{
    world_begin();
    leaves = TRUE;
    balloon_step(SELF);
    CHECK_INT(WORK->mode, BALLOON_INIT);
    CHECK_INT(draws, 0);
}

TEST(bobs_sways_and_squashes)
{
    Float low = 0.0F;
    Float high = 0.0F;
    int left = 0;
    int right = 0;
    int i;

    begin();
    for (i = 0; i < 512; i++) {
        balloon_step(SELF);
        low = VARS(WORK)->height < low ? VARS(WORK)->height : low;
        high = VARS(WORK)->height > high ? VARS(WORK)->height : high;
        left = WORK->ang.z < left ? WORK->ang.z : left;
        right = WORK->ang.z > right ? WORK->ang.z : right;
        CHECK(WORK->scl.x >= 0.9499F && WORK->scl.x <= 1.0501F);
        CHECK(WORK->scl.y >= 0.9499F && WORK->scl.y <= 1.0501F);
        CHECK_FLOAT(WORK->scl.z, 1.0F);
        CHECK_NEAR(shadow_size, SHADOW_SIZE - VARS(WORK)->height, 1.0e-5F);
    }
    CHECK_NEAR(low, -4.0F, 0.01F);
    CHECK_NEAR(high, 4.0F, 0.01F);
    CHECK_NEAR(left, -4096, 2);
    CHECK_NEAR(right, 4096, 2);
    CHECK_INT(VARS(WORK)->move.steps, 512);
    CHECK_INT(registers, 512);
    CHECK_INT(WORK->mode, BALLOON_WAIT);
}

TEST(the_first_step_waiting)
{
    begin();
    balloon_step(SELF);
    /* sin of 800 * 256, an eighth of a turn past three turns */
    CHECK_NEAR(VARS(WORK)->height, 4.0F * njSin(800 * 256), 1.0e-6F);
    CHECK_NEAR(WORK->scl.x, 0.95F, 1.0e-6F);
    CHECK_NEAR(WORK->scl.y, 1.0F, 1.0e-6F);
}

TEST(the_open_editor_holds_it)
{
    begin();
    edit_mode = 1;
    balloon_step(SELF);
    CHECK_INT(VARS(WORK)->move.steps, 0);
    CHECK_INT(registers, 0);
    CHECK_INT(draws, 8);
}

static void put_amy(Float off)
{
    /* the height the next step's bob gives */
    place(&PLAYER(0)->pos, 10.0F,
          20.0F + (njSin((VARS(WORK)->move.steps + 800) * 256) * 4.0F) -
              GRAB_DEPTH,
          30.0F + off);
}

TEST(amy_grabs_it_from_within_8)
{
    begin();
    put_amy(8.01F);
    balloon_step(SELF);
    CHECK_LOG("%s", "");
    put_amy(7.99F);
    balloon_step(SELF);
    CHECK_LOG("mode 0 %d;time stop;clear;", PLAYER_MODE_STILL);
    CHECK_INT(WORK->mode, BALLOON_DIP);
    CHECK_FLOAT(VARS(WORK)->move.speed, DIP_SPEED);
}

/* the reach is a ball's, 8 itself is outside it, and only player 0 counts */
TEST(amy_reaches_all_ways)
{
    static const Float off[3][3] = {
        {6.0F, 0.0F, 6.0F}, {0.0F, 6.0F, 6.0F}, {0.0F, 0.0F, 8.0F}};
    int i;

    begin();
    own_character[1] = CHARACTER_SONIC + 1;
    for (i = 0; i < 3; i++) {
        put_amy(off[i][2]);
        PLAYER(0)->pos.x += off[i][0];
        PLAYER(0)->pos.y += off[i][1];
        balloon_step(SELF);
        CHECK_INT(WORK->mode, BALLOON_WAIT);
    }
    put_amy(0.0F);
    balloon_step(SELF);
    CHECK_INT(WORK->mode, BALLOON_DIP);
}

/* the sway, the squash and the rise at a step count */
TEST(its_moves_at_a_step)
{
    begin();
    VARS(WORK)->move.steps = 37;
    balloon_step(SELF);
    CHECK_NEAR((Float)WORK->ang.z, njCos(2037 * 200) * 4096.0F, 1.0F);
    CHECK_NEAR(WORK->scl.x, 1.0F - (njCos(37 * 2048) * 0.05F), 1.0e-6F);
    CHECK_NEAR(WORK->scl.y, 1.0F - (njSin(37 * 2048) * 0.05F), 1.0e-6F);
    WORK->mode = BALLOON_RISE;
    VARS(WORK)->move.steps = 37;
    VARS(WORK)->height = 0.0F;
    balloon_step(SELF);
    CHECK_NEAR(VARS(WORK)->height, ((njSin(37 * 200) * 0.5F) + 0.3F) * 0.5F,
               1.0e-5F);
}

TEST(no_one_else_grabs_it)
{
    begin();
    character = CHARACTER_SONIC;
    put_amy(0.0F);
    balloon_step(SELF);
    CHECK_INT(WORK->mode, BALLOON_WAIT);
}

TEST(dips_with_amy_then_rises_until_an_event)
{
    Float height;
    int i;

    begin();
    WORK->mode = BALLOON_DIP;
    VARS(WORK)->height = 0.0F;
    VARS(WORK)->move.speed = DIP_SPEED;
    balloon_step(SELF);
    CHECK_FLOAT(VARS(WORK)->height, -1.5F);
    CHECK_VEC(PLAYER(0)->pos, 10.0F, 20.0F - 25.5F, 30.0F, 1.0e-5F);
    VARS(WORK)->move.speed = -DIP_ACCEL; /* it turns once above 0 */
    balloon_step(SELF);
    CHECK_INT(WORK->mode, BALLOON_DIP);
    VARS(WORK)->height = -1.5F;
    VARS(WORK)->move.speed = DIP_SPEED + DIP_ACCEL;
    for (i = 1; WORK->mode == BALLOON_DIP; i++) {
        CHECK(i < 20);
        balloon_step(SELF);
    }
    CHECK(i == 10 || i == 11);
    CHECK_NEAR(VARS(WORK)->height, -8.25F, 0.01F);
    height = VARS(WORK)->height;
    for (i = 0; i < 400; i++) {
        balloon_step(SELF);
    }
    CHECK(VARS(WORK)->height > height + 40.0F);
    CHECK_NEAR(PLAYER(0)->pos.y, 20.0F + VARS(WORK)->height - HANG_DEPTH,
               1.0e-4F);
    CHECK_INT(WORK->mode, BALLOON_RISE);
    event = TRUE;
    balloon_step(SELF);
    CHECK_INT(WORK->mode, BALLOON_DONE);
    CHECK_LOG("%s", "");
    balloon_step(SELF);
    CHECK_LOG("placement kill;");
    CHECK_INT(WORK->mode, BALLOON_INIT);
}

TEST(the_sign_hangs_level_and_unsquashed)
{
    begin();
    draws = 0;
    WORK->ang.z = 0x2000;
    WORK->scl.x = WORK->scl.y = WORK->scl.z = 2.0F;
    VARS(WORK)->height = 3.0F;
    balloon_draw(SELF);
    CHECK_INT(draws, 4);
    CHECK_PTR(drawn[0].what, &balloon_model);
    CHECK_VEC(drawn[0].at, 10.0F, 23.0F, 30.0F, 0.0F);
    CHECK_VEC(drawn[0].x, 1.41421F, 1.41421F, 0.0F, 1.0e-3F);
    CHECK_PTR(drawn[1].what, &balloon_knot_model);
    CHECK_VEC(drawn[1].x, 1.0F, 0.0F, 0.0F, 1.0e-3F);
    CHECK_VEC(drawn[1].y, 0.0F, 1.0F, 0.0F, 1.0e-3F);
    CHECK_VEC(drawn[1].z, 0.0F, 0.0F, 1.0F, 1.0e-3F);
    CHECK_PTR(drawn[2].what, &balloon_sign_model);
    CHECK_VEC(drawn[2].y, 0.0F, 0.5F, 0.0F, 1.0e-3F);
    CHECK_PTR(drawn[3].what, &balloon_sign_frame_model);
    CHECK_VEC(drawn[3].at, 10.0F, 14.0F, 30.0F, 1.0e-3F);
    CHECK_VEC(drawn[3].y, 0.0F, 1.0F, 0.0F, 1.0e-3F);
    CHECK_POPPED();
}

/* the US draws the shadow with the balloon, so each draw makes one */
TEST(the_us_draws_the_shadow_with_the_balloon)
{
    begin();
    shadows = 0;
    balloon_draw(SELF);
#ifdef SA_US
    CHECK_INT(shadows, 1);
#else
    CHECK_INT(shadows, 0);
#endif
}
