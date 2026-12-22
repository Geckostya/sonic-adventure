/* modules/b_chaos4/sickle.c: Chaos 4 lashes out, and a wave rises and runs
 * at player 0 */
#include "check.h"

#include "b_chaos4/sickle.c"

#define OWN_TASK_KILL
#include "modules/b_chaos4/chaos4.h"

#include "modules/b_chaos0/children.h"

/* the disc's data */
static NJS_MOTION rise = {.nbFrame = 10};
NJS_ACTION chaos4_rise_action = {.motion = &rise};

static NJS_MATRIX stack[16];

void vibration_start(int pad, int power, int freq, int time)
{
    say("shake %d %d %d %d;", pad, power, freq, time);
}

static void begin(void)
{
    swamp_begin(BOSS_SICKLE);
    children_begin();
    njInitMatrix(stack, 16, 0);
    life_gauge_health = 5.0F;
}

static void sickle(void)
{
    chaos4_sickle(&boss_body, &boss_motion, &chaos);
}

TEST(he_lashes_once_and_swims_on)
{
    begin();
    own.speed.x = 2.0F;
    boss_body.pos.x = 7.0F;
    boss_body.pos.y = 90.0F;
    sickle();
    CHECK_LOG("shapes 0;");
    CHECK_INT(chaos.motion.wanted, ACTION_LASH);
    CHECK_INT(own.turn, TURN_PLAYER);
    CHECK_FLOAT(own.speed.x, 0.0F);
    CHECK_INT(made, 0);
    chaos.motion.current = ACTION_LASH;
    sickle();
    CHECK_LOG("ripple;sound 165;");
    CHECK_INT(made, 1);
    CHECK_PTR(children[0].task.step, sickle_rise_step);
    CHECK_FLOAT(CHILD(0)->pos.x, 7.0F);
    CHECK_FLOAT(CHILD(0)->pos.y, 24.859F); /* on the swamp's top */
    sickle();
    sickle();
    CHECK_INT(boss_next_mode, BOSS_SICKLE);
    chaos.motion.current = ACTION_REST;
    sickle();
    MODES(BOSS_SWIM, BOSS_SICKLE);
    CHECK_INT(boss_body.submode, SICKLE_START);
    CHECK_INT(made, 1);
}

static void rise_begin(Float health)
{
    int i;

    begin();
    life_gauge_health = health;
    sickle_rise_create(&boss_body.pos);
    for (i = 0; i < 8; i++) {
        STEP_CHILD(0);
    }
    CHECK_LOG("");
    STEP_CHILD(0);
    CHECK_FLOAT(RISE_VARS(CHILD(0))->frame, 9.0F);
    CHECK_LOG("held 176;");
    CHECK_INT(made, 1);
    STEP_CHILD(0);
    CHECK_INT(made, 2);
    CHECK_PTR(children[1].task.step, sickle_step);
}

TEST(one_wave_rises_and_sends_one_sickle)
{
    rise_begin(2.0F);
    STEP_CHILD(0);
    CHECK_LOG("stop 176;");
    CHECK_INT(killed, 1);
    CHECK_INT(made, 2);
}

TEST(at_the_last_it_sends_a_second_45_steps_on)
{
    int i;

    rise_begin(1.0F);
    for (i = 0; i < 45; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(made, 2);
    STEP_CHILD(0);
    CHECK_INT(made, 3);
    CHECK_INT(killed, 0);
    STEP_CHILD(0);
    CHECK_INT(killed, 1);
}

static int power_at(Float distance)
{
    int power = 0;

    begin();
    hero.pos.x = distance;
    hero.pos.y = 300.0F; /* his height doesn't count */
    sickle_create(&boss_body.pos);
    STEP_CHILD(0);
    sscanf(fight_log, "shake 0 %d 30 1;", &power);
    return power;
}

TEST(it_shakes_the_pad_harder_the_nearer_it_starts)
{
    CHECK_INT(power_at(19.9F), 11);
    CHECK_INT(power_at(20.0F), 9);
    CHECK_INT(power_at(40.0F), 7);
    CHECK_INT(power_at(60.0F), 5);
    CHECK_INT(power_at(80.0F), 3);
}

TEST(the_sickle_grows_as_it_runs)
{
    int i;
    Float away;

    begin();
    hero.pos.x = 0.0F;
    hero.pos.z = 50.0F;
    sickle_create(&boss_body.pos);
    STEP_CHILD(0);
    CHECK_INT(CHILD(0)->ang.y, 0x4000);
    hero.pos.x = 50.0F; /* it aims once */
    for (i = 1; i < 100; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(CHILD(0)->ang.y, 0x4000);
    CHECK_NEAR(CHILD(0)->scl.x, 1.0F, 1e-4F);
    CHECK_NEAR(children[0].shapes[0].center.x, 0.0F, 0.01F);
    CHECK_FLOAT(children[0].shapes[0].center.y, 24.859F);
    CHECK_NEAR(children[0].shapes[0].center.z, 192.0F, 0.05F);
    for (i = 0; i < SICKLE_SHAPES; i++) {
        away = njSqrt(SQUARE(children[0].shapes[i].center.x) +
                      SQUARE(children[0].shapes[i].center.z));
        CHECK_NEAR(away, 192.0F, 0.05F);
        CHECK_NEAR(children[0].shapes[i].radius, 26.0F, 0.01F);
        CHECK_NEAR(children[0].shapes[i].ang.y, sickle_headings[i], 1);
    }
    /* 17 degrees to a side */
    CHECK_NEAR(children[0].shapes[1].center.x, 192.0F * 0.29234F, 0.1F);
    CHECK_NEAR(children[0].shapes[2].center.x, -192.0F * 0.29234F, 0.1F);
    CHECK_INT(registered, 100);
    for (; CHILD(0)->mode != WAVE_END; i++) {
        STEP_CHILD(0);
        CHECK(i < 200);
    }
    CHECK_NEAR(CHILD(0)->scl.x, 1.3F, 0.011F);
    CHECK_INT(killed, 0);
    STEP_CHILD(0);
    CHECK_INT(killed, 1);
}

TEST(without_a_task_it_makes_none)
{
    begin();
    no_tasks = TRUE;
    sickle_rise_create(&boss_body.pos);
    sickle_create(&boss_body.pos);
    CHECK_INT(made, 0);
}
