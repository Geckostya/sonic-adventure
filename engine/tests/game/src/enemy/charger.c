/* src/enemy/charger.c: the can that rams player 0 */
#include <stdlib.h>

static int randoms[8];
static int random_count, random_next;

static int test_rand(void)
{
    return random_count == 0 ? 0 : randoms[random_next++ % random_count];
}

#include "check.h"

#define rand test_rand
#include "enemy/charger.c"
#include "enemy/enemy.c"
#undef rand

#include "src/enemy/enemies.h"

static void start(void)
{
    world_setup();
    floor_y = 2.0F;
    charger_start(&self);
    work.pos.y = 10.0F;
}

/* one step, which draws the can's seven models */
static void step(void)
{
    draws = registers = 0;
    self.step(&self);
}

TEST(a_charger_starts)
{
    world_setup();
    floor_y = 2.0F;
    place(&work.pos, 1.0F, 50.0F, 3.0F);
    work.submode = work.tick = 5;
    charger_start(&self);
    CHECK_INT(work.submode, 0);
    CHECK_INT(work.tick, 0);
    CHECK_INT(collision.kind, COLLISION_ENEMY);
    CHECK_INT(collision.count, 2);
    CHECK_PTR(self.motion, &record->motion);
    CHECK_PTR(self.step, charger_step);
    CHECK_INT(work.mode, CHARGER_WANDER);
    CHECK_FLOAT(work.pos.y, 2.0F);
    check_point(&record->home, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(record->sight_distance, 90000.0F);
    CHECK_FLOAT(record->near_distance, 6400.0F);
    CHECK_FLOAT(record->motion.speed.x, 0.3F);
    CHECK_INT(record->turn_speed, 0x200);
    self.destructor(&self);
    CHECK_INT(kills, 0);
}

TEST(a_charger_wanders)
{
    start();
    step();
    CHECK_FLOAT(work.pos.x, 0.3F);
    CHECK_INT(work.ang.y, 0);
    CHECK_INT(draws, 7);
    CHECK_INT(registers, 1);
    CHECK_FLOAT(leave_range, 250000.0F);
    check_point(&record->last_pos, 0.3F, work.pos.y, 0.0F);
    /* hovering 8 up, and 0.4 to either side */
    CHECK_NEAR(work.pos.y, 10.0F + (0.4F * njSin(0x400)), 0.001F);
    CHECK_INT(record->phase, 0x400);
    record->phase = 0x4000 - 0x400;
    record->motion.speed.x = 0.1F;
    record->motion.speed.z = 1.0F;
    work.ang.y = 0x4000;
    step();
    CHECK_NEAR(work.pos.y, 10.4F, 0.001F);
    CHECK_NEAR(record->motion.speed.x, 0.12F, 0.0001F);
    CHECK_NEAR(work.pos.x, 1.3F, 0.001F);
    CHECK_NEAR(work.pos.z, -0.12F, 0.001F);
    leaving = TRUE;
    step();
    CHECK_INT(registers, 0);
}

TEST(a_charger_far_from_home)
{
    start();
    work.pos.x = 299.0F;
    step();
    CHECK_INT(work.submode, 0);
    CHECK_INT(work.ang.y, 0);
    work.pos.x = 301.0F;
    step();
    CHECK_INT(work.submode, CHARGER_FAR);
    CHECK_INT((Uint16)work.ang.y, 0x10000 - 0x200);
    work.pos.x = 200.0F;
    step();
    CHECK_INT(work.submode, 0);
}

TEST(uneven_ground_sends_it_back)
{
    start();
    step();
    floor_y = 2.6F;
    step();
    CHECK_INT(work.submode, CHARGER_OFF_LEVEL);
    CHECK_FLOAT(work.pos.x, 0.3F); /* where it was the step before */
    CHECK_INT(work.ang.y, 0);
    step(); /* then it turns home */
    CHECK_INT((Uint16)work.ang.y, 0x10000 - 0x200);
    floor_y = 2.4F;
    step();
    CHECK_INT(work.submode, 0);
    floor_y = 1.4F;
    step();
    CHECK_INT(work.submode, CHARGER_OFF_LEVEL);
    floor_y = 1.6F;
    step();
    CHECK_INT(work.submode, 0);
}

TEST(the_edges_of_its_place)
{
    start();
    place(&work.pos, 300.0F, record->home.y, 0.0F);
    charger_mark_far(&work, record);
    CHECK_INT(work.submode, 0);
    floor_y = record->home.y + LEVEL_RANGE;
    charger_hover(&work, record);
    CHECK_INT(work.submode, 0);
    floor_y = record->home.y - LEVEL_RANGE;
    charger_hover(&work, record);
    CHECK_INT(work.submode, 0);
}

TEST(a_charger_sees_and_rams)
{
    int i;

    start();
    place(&players[0].pos, 100.0F, 10.0F, -100.0F);
    step();
    CHECK_INT(work.mode, CHARGER_FACE);
    CHECK_INT(work.submode, CHARGER_SEES);
    CHECK_INT(work.ang.y, 0x200);
    CHECK_INT(TASK_TIMER(&work), 0);
    for (i = 1; work.mode == CHARGER_FACE; i++) {
        CHECK(i < 200);
        step();
        CHECK_INT(registers, 1);
    }
    CHECK_INT(i, 103); /* 102 steps in place */
    CHECK_NEAR(work.pos.x, 0.3F, 0.001F);
    CHECK_NEAR(work.ang.y, 0x2000, 32);
    CHECK_INT(work.mode, CHARGER_RAM);
    check_point(&record->target, 100.0F, 10.0F, -100.0F);
    /* it speeds up to 2.4, then brakes, on toward where the player was */
    place(&players[0].pos, 0.0F, 10.0F, 200.0F);
    step();
    CHECK_NEAR(record->motion.speed.x, 0.36F, 0.0001F);
    for (i = 1; i < 30; i++) {
        step();
    }
    CHECK_NEAR(record->motion.speed.x, 0.36F + (29.0F * 0.06F), 0.0001F);
    CHECK_INT(work.mode, CHARGER_RAM);
    for (; work.mode == CHARGER_RAM; i++) {
        CHECK(i < 300);
        step();
    }
    CHECK(record->motion.speed.x < 1.0F);
    CHECK(enemy_target_distance2(&work, record) < 105.0F);
    CHECK_INT(work.mode, CHARGER_STOP);
    CHECK_INT(TASK_TIMER(&work), 0);
}

TEST(a_ram_times_out)
{
    start();
    work.mode = CHARGER_RAM;
    record->target.x = FAR_OFF;
    TASK_TIMER(&work) = 300;
    step();
    CHECK_INT(work.mode, CHARGER_RAM);
    step();
    CHECK_INT(work.mode, CHARGER_STOP);
}

TEST(when_a_ram_brakes)
{
    start();
    work.mode = CHARGER_RAM;
    /* it brakes 2.4 * 2.4 / 0.06 = 96 off */
    record->motion.speed.x = 2.4F;
    work.pos.x = 0.0F;
    record->target.x = 97.0F;
    record->target.y = 10.0F;
    step();
    CHECK_FLOAT(record->motion.speed.x, 2.4F);
    step();
    CHECK_NEAR(record->motion.speed.x, 2.37F, 0.0001F);
}

TEST(a_ram_ends_within_10)
{
    Float stopping;

    start();
    work.mode = CHARGER_RAM;
    record->target.x = 10.0F;
    record->target.y = 10.0F;
    step();
    CHECK_INT(work.mode, CHARGER_RAM);
    place(&work.pos, 1.0F, 10.0F, 0.0F);
    step();
    CHECK_INT(work.mode, CHARGER_STOP);
    /* just where the brake would stop it, it still speeds up */
    start();
    work.mode = CHARGER_RAM;
    record->motion.speed.x = 1.0F;
    stopping = 1.0F * 1.0F * (-1.0F / (2.0F * BRAKE));
    record->target.x = stopping;
    record->target.y = 10.0F;
    step();
    CHECK_NEAR(record->motion.speed.x, 1.06F, 0.0001F);
}

TEST(a_charger_stops)
{
    int i;

    start();
    work.mode = CHARGER_STOP;
    record->motion.speed.x = 0.1F;
    step();
    CHECK_NEAR(record->motion.speed.x, 0.07F, 0.0001F);
    CHECK_NEAR(work.pos.x, 0.07F, 0.0001F);
    step();
    step();
    CHECK_FLOAT(record->motion.speed.x, 0.04F);
    for (i = 3; work.mode == CHARGER_STOP; i++) {
        CHECK(i < 80);
        step();
    }
    CHECK_INT(i, 62);
    CHECK_INT(work.mode, CHARGER_WANDER);
}

static void touch(int base, int top, int flags)
{
    touching.kind = COLLISION_PLAYER;
    own_shapes[0].hit = base ? &touching : NULL;
    own_shapes[1].hit = top ? &touching : NULL;
    work.flags = flags;
    sends = bounces = 0;
    charger_take_touch(&work, record);
}

TEST(a_charger_knocks_the_player)
{
    Angle away;

    start();
    place(&players[0].pos, 10.0F, 5.0F, 0.0F);
    players[0].ang.y = 0x3000;
    touch(1, 1, COLLISION_TOUCHING);
    CHECK_INT(sends, 1);
    CHECK_INT(bounces, 0);
    check_point(&sent, 2.5F, 1.2F, 0.0F);
    CHECK_INT(sent_ang[0], 0);
    CHECK_NEAR(sent_ang[1], 0x4000, 1);
    CHECK_INT(sent_ang[2], 0);
    CHECK_INT(sent_steps, 60);
    CHECK_FLOAT(players[0].pos.y, 6.0F);
    /* a player facing it flies backward */
    players[0].ang.y = 0x3000 + 0x8000;
    touch(1, 0, COLLISION_UNDER);
    check_point(&sent, -2.5F, 1.2F, 0.0F);
    CHECK_NEAR(sent_ang[1], 0xc000, 1);
    away = sent_ang[1] - 0x8000;
    /* a quarter turn off is not yet facing it */
    players[0].ang.y = away - 0x4000;
    players[0].ang.x = 5;
    players[0].ang.z = 6;
    touch(1, 0, COLLISION_TOUCHING);
    CHECK_FLOAT(sent.x, 2.5F);
    CHECK_INT(sent_ang[1], away);
    CHECK_INT(players[0].ang.x, 5);
    CHECK_INT(players[0].ang.z, 6);
    players[0].ang.y = away - 0x4001;
    touch(1, 0, COLLISION_TOUCHING);
    CHECK_FLOAT(sent.x, -2.5F);
    CHECK_INT(sent_ang[1], away + 0x8000);
    players[0].pos.y = 6.0F;
    /* the top bounces it */
    touch(0, 1, COLLISION_TOUCHING);
    CHECK_INT(sends, 0);
    CHECK_INT(bounces, 1);
    check_point(&bounced, 0.0F, 5.0F, 0.0F);
    touch(0, 0, COLLISION_TOUCHING);
    CHECK_INT(sends + bounces, 0);
    touch(1, 1, ~(COLLISION_TOUCHING | COLLISION_UNDER));
    CHECK_INT(sends + bounces, 0);
    touching.kind = COLLISION_ATTACK;
    work.flags = COLLISION_TOUCHING;
    own_shapes[0].hit = own_shapes[1].hit = &touching;
    charger_take_touch(&work, record);
    CHECK_INT(sends + bounces, 0);
}

/* every mode but the last takes a touch */
TEST(a_charger_is_touched_in_each_mode)
{
    int mode;

    for (mode = CHARGER_WANDER; mode <= CHARGER_STOP; mode++) {
        start();
        touching.kind = COLLISION_PLAYER;
        own_shapes[1].hit = &touching;
        work.flags = COLLISION_TOUCHING;
        work.mode = (Sint8)mode;
        step();
        CHECK_INT(bounces, 1);
        CHECK_INT(draws, 7);
        CHECK_INT(shadows, 2);
        CHECK_FLOAT(shadow_scale, 1.2F);
    }
}

TEST(which_way_it_knocks)
{
    start();
    place(&work.pos, 100.0F, 10.0F, 50.0F);
    place(&players[0].pos, 110.0F, 5.0F, 60.0F);
    players[0].ang.y = 0x2000;
    touch(1, 0, COLLISION_TOUCHING);
    CHECK_NEAR(sent_ang[1], 0x2000, 1);
    check_point(&sent, 2.5F, 1.2F, 0.0F);
}

TEST(across_its_heading)
{
    start();
    work.ang.y = 0x2000;
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    record->motion.speed.x = 1.0F;
    record->motion.speed.z = 3.0F;
    charger_move(&work, record);
    check_point(&work.pos, 4.0F * 0.70711F, 0.0F, 2.0F * 0.70711F);
}

TEST(a_charger_goes)
{
    start();
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    work.mode = CHARGER_GONE;
    step();
    CHECK_INT(animals, 1);
    CHECK_INT(animal_kind, 10);
    check_point(&animal_at, 1.0F, 2.0F, 3.0F);
    CHECK_INT(kills, 1);
    CHECK_INT(leaves, 0);
    CHECK_INT(registers, 0);
}

static void check_drawn(int i, const void *what, Float x, Float y, Float z,
                        Float across, Float up, Float red, Float green,
                        Float blue)
{
    CHECK_PTR(drawn[i].what, what);
    check_point(&drawn[i].at, x, y, z);
    CHECK_NEAR(drawn[i].z.x, across, 0.001F); /* turned a quarter */
    CHECK_NEAR(drawn[i].y.y, up, 0.001F);
    CHECK_FLOAT(drawn[i].material[0], 1.0F);
    CHECK_FLOAT(drawn[i].material[1], red);
    CHECK_FLOAT(drawn[i].material[2], green);
    CHECK_FLOAT(drawn[i].material[3], blue);
}

TEST(how_a_charger_draws)
{
    start();
    place(&work.pos, 100.0F, 10.0F, 0.0F);
    work.ang.y = 0x4000;
    charger_draw(&work, record);
    CHECK_INT(draws, 7);
    check_drawn(0, &marker_cylinder_object, 100, 10, 0, 0.7F, 0.5F, 0, 1, 0);
    check_drawn(1, &marker_cylinder_object, 100, 8, 0, 1.2F, 0.15F, 0.5F, 0.5F,
                0);
    check_drawn(2, &marker_cylinder_object, 100, 13.1F, 0, 1.0F, 0.2F, 1, 0, 0);
    check_drawn(3, &marker_object, 104, 10, -10, 0.25F, 0.25F, 1, 1, 1);
    check_drawn(4, &marker_object, 104, 10, -12.55F, 0.05F, 0.05F, 0, 0, 0);
    check_drawn(5, &marker_object, 96, 10, -10, 0.25F, 0.25F, 1, 1, 1);
    check_drawn(6, &marker_object, 96, 10, -12.55F, 0.05F, 0.05F, 0, 0, 0);
    CHECK_FLOAT(material[2], 1.0F);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(a_charger_in_the_editor)
{
    start();
    edit_mode = 1;
    work.ang.y = 0x4000;
    step();
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 0);
    check_drawn(0, &marker_cylinder_object, 0, 10, 0, -1.25F, 0.5F, 0, 1, 0);
    CHECK_NEAR(drawn[0].x.x, 0.0F, 0.00002F);
    CHECK_FLOAT(material[1], 1.0F);
    CHECK_INT(_stack_size_, DEPTH);
}
