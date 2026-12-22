/* src/chaos/steer.c: the forms' rows, and steering a Chaos */
#include "check.h"

#include "chaos/steer.c"

static struct task_work work, player, second;
static struct chaos chaos;
static struct chaos_form form;
static Angle asked_from, asked_to, asked_step, answer;

Angle angle_approach(Angle from, Angle to, Angle step)
{
    asked_from = from;
    asked_to = to;
    asked_step = step;
    return answer;
}

static void setup(void)
{
    memset(&work, 0, sizeof work);
    memset(&chaos, 0, sizeof chaos);
    memset(&player, 0, sizeof player);
    memset(&second, 0, sizeof second);
    player_work[0] = &player;
    player_work[1] = &second;
    chaos_params = &form;
    form.turn = 0x123;
    form.speed = 0.5F;
    chaos_travel = 10.0F;
    work.ang.y = 0x777;
    work.pos.x = 5.0F;
    work.pos.y = 6.0F;
    work.pos.z = 7.0F;
}

TEST(a_chaos_steers_to_its_target)
{
    setup();
    chaos.target.x = 5.0F;
    chaos.target.y = 999.0F;
    chaos.target.z = 17.0F;
    answer = 0;
    chaos_steer(&work, NULL, &chaos);
    CHECK_INT(asked_from, 0x777);
    CHECK_NEAR((Float)asked_to, 16384.0F, 1.0F);
    CHECK_INT(asked_step, 0x123);
    CHECK_INT(work.ang.y, 0);
    CHECK_FLOAT(work.pos.x, 5.5F);
    CHECK_FLOAT(work.pos.y, 6.0F);
    CHECK_FLOAT(work.pos.z, 7.0F);
    CHECK_FLOAT(chaos_travel, 10.5F);
    chaos.target.x = -4.5F;
    chaos.target.z = -3.0F;
    answer = 0x4000;
    chaos_steer(&work, NULL, &chaos);
    CHECK_NEAR((Float)asked_to, -24576.0F, 1.0F);
    CHECK_NEAR(work.pos.x, 5.5F, 0.001F);
    CHECK_FLOAT(work.pos.z, 7.5F);
    CHECK_FLOAT(chaos_travel, 11.0F);
}

TEST(a_chaos_faces_the_player)
{
    setup();
    player.pos.x = 5.0F;
    player.pos.z = -3.0F;
    chaos.facing = 0x100;
    answer = 0x3333;
    chaos_face_player(&work, &chaos);
    CHECK_NEAR((Float)asked_to, -16384.0F - 256.0F, 1.0F);
    CHECK_INT(asked_from, 0x777);
    CHECK_INT(asked_step, 0x123);
    CHECK_INT(work.ang.y, 0x3333);
    player_work[0] = NULL; /* the port keeps his facing */
    answer = 1;
    chaos_face_player(&work, &chaos);
    CHECK_INT(work.ang.y, 0x3333);
}

TEST(the_angle_to_a_player)
{
    setup();
    player.pos.x = 15.0F;
    player.pos.z = 17.0F;
    second.pos.x = -5.0F;
    second.pos.z = 7.0F;
    CHECK_NEAR((Float)chaos_angle_to_player(&work, 0), 8192.0F, 1.0F);
    CHECK_NEAR((Float)chaos_angle_to_player(&work, 1), 32768.0F, 1.0F);
    player_work[1] = NULL;
    CHECK_INT(chaos_angle_to_player(&work, 1), 0x777);
}

TEST(the_forms)
{
    static const int hits[CHAOS_FORMS] = {3, 4, 5, 4, 6, 3};
    int i;

    for (i = 0; i < CHAOS_FORMS; i++) {
        CHECK_INT(chaos_forms[i].hits, hits[i]);
        CHECK_INT(chaos_forms[i].turn, 455);
        CHECK(chaos_forms[i].speed > 0.0F);
        CHECK(chaos_forms[i].melt_grain > 0.0F); /* a melt divides by it */
        CHECK_INT(chaos_forms[i].alpha, 60);
    }
    CHECK_INT(chaos_forms[CHAOS_7].attack_wait, 300);
    CHECK_INT(
        memcmp(&chaos_forms[5], &chaos_forms[CHAOS_0], sizeof chaos_forms[0]),
        0);
}
