/* modules/b_chaos4/boss.c: how Chaos 4 comes, swims from pad to pad and
 * chooses his attacks */
#include "check.h"

#include "b_chaos4/boss.c"

#define OWN_TASK_KILL
#define OWN_SET_SHAPES
#include "modules/b_chaos4/chaos4.h"

/* the disc's data */
char chaos4_shape_rows[2][CHAOS4_SHAPES] = {{0}, {1, 1, 1, 1, 0, 1, 1}};
NJS_VECTOR hit_recoil = {-1.0F, 2.0F, 0.0F};
NJS_POINT3 pad_places[PADS];

static struct task flare;
static struct task_work flare_work;
static int wakes, splashes, flying, character, turns;
static NJS_POINT3 splash_at;

void wake_create(NJS_POINT3 *pos, struct angles *ang)
{
    CHECK_PTR(pos, &boss_body.pos);
    CHECK_PTR(ang, &boss_body.ang);
    wakes++;
}

void chaos4_splash_create(NJS_POINT3 *pos)
{
    splash_at = *pos;
    splashes++;
}

void chaos4_turn(struct task_work *work)
{
    CHECK_PTR(work, &boss_body);
    turns++;
}

int chaos4_player_flying(void)
{
    return flying;
}

int get_character(void)
{
    return character;
}

void life_gauge_create(int x, int y, int units)
{
    say("gauge %d %d %d;", x, y, units);
}

void vibration_start(int pad, int power, int freq, int time)
{
    say("shake %d %d %d %d;", pad, power, freq, time);
}

struct task *flare_create(const NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &flare_pos);
    say("flare;");
    flare.work = &flare_work;
    return &flare;
}

void task_kill(struct task *task)
{
    CHECK_PTR(task, &flare);
    say("flare out;");
}

void chaos4_camera_orbit_start(void)
{
    say("orbit;");
}

static void begin(int mode)
{
    int i;

    swamp_begin(mode);
    for (i = 0; i < PADS; i++) {
        pad_places[i].x = 10.0F * (Float)i;
        pad_places[i].y = 7.0F;
        pad_places[i].z = -(Float)i;
    }
    life_gauge_health = 5.0F;
    pad_stood_on = PADS;
    wakes = splashes = flying = turns = 0;
    character = 0;
}

/* ---- moving -------------------------------------------------------------- */

static void go(void)
{
    move(&boss_body, &boss_motion, &chaos);
}

TEST(he_stands_still_or_drifts)
{
    begin(BOSS_SWIM);
    own.speed.x = 1.0F;
    own.move = MOVE_STILL;
    go();
    CHECK_FLOAT(boss_body.pos.x, 0.0F);
    CHECK_INT(turns, 1);
    CHECK_FLOAT(chaos.motion.speed, 1.0F);
    own.move = MOVE_DRIFT;
    own.speed.y = 0.25F;
    go();
    CHECK_FLOAT(boss_body.pos.x, 1.0F);
    CHECK_FLOAT(boss_body.pos.y, 0.25F);
    own.speed.x = 0.0F;
    go();
    CHECK_FLOAT(chaos.motion.speed, 0.6F); /* his action's least */
}

TEST(he_falls_only_above_the_swamp)
{
    begin(BOSS_LEAP);
    own.move = MOVE_FALLS | MOVE_DRIFT;
    boss_body.pos.y = 20.0F;
    go();
    CHECK_NEAR(own.speed.y, -9.8F / 60.0F, 1e-6F);
    CHECK_NEAR(boss_body.pos.y, 20.0F - (9.8F / 60.0F), 1e-5F);
    go(); /* under it, he goes on as he was */
    CHECK_NEAR(own.speed.y, -9.8F / 60.0F, 1e-6F);
    boss_body.pos.y = -29.9F;
    go();
    CHECK_FLOAT(boss_body.pos.y, -30.0F); /* the bottom */
    CHECK_FLOAT(own.speed.y, 0.0F);
}

TEST(he_is_pulled_to_his_target)
{
    begin(BOSS_SWIM);
    own.move = MOVE_TOWARD;
    own.speed.x = 1.0F;
    chaos.target.x = 100.0F;
    chaos.target.y = 50.0F;
    chaos.target.z = -10.0F;
    go();
    CHECK_NEAR(own.speed.x, 1.15F, 1e-5F);
    CHECK_NEAR(own.speed.y, 0.15F, 1e-5F);
    CHECK_NEAR(own.speed.z, -0.03F, 1e-5F);
    CHECK_NEAR(boss_body.pos.x, 1.15F, 1e-5F);
    begin(BOSS_SWIM);
    own.move = MOVE_TOWARD_ACROSS; /* leaving his height alone */
    chaos.target.x = 100.0F;
    chaos.target.y = 50.0F;
    life_gauge_health = 1.0F; /* and half as strongly again at the last */
    go();
    CHECK_NEAR(own.speed.x, 0.45F, 1e-5F);
    CHECK_FLOAT(own.speed.y, 0.0F);
}

TEST(moving_fast_he_leaves_a_wake)
{
    begin(BOSS_SWIM);
    own.move = MOVE_DRIFT;
    own.speed.x = 0.6F;
    own.speed.y = 9.0F; /* up doesn't count */
    roll_all(0.19F);
    go();
    CHECK_INT(wakes, 0);
    own.speed.z = 0.1F;
    go();
    CHECK_INT(wakes, 1);
    roll_all(0.21F); /* one step in five */
    go();
    CHECK_INT(wakes, 1);
}

/* ---- the swim ------------------------------------------------------------ */

static int swim_until(int submode)
{
    int steps = 0;

    do {
        swim(&boss);
        CHECK(++steps < 500);
    } while (boss_body.submode != submode);
    return steps;
}

TEST(he_swims_three_legs_then_attacks)
{
    begin(BOSS_SWIM);
    own.legs_left = 3;
    pad_stood_on = 4;
    roll_all(0.5F);
    swim(&boss);
    CHECK_INT(boss_body.submode, SWIM_LEG);
    CHECK_INT(own.turn, TURN_HEADING);
    CHECK_INT(own.move & MOVE_HOW, MOVE_TOWARD);
    CHECK_INT(own.legs_left, 2);
    CHECK_FLOAT(own.speed.y, -5.0F);
    CHECK_FLOAT(chaos.target.x, 40.0F);
    CHECK_FLOAT(chaos.target.y, 0.0F);
    CHECK_FLOAT(chaos.target.z, -4.0F);
    CHECK_NEAR((Sint16)own.heading, -1039.6F, 2);
    CHECK_INT(pad_stood_on, PADS);
    CHECK_INT(CHAOS4_VARS(&boss_body)->leg_timer, 90);
    CHECK_INT(swim_until(SWIM_AIM), 90);
    swim(&boss);
    CHECK_INT(own.legs_left, 1);
    CHECK_FLOAT(chaos.target.x, 60.0F); /* no pad stood on: half of 13 */
    swim_until(SWIM_AIM);
    boss_body.pos.x = 20.0F;
    swim(&boss);
    CHECK_INT(own.legs_left, 0);
    CHECK_FLOAT(chaos.target.x, 40.0F); /* the last goes halfway */
    CHECK_INT(boss_next_mode, BOSS_SWIM);
    CHECK_INT(swim_until(SWIM_START), 90);
    CHECK_INT(own.legs_left, 3);
    CHECK_INT(own.attack_count, 1);
    CHECK(boss_next_mode != BOSS_SWIM);
}

TEST(at_the_last_his_legs_take_longer)
{
    begin(BOSS_SWIM);
    own.legs_left = 3;
    life_gauge_health = 1.0F;
    swim(&boss);
    CHECK_INT(CHAOS4_VARS(&boss_body)->leg_timer, 120);
}

static int pad_for(Float health, Float share)
{
    begin(BOSS_SWIM);
    chaos.health = health;
    pad_stood_on = 9;
    rolls[0] = share;
    rolls[1] = 0.01F; /* pad 0 won't do */
    rolls[2] = 0.3F;
    return choose_pad(&chaos);
}

TEST(he_goes_for_player_0s_pad_more_as_he_weakens)
{
    CHECK_INT(pad_for(5.0F, 0.59F), 9);
    CHECK_INT(pad_for(5.0F, 0.61F), 3);
    CHECK_INT(pad_for(4.0F, 0.69F), 9);
    CHECK_INT(pad_for(3.0F, 0.71F), 3);
    CHECK_INT(pad_for(2.0F, 0.89F), 9);
    CHECK_INT(pad_for(1.0F, 0.91F), 3);
    CHECK_INT(pad_stood_on, PADS);
}

/* ---- his choice ---------------------------------------------------------- */

static int attack(Float health, Float distance, Float share)
{
    begin(BOSS_SWIM);
    chaos.health = health;
    hero.pos.x = 0.0F;
    hero.pos.y = 500.0F; /* his height doesn't count */
    hero.pos.z = distance;
    roll_all(share);
    choose_attack(&boss);
    CHECK_INT(boss_last_mode, BOSS_SWIM);
    return boss_next_mode;
}

TEST(his_attack_goes_by_health_and_distance)
{
    CHECK_INT(attack(5.0F, 49.9F, 0.9F), BOSS_SWEEP);
    CHECK_INT(attack(5.0F, 50.0F, 0.9F), BOSS_SICKLE);
    CHECK_INT(attack(5.0F, 100.0F, 0.9F), BOSS_SICKLE);
    CHECK_INT(attack(4.0F, 10.0F, 0.9F), BOSS_SWEEP);
    CHECK_INT(attack(4.0F, 99.0F, 0.74F), BOSS_SICKLE);
    CHECK_INT(attack(4.0F, 99.0F, 0.76F), BOSS_SPLIT);
    CHECK_INT(attack(3.0F, 200.0F, 0.74F), BOSS_SICKLE);
    CHECK_INT(attack(3.0F, 200.0F, 0.76F), BOSS_SPLIT);
    CHECK_INT(attack(2.0F, 10.0F, 0.0F), BOSS_SWEEP);
    CHECK_INT(attack(2.0F, 99.0F, 0.39F), BOSS_SICKLE);
    CHECK_INT(attack(2.0F, 99.0F, 0.41F), BOSS_SPLIT);
    CHECK_INT(attack(2.0F, 99.0F, 0.79F), BOSS_SPLIT);
    CHECK_INT(attack(2.0F, 99.0F, 0.81F), BOSS_LEAP);
    CHECK_INT(attack(1.0F, 100.0F, 0.0F), BOSS_LEAP);
}

TEST(every_second_time_he_surfaces)
{
    begin(BOSS_SWIM);
    choose_attack(&boss);
    CHECK(boss_next_mode != BOSS_SURFACE);
    choose_attack(&boss);
    MODES(BOSS_SURFACE, BOSS_SWIM);
    CHECK_INT(own.attack_count, 0);
    chaos.health = 1.0F; /* and every fourth at the last */
    own.attack_count = 2;
    choose_attack(&boss);
    CHECK(boss_next_mode != BOSS_SURFACE);
    choose_attack(&boss);
    CHECK_INT(boss_next_mode, BOSS_SURFACE);
}

TEST(he_leaps_at_who_flies)
{
    begin(BOSS_SWIM);
    flying = 1;
    choose_attack(&boss);
    MODES(BOSS_LEAP, BOSS_SWIM);
}

/* ---- his start ----------------------------------------------------------- */

TEST(he_waits_for_the_camera_and_tails_starts_a_hit_ahead)
{
    begin(BOSS_WAIT);
    camera_swing_done = 0;
    step_mode(&boss);
    CHECK_LOG("");
    CHECK(boss_shapes[4].flags & SHAPE_OFF);
    CHECK(!(boss_shapes[5].flags & SHAPE_OFF));
    camera_swing_done = 1;
    character = CHARACTER_TAILS;
    step_mode(&boss);
    CHECK_LOG("gauge 0 0 4;");
    CHECK_FLOAT(chaos.health, 4.0F);
    MODES(BOSS_SWIM, BOSS_WAIT);
    begin(BOSS_WAIT);
    character = CHARACTER_KNUCKLES;
    step_mode(&boss);
    CHECK_LOG("gauge 0 0 5;");
}

TEST(he_drops_into_the_swamp)
{
    int i;

    begin(BOSS_INTRO);
    boss_body.pos.y = 100.0F;
    camera_swing_done = 0;
    intro(&boss);
    CHECK_LOG("flare;");
    for (i = 0; boss_body.pos.y > 20.0F; i++) {
        intro(&boss);
    }
    CHECK_INT(i, 73);
    CHECK_LOG("");
    intro(&boss);
    CHECK_LOG("column;fade 1;ripple;sound 16e;");
    for (; boss_body.submode == INTRO_SINK; i++) {
        intro(&boss);
    }
    CHECK_LOG("flare out;");
    CHECK(boss_body.pos.y < -5.0F && boss_body.pos.y > -6.2F);
    for (i = 0; boss_body.submode == INTRO_WAIT; i++) {
        intro(&boss);
    }
    CHECK_INT(i, 78);
    for (i = 0; boss_body.submode != INTRO_END; i++) {
        intro(&boss);
    }
    CHECK_INT(i, 151);
    CHECK_LOG("orbit;held 170;stop 170;");
    CHECK_INT(camera_swing_done, 0);
    intro(&boss);
    CHECK_INT(camera_swing_done, 1);
    MODES(BOSS_WAIT, BOSS_INTRO);
}

/* ---- hits and splashes --------------------------------------------------- */

TEST(a_hurt_throws_player_0_off)
{
    begin(BOSS_SURFACE);
    take_hit(&boss_body);
    CHECK(!threw);
    boss_body.flags = COLLISION_DAMAGED;
    take_hit(&boss_body);
    MODES(BOSS_HIT, BOSS_SURFACE);
    CHECK_INT(boss_body.submode, MODE_DONE);
    CHECK_INT(boss_body.flags, 0);
    CHECK_LOG("sound 16b;shake 0 11 30 1;");
    CHECK_FLOAT(thrown.x, -1.0F);
    CHECK_FLOAT(thrown.y, 2.0F);
    CHECK(boss_shapes[0].flags & SHAPE_OFF);
}

/* the splashes his 7 points make depth under the swamp's top */
static int splash_count(Float depth, Float share)
{
    int i;

    for (i = 0; i < CHAOS4_SHAPES; i++) {
        boss_points[i].pos.y = SWAMP_Y - depth;
    }
    splashes = 0;
    roll_all(share);
    splash(&own);
    return splashes;
}

TEST(his_points_splash_less_the_deeper_they_lie)
{
    begin(BOSS_SWIM);
    CHECK_INT(splash_count(0.0F, 0.1F), 0); /* nothing of him shows */
    own.draw = DRAW_BLOB;
    CHECK_INT(splash_count(10.0F, 0.24F), 7);
    CHECK_FLOAT(splash_at.y, 20.0F);
    CHECK_NEAR(splash_at.x, -2.6F, 0.01F);
    CHECK_INT(splash_count(10.0F, 0.26F), 0);
    CHECK_INT(splash_count(20.0F, 0.19F), 7);
    CHECK_INT(splash_count(20.0F, 0.21F), 0);
    CHECK_INT(splash_count(30.0F, 0.14F), 7);
    CHECK_INT(splash_count(30.0F, 0.16F), 0);
    CHECK_INT(splash_count(40.0F, 0.04F), 7);
    CHECK_INT(splash_count(40.0F, 0.06F), 0);
    CHECK_INT(splash_count(40.1F, 0.01F), 0);
    CHECK_INT(splash_count(-60.0F, 0.24F), 7); /* above it as much */
}

TEST(his_shapes_follow_his_points)
{
    int i;

    begin(BOSS_SWIM);
    for (i = 0; i < CHAOS4_SHAPES; i++) {
        boss_points[i].pos.x = (Float)i;
    }
    place_shapes(&boss_collision);
    for (i = 0; i < CHAOS4_SHAPES; i++) {
        CHECK_FLOAT(boss_shapes[i].center.x, (Float)i);
    }
}
