/* modules/stg09/fan.c: a fan that lifts players and blows bits about */
#include <stdlib.h>

#include "check.h"

static int dice(void);
#define rand() dice()
#include "stg09/fan.c"
#undef rand

#include "src/object/objects.h"

static struct task_work camera;
struct task_work *camera_work = &camera;
int frame_step;
static int rolls, roll; /* how often it was thrown, and what it gives */
static int next_rolls[4], next_count; /* given first, the last one first */
static int blocks;
static Bool no_memory;
static NJS_VECTOR lifts[2];

static int dice(void)
{
    rolls++;
    return next_count ? next_rolls[--next_count] : roll;
}

void *heap_alloc(int size)
{
    if (no_memory) {
        return NULL;
    }
    blocks++;
    return malloc(size);
}

void heap_free(void *block)
{
    blocks--;
    free(block);
}

Bool matrix_load_parent(void)
{
    njPopMatrix(1);
    njPushMatrix(NULL);
    return TRUE;
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 2250000.0F);
    return leaves;
}

void casino_set_texture(int textures)
{
    CHECK_INT(textures, CASINO_TEXTURES_ACTS_12);
}

void casino_draw_cylinder(NJS_POINT3 *pos, Float radius, Float height)
{
    CHECK_VEC(*pos, 10.0F, 40.0F, 30.0F, 0.0F);
    say("cylinder %g %g;", radius, height);
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(id, (int)(size_t)WORK);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 30);
    say("sound %d at %g %g %g;", se, x, y, z);
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK_INT(id, (int)(size_t)WORK);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 30);
    say("sound %d;", se);
    return 0;
}

void player_updraft(Sint8 player, Float x, Float y, Float z)
{
    place(&lifts[player], x, y, z);
    say("lift %d;", player);
}

#define BLOW "sound 263 at 10 20 30;"
#define LIFT "sound 264;"
#define HALF ((RAND_MAX + 1) / 2)

/* a column 30 across and 50 either way of its middle, at 10, 40, 30 */
static void begin(void)
{
    world_begin();
    memset(&WORK->ang, 0, sizeof WORK->ang);
    place(&WORK->scl, 20.0F, 40.0F, 2.0F);
    place(&camera.pos, 9000.0F, 0.0F, 0.0F);
    WORK->mode = 7;
    WORK->timer = 7;
    frame_step = 0;
    rolls = next_count = 0;
    roll = HALF; /* no gust */
    draws = 0;
    memset(lifts, 0, sizeof lifts);
    fan_step(SELF);
    CHECK_INT(WORK->mode, FAN_WAITING);
    CHECK_INT(WORK->timer, 0);
}

static void stand(int player, Float x, Float y, Float z)
{
    place(&PLAYER(player)->pos, 10.0F + x, 40.0F + y, 30.0F + z);
}

static void step(void)
{
    world_log[0] = 0;
    SELF->step(SELF);
}

TEST(the_column)
{
    NJS_POINT3 at;

    begin();
    place(&at, 40.0F, 90.0F, 30.0F); /* both edges are in it */
    CHECK_INT(fan_reaches(WORK, &at, 1.0F), TRUE);
    place(&at, 40.01F, 90.0F, 30.0F);
    CHECK_INT(fan_reaches(WORK, &at, 1.0F), FALSE);
    CHECK_INT(fan_reaches(WORK, &at, 1.1F), TRUE);
    place(&at, 40.0F, 90.01F, 30.0F);
    CHECK_INT(fan_reaches(WORK, &at, 1.0F), FALSE);
    place(&at, 10.0F, -10.0F, 0.0F);
    CHECK_INT(fan_reaches(WORK, &at, 1.0F), TRUE);
    place(&at, 10.0F, -10.01F, 0.0F);
    CHECK_INT(fan_reaches(WORK, &at, 1.0F), FALSE);
    place(&at, 28.0F, 40.0F, 54.0F); /* 18, 24, 30 */
    CHECK_INT(fan_reaches(WORK, &at, 1.0F), TRUE);
    place(&at, 28.0F, 40.0F, 54.1F);
    CHECK_INT(fan_reaches(WORK, &at, 1.0F), FALSE);
    WORK->scl.x = -40.0F; /* a size below 0 counts as above */
    WORK->scl.y = -60.0F;
    place(&at, 40.0F, 90.0F, 30.0F);
    CHECK_INT(fan_reaches(WORK, &at, 1.0F), TRUE);
}

TEST(it_sleeps_while_nobody_is_near)
{
    int i;

    begin();
    step();
    CHECK_LOG("%s", "");
    CHECK_INT(registers, 0);
    CHECK_INT(draws, 0);
    for (i = 0; i < 2; i++) {
        begin();
        registers = 0;
        stand(i, 75.0F, 0.0F, 0.0F); /* 2.5 columns off */
        step();
        CHECK_INT(registers, 1);
        CHECK_INT(WORK->mode, FAN_WAITING);
        CHECK_INT(fan_idle(2), 1);
        stand(i, 75.1F, 0.0F, 0.0F);
        step();
        CHECK_INT(registers, 1);
    }
    player_work[0] = player_work[1] = NULL;
    step();
    CHECK_INT(registers, 1);
    leaves = TRUE;
    SELF->step = NULL;
    fan_step(SELF);
    CHECK_PTR(SELF->step, NULL);
}

TEST(it_blows_then_rests)
{
    int who, i;

    for (who = 0; who < 2; who++) {
        begin();
        stand(who, 0.0F, 0.0F, 0.0F);
        step();
        CHECK_INT(WORK->mode, FAN_BLOWING);
        CHECK_INT(WORK->timer, 1150); /* 1000 and half of 300 */
        CHECK_LOG("%s", "");
        CHECK_FLOAT(VARS(WORK)->strength, 0.0F);
        CHECK_INT(fan_idle(2), 0);
        step();
        CHECK_LOG(BLOW "lift %d;" LIFT, who);
        CHECK_FLOAT(VARS(WORK)->strength, 0.1F);
        CHECK_INT(WORK->ang.y, 18); /* a tenth of a degree */
        CHECK_INT(WORK->timer, 1149);
        /* its lift doubled, at 0.1 of 9 */
        CHECK_NEAR(lifts[who].y, 0.0021556F, 1e-6F);
        CHECK_FLOAT(lifts[who].x, 0.0F);
        for (i = 0; i < 100; i++) {
            step();
        }
        CHECK_FLOAT(VARS(WORK)->strength, 9.0F);
        CHECK_NEAR(lifts[who].y, 0.194F, 1e-6F);
        WORK->timer = 1;
        step();
        CHECK_INT(WORK->mode, FAN_RESTING);
        CHECK_INT(WORK->timer, 195); /* 120 and half of 150 */
        CHECK_INT(fan_idle(2), 1);
        step(); /* it still lifts as it dies down */
        CHECK_LOG("lift %d;" LIFT, who);
        CHECK_NEAR(VARS(WORK)->strength, 8.955F, 1e-4F);
        WORK->timer = 2;
        step();
        CHECK_INT(WORK->mode, FAN_RESTING);
        step();
        CHECK_INT(WORK->mode, FAN_WAITING);
        CHECK_INT(WORK->timer, 0);
        VARS(WORK)->strength = 0.01F;
        step();
        CHECK_INT(WORK->mode, FAN_BLOWING);
        CHECK_FLOAT(VARS(WORK)->strength, 0.0F);
        WORK->mode = FAN_RESTING;
        WORK->timer = 50;
        VARS(WORK)->strength = 0.01F;
        step();
        CHECK_FLOAT(VARS(WORK)->strength, 0.0F);
        CHECK_LOG("%s", "");
    }
}

TEST(it_rests_as_the_players_leave)
{
    begin();
    stand(0, 0.0F, 0.0F, 0.0F);
    stand(1, 0.0F, 0.0F, 0.0F);
    step();
    step();
    CHECK_LOG(BLOW "lift 0;lift 1;" LIFT);
    stand(0, 31.0F, 0.0F, 0.0F);
    step();
    CHECK_LOG(BLOW "lift 1;" LIFT);
    stand(1, 31.0F, 0.0F, 0.0F);
    step();
    CHECK_LOG(BLOW);
    CHECK_INT(WORK->mode, FAN_RESTING);
    CHECK_INT(WORK->timer, 270); /* 120 and half of 300 */
}

TEST(gusts_and_split_frames)
{
    begin();
    stand(0, 0.0F, 0.0F, 0.0F);
    step();
    VARS(WORK)->strength = 9.0F;
    rolls = 0;
    step();
    CHECK_INT(rolls, 1);
    next_rolls[3] = 0; /* a gust, then the three it throws */
    next_rolls[2] = 1;
    next_rolls[1] = 0;
    next_rolls[0] = 1;
    next_count = 4;
    rolls = 0;
    step();
    CHECK_INT(rolls, 4);
    CHECK_NEAR(lifts[0].y, 2.0F * (0.097F - 0.25F), 1e-5F); /* it can pull */
    next_rolls[3] = 0;
    next_rolls[1] = RAND_MAX;
    next_count = 4;
    step();
    CHECK_NEAR(lifts[0].y, 2.0F * (0.097F + 0.25F), 1e-4F);
    frame_step = 1; /* the frame's later steps don't lift */
    step();
    CHECK_LOG(BLOW LIFT);
}

TEST(the_numbers_it_answers_for)
{
    int i;

    begin();
    for (i = 0; i < 5; i++) {
        fans_idle[i] = 10 + i;
    }
    CHECK_INT(fan_idle(0), 10);
    CHECK_INT(fan_idle(4), 14);
    CHECK_INT(fan_idle(5), 0);
    CHECK_INT(fan_idle(127), 0);
    stand(0, 40.0F, 0.0F, 0.0F);
    WORK->scl.z = 5.0F; /* no such number */
    step();
    for (i = 0; i < 5; i++) {
        CHECK_INT(fans_idle[i], 10 + i);
    }
    WORK->scl.z = 4.9F;
    step();
    CHECK_INT(fans_idle[4], 1);
    CHECK_INT(fans_idle[3], 13);
}

TEST(the_editor_shows_the_column)
{
    begin();
    editing = TRUE;
    stand(0, 0.0F, 0.0F, 0.0F);
    step();
    CHECK(strstr(world_log, "->XZ Size") != NULL);
    CHECK(strstr(world_log, "->Y Size") != NULL);
    CHECK(strstr(world_log, "-> ID ") != NULL);
    CHECK(strstr(world_log, "cylinder 30 50;") != NULL);
    CHECK_INT(WORK->mode, FAN_WAITING);
    CHECK_INT(registers, 0);
}

TEST(the_fans_share_their_bits)
{
    struct task_work other;

    begin();
    stand(0, 40.0F, 0.0F, 0.0F);
    camera.pos = WORK->pos;
    camera.pos.x += 90.0F; /* three columns off */
    step();
    CHECK_INT(blocks, 1);
    CHECK_INT(fan_bit_users, 1);
    other = *WORK;
    VARS(&other)->bits = NULL;
    fan_bits_make(&other);
    CHECK_INT(blocks, 1);
    CHECK_INT(fan_bit_users, 2);
    CHECK_PTR(VARS(&other)->bits, VARS(WORK)->bits);
    draws = 0;
    WORK->ang.y = 0x4000;
    SELF->draw(SELF);
    CHECK_INT(draws, 1 + BITS);
    CHECK_PTR(drawn[0].what, &fan_object);
    CHECK_VEC(drawn[0].x, 0.0F, 0.0F, -1.0F, 1e-5F);
    CHECK_POPPED();
    camera.pos.x += 0.1F; /* out of sight, it lets them go */
    step();
    CHECK_PTR(VARS(WORK)->bits, NULL);
    CHECK_INT(fan_bit_users, 1);
    CHECK_INT(blocks, 1);
    draws = 0;
    SELF->draw(SELF);
    CHECK_INT(draws, 0);
    SELF->destructor(SELF); /* with none, it lets go of none */
    CHECK_INT(fan_bit_users, 1);
    fan_bits_free(&other);
    CHECK_INT(blocks, 0);
    CHECK_PTR(fan_bits, NULL);
    no_memory = TRUE;
    camera.pos = WORK->pos;
    step();
    CHECK_PTR(VARS(WORK)->bits, NULL);
    CHECK_INT(fan_bit_users, 0);
    no_memory = FALSE;
}

static struct fan_bit *only; /* the first bit. the rest rest */

static void begin_bits(void)
{
    begin();
    fan_bits_make(WORK);
    only = VARS(WORK)->bits;
    CHECK(only != NULL);
}

TEST(where_a_bit_starts)
{
    begin_bits();
    /* half a turn of two, half way out: 15 along x */
    CHECK_VEC(only->pos, 15.0F, 0.0F, 0.0F, 0.01F);
    CHECK_VEC(only->speed, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(only->ang.x, 0x4000);
    CHECK_NEAR(only->ang.y, 0x10000, 3);
    CHECK_INT(only->ang.z, 0);
    CHECK_VEC(only->spin, 9.0F, 9.0F, 9.0F, 1e-4F);
    CHECK_NEAR(only->keep, 0.9F, 1e-5F);
    CHECK_NEAR(only->scale, 1.8F, 1e-5F);
    fan_bit_place(NULL, WORK);
    fan_bits_free(WORK);
}

TEST(how_a_bit_flies)
{
    begin_bits();
    /* resting, it stays, and none is counted aloft */
    CHECK_INT(fan_bits_move(0.38F, WORK), 0);
    CHECK_VEC(only->pos, 15.0F, 0.0F, 0.0F, 0.01F);
    CHECK_FLOAT(only->speed.y, 0.0F);
    only->pos.y = 5.0F;
    place(&only->speed, 0.0F, 2.0F, 0.0F);
    only->ang.x = only->ang.y = only->ang.z = 0;
    place(&only->spin, 1.0F, 2.0F, 3.0F);
    only->keep = 0.5F;
    CHECK_INT(fan_bits_move(0.38F, WORK), 1); /* a lift of 1 */
    CHECK_NEAR(only->pos.y, 5.97F, 1e-4F);
    CHECK_NEAR(only->speed.y, 0.97F - 0.09F + 1.0F, 1e-4F);
    CHECK_INT(only->ang.x, 176); /* 0.97 degrees, then twice and thrice */
    CHECK_INT(only->ang.y, 353);
    CHECK_INT(only->ang.z, 529);
    /* below the floor, it lands */
    only->pos.y = 0.5F;
    place(&only->speed, 1.0F, -4.0F, 2.0F);
    CHECK_INT(fan_bits_move(0.38F, WORK), 0);
    CHECK_VEC(only->pos, 15.485F, 0.0F, 0.97F, 0.01F);
    CHECK_VEC(only->speed, 0.485F, 0.0F, 0.97F, 1e-4F);
    /* now and then a resting one stirs */
    place(&only->speed, 0.0F, 0.0F, 0.0F);
    next_rolls[0] = 0;
    next_count = 1;
    fan_bits_move(0.38F, WORK);
    CHECK_NEAR(only->speed.y, 0.91F, 1e-4F);
    fan_bits_free(WORK);
    CHECK_INT(fan_bits_move(0.38F, WORK), 0);
}

TEST(a_bit_that_leaves_starts_again)
{
    begin_bits();
    place(&only->pos, 3.0F, 251.0F, 0.0F); /* past 40 + 210 */
    fan_bits_move(0.0F, WORK);
    CHECK_VEC(only->pos, 15.0F, 0.0F, 0.0F, 0.01F);
    place(&only->pos, 3.0F, 250.0F, 0.0F);
    fan_bits_move(0.0F, WORK);
    CHECK_FLOAT(only->pos.y, 250.0F);
    place(&only->pos, 48.0F, 5.0F, 64.1F); /* past 20 + 60 */
    fan_bits_move(0.0F, WORK);
    CHECK_VEC(only->pos, 15.0F, 0.0F, 0.0F, 0.01F);
    place(&only->pos, 48.0F, 5.0F, 63.9F);
    fan_bits_move(0.0F, WORK);
    CHECK_FLOAT(only->pos.x, 48.0F);
    /* the swirl goes by the fan's strength */
    VARS(WORK)->strength = 5.0F;
    VARS(WORK)->swirl = 0;
    fan_bits_move(0.0F, WORK);
    CHECK_INT(VARS(WORK)->swirl, 36); /* 0.2 degrees */
    fan_bits_free(WORK);
}

TEST(how_a_bit_draws)
{
    begin_bits();
    VARS(WORK)->swirl = 0x4000;
    place(&only->pos, 1.0F, 2.0F, 3.0F);
    only->ang.x = only->ang.y = 0;
    only->ang.z = 0x4000;
    only->scale = 2.0F;
    only[1] = only[0];
    only[1].ang.x = 0x4000; /* z last */
    fan_bits_draw(WORK);
    CHECK_INT(draws, BITS);
    CHECK_PTR(drawn[0].what, fan_bit_object.model);
    CHECK_VEC(drawn[0].at, 13.0F, 22.0F, 29.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 0.0F, 2.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 0.0F, 2.0F, 1e-4F);
    CHECK_VEC(drawn[1].at, 13.0F, 22.0F, 29.0F, 1e-4F);
    CHECK_VEC(drawn[1].x, 0.0F, 2.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[1].y, 2.0F, 0.0F, 0.0F, 1e-4F);
    CHECK_POPPED();
    fan_bits_free(WORK);
}
