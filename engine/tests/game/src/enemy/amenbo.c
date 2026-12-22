/* src/enemy/amenbo.c: the water strider that rows in strokes */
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
/* amenbo.c after it, for its VARS */
#include "enemy/amenbo.c"
#undef rand

#include "src/enemy/enemies.h"

static NJS_MOTION motion;

/* an amenbo at the origin, on water, its actions 20 frames long */
static void start(void)
{
    world_setup();
    motion.nbFrame = 20;
    amenbo_row_action.motion = &motion;
    amenbo_chase_action.motion = &motion;
    amenbo_rest_action.motion = &motion;
    on_water = TRUE;
    amenbo_start(&self);
    record->action = &amenbo_row_action;
}

static void step(void)
{
    draws = registers = 0;
    amenbo_step(&self);
}

TEST(an_amenbo_starts)
{
    world_setup();
    random_count = 2;
    randoms[0] = (UNIT / 4) * 3;
    randoms[1] = UNIT / 2;
    floor_y = 9.0F;
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    amenbo_start(&self);
    CHECK_INT(collision.kind, COLLISION_ENEMY);
    CHECK_INT(collision.count, 1);
    CHECK_INT(work.mode, AMENBO_ROW);
    CHECK_INT(work.submode, 0);
    CHECK_INT(work.tick, 5);
    CHECK_INT(TASK_TIMER(&work), 75);
    check_point(&work.pos, 1.0F, 9.0F, 3.0F);
    check_point(&work.scl, 1.0F, 1.0F, 0.0F);
    check_point(&record->home, 1.0F, 9.0F, 3.0F);
    check_point(&record->probe_offset, 0.0F, 10.0F, 0.0F);
    CHECK_FLOAT(record->sight_distance, 40000.0F);
    CHECK_FLOAT(record->near_distance, 900.0F);
    CHECK_FLOAT(record->top, 10.0F);
    CHECK_FLOAT(record->radius, 15.0F);
    CHECK_FLOAT(record->bottom, -10.0F);
    CHECK_FLOAT(record->floor_bounce, 1.0F);
    CHECK_FLOAT(record->friction, 1.0F);
    CHECK_FLOAT(record->unk_c4, 1.0F);
    CHECK_FLOAT(record->wall_bounce, 1.0F);
#ifdef SA_US
    CHECK_PTR(record->action, &amenbo_row_action);
#endif
    CHECK_FLOAT(record->frame, 0.0F);
    CHECK_PTR(self.motion, &record->motion);
    CHECK_PTR(self.step, amenbo_step);
    CHECK_PTR(self.draw, amenbo_draw);
    CHECK_PTR(self.destructor, amenbo_destroy);
    CHECK_INT(record->flags & ENEMY_WATER, ENEMY_WATER);
    self.destructor(&self);
}

TEST(an_amenbo_rows)
{
    int i;

    start();
    record->aim_y = 0;
    step();
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_NEAR(record->frame, 0.7F, 0.0001F);
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 1);
    CHECK_FLOAT(leave_range, 490000.0F);
    CHECK_INT(record->sight_angle, NJM_DEG_ANG(80));
    CHECK_PTR(record->action, &amenbo_row_action);
    CHECK_FLOAT(work.pos.x, 0.0F);
    for (i = 1; i < 70; i++) {
        step();
    }
    CHECK_INT(work.ang.y, 0);
    CHECK(work.pos.x > 1.0F); /* it has pulled ahead, along its heading */
    CHECK_FLOAT(work.pos.z, 0.0F);
    CHECK_NEAR(record->frame, 19.9F, 0.8F); /* it holds its last frame */
    step(); /* then turns to its left */
    CHECK_INT(record->aim_y, STROKE_TURN);
    CHECK_INT(record->turn_speed, 0x60);
    CHECK_INT(work.ang.y, 0x60);
    for (i = 71; i < 151; i++) {
        step();
        CHECK_INT(VARS(&work)->strokes, 0);
    }
    CHECK_INT(work.mode, AMENBO_ROW);
    step();
    CHECK_INT(VARS(&work)->strokes, 1);
    CHECK_INT(TASK_TIMER(&work), 0);
    CHECK_INT(work.mode, AMENBO_ROW);
    CHECK_NEAR(record->frame, 0.7F, 0.0001F);
    CHECK_INT(work.flags & AMENBO_NEW_STROKE, 0);
}

TEST(when_a_stroke_pulls)
{
    static const Float frames[4] = {7.0F, 7.1F, 13.9F, 14.0F};
    int i, mode;

    for (mode = AMENBO_ROW; mode <= AMENBO_CHASE; mode++) {
        Float pull = mode == AMENBO_ROW     ? 0.3F
                     : mode == AMENBO_CHASE ? 0.35F
                                            : 0.0F;

        for (i = 0; i < 4; i++) {
            start();
            work.mode = (Sint8)mode;
            work.ang.y = 0x2000;
            record->frame = frames[i];
            amenbo_stroke(&work, record);
            CHECK_NEAR(record->motion.accel.x,
                       i == 1 || i == 2 ? pull * 0.70711F : 0.0F, 0.0001F);
            CHECK_NEAR(record->motion.accel.z,
                       i == 1 || i == 2 ? pull * -0.70711F : 0.0F, 0.0001F);
        }
    }
}

static void end_stroke(int mode, int timer, int strokes, int flags)
{
    start();
    random_count = 1;
    randoms[0] = UNIT / 2;
    work.mode = (Sint8)mode;
    work.tick = 3;
    work.timer = (Sint16)timer;
    work.flags = flags;
    record->frame = 15.0F;
    VARS(&work)->strokes = (Uint8)strokes;
    amenbo_stroke(&work, record);
}

TEST(how_a_stroke_ends)
{
    int i;

    for (i = 0; i < 2; i++) {
        int mode = i == 0 ? AMENBO_ROW : AMENBO_CHASE;
        int last = i == 0 ? 150 : 35;

        end_stroke(mode, last, 0, 0);
        CHECK_INT(TASK_TIMER(&work), last + 1);
        CHECK_INT(work.flags, 0);
        CHECK_FLOAT(record->frame, 15.0F);
        CHECK_INT(work.mode, mode);
        end_stroke(mode, last + 1, 3, 0);
        CHECK_INT(TASK_TIMER(&work), 0);
        CHECK_INT(work.flags, AMENBO_NEW_STROKE);
        CHECK_FLOAT(record->frame, 0.0F);
        CHECK_INT(work.mode, AMENBO_ROW);
        CHECK_INT(VARS(&work)->strokes, 4);
        CHECK_INT(work.tick, 3);
        end_stroke(mode, last + 1, 4, 0);
        CHECK_INT(work.mode, AMENBO_REST);
        CHECK_INT(VARS(&work)->strokes, 0);
        CHECK_INT(work.tick, 4);
        end_stroke(mode, last + 1, 4, AMENBO_SEES);
        CHECK_INT(work.mode, AMENBO_CHASE);
        CHECK_INT(VARS(&work)->strokes, 4);
    }
}

TEST(how_an_amenbo_turns)
{
    start();
    work.mode = AMENBO_CHASE;
    work.ang.y = 0x1000;
    record->aim_y = 0x1000;
    work.timer = CHASE_AIM;
    work.flags = AMENBO_PLAYER_LEFT;
    amenbo_turn(&work, record);
    CHECK_INT(record->aim_y, 0x1000 + STROKE_TURN);
    CHECK_INT(record->turn_speed, 0x200);
    CHECK_INT(work.ang.y, 0x1200);
    work.flags = 0;
    amenbo_turn(&work, record);
    CHECK_INT(record->aim_y, 0x1200 - STROKE_TURN);
    CHECK_INT(work.ang.y, 0x1000);
    work.timer = CHASE_AIM + 1; /* it aims once a stroke */
    amenbo_turn(&work, record);
    CHECK_INT(record->aim_y, 0x1200 - STROKE_TURN);
    CHECK_INT(work.ang.y, 0xe00);
    /* rowing, always to its left */
    work.mode = AMENBO_ROW;
    work.timer = ROW_AIM;
    amenbo_turn(&work, record);
    CHECK_INT(record->aim_y, 0xe00 + STROKE_TURN);
    CHECK_INT(work.ang.y, 0xe60);
    work.mode = AMENBO_REST;
    amenbo_turn(&work, record);
    CHECK_INT(work.ang.y, 0xe60);
    /* off the water, home */
    record->home.z = -100.0F;
    record->turn_speed = 0x10;
    work.flags = AMENBO_TURNED_BACK;
    amenbo_turn(&work, record);
    CHECK_INT(work.ang.y, 0xe70);
    CHECK_NEAR(record->aim_y, 0x4000, 1);
    work.flags = AMENBO_HOME;
    amenbo_turn(&work, record);
    CHECK_INT(work.ang.y, 0xe80);
}

TEST(aiming_in_each_mode)
{
    start();
    work.ang.y = 0x5000;
    record->turn_speed = 7;
    work.mode = AMENBO_ROW;
    work.timer = ROW_AIM;
    amenbo_aim_right(&work, record);
    CHECK_INT(record->aim_y, 0x5000 - STROKE_TURN);
    CHECK_INT(record->turn_speed, 0x60);
    work.timer = ROW_AIM - 1;
    record->aim_y = 1;
    amenbo_aim_right(&work, record);
    amenbo_aim_left(&work, record);
    CHECK_INT(record->aim_y, 1);
    work.mode = AMENBO_REST;
    record->turn_speed = 7;
    amenbo_aim_right(&work, record);
    amenbo_aim_left(&work, record);
    CHECK_INT(record->turn_speed, 7);
}

TEST(what_an_amenbo_sees)
{
    start();
    record->sight_angle = NJM_DEG_ANG(80);
    work.flags = AMENBO_SEES | AMENBO_PLAYER_LEFT;
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_PLAYER_LEFT); /* it keeps the side */
    place(&players[0].pos, 100.0F, 0.0F, 50.0F);
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_SEES);
    place(&players[0].pos, 100.0F, 0.0F, -50.0F);
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_SEES | AMENBO_PLAYER_LEFT);
    /* behind it, only when near */
    place(&players[0].pos, -31.0F, 0.0F, -1.0F);
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_PLAYER_LEFT);
    place(&players[0].pos, -29.0F, 0.0F, -1.0F);
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_SEES | AMENBO_PLAYER_LEFT);
    /* the second player's side is the one kept */
    player_work[1] = &players[1];
    place(&players[1].pos, 0.0F, 150.0F, 130.0F);
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_SEES);
    place(&players[1].pos, 0.0F, 150.0F, 135.0F); /* past 200 */
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_SEES | AMENBO_PLAYER_LEFT);
    player_work[0] = NULL;
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_PLAYER_LEFT);
}

/* each at its very edge, away from the origin */
TEST(where_its_sight_ends)
{
    Angle toward;

    start();
    place(&work.pos, 1000.0F, 2000.0F, 3000.0F);
    record->sight_angle = NJM_DEG_ANG(80);
    work.ang.y = 0xa00;
    place(&players[0].pos, 1100.0F, 2000.0F, 2950.0F); /* 26.6 degrees */
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_SEES | AMENBO_PLAYER_LEFT);
    toward = (Angle)(atan2f(100.0F, -50.0F) * ANGLE_PER_RADIAN) - Z_TURN;
    work.ang.y = toward; /* straight ahead is to its right */
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_SEES);
    work.ang.y = 0;
    record->sight_angle = toward;
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_PLAYER_LEFT);
    record->sight_angle = toward + 1;
    amenbo_look(&work, record);
    CHECK_INT(work.flags, AMENBO_SEES | AMENBO_PLAYER_LEFT);
    /* 200 off */
    work.flags = 0;
    place(&players[0].pos, 1120.0F, 2160.0F, 3000.0F);
    amenbo_look(&work, record);
    CHECK_INT(work.flags, 0);
    /* 30 behind */
    place(&players[0].pos, 970.0F, 2000.0F, 3000.0F);
    amenbo_look(&work, record);
    CHECK_INT(work.flags & AMENBO_SEES, 0);
    /* it looks for two players, no more */
    player_work[0] = NULL;
    player_work[2] = &players[0];
    place(&players[0].pos, 1010.0F, 2000.0F, 3000.0F);
    work.flags = 0;
    amenbo_look(&work, record);
    CHECK_INT(work.flags, 0);
    player_work[2] = NULL;
}

TEST(how_an_amenbo_moves)
{
    start();
    place(&record->motion.speed, 1.0F, 5.0F, -2.0F);
    record->motion.accel.x = 0.5F;
    record->motion.accel.z = 0.25F;
    amenbo_move(&work, record);
    CHECK_NEAR(record->motion.speed.x, 1.46F, 0.0001F);
    CHECK_NEAR(record->motion.speed.z, -1.67F, 0.0001F);
    CHECK_NEAR(work.pos.x, 1.46F, 0.0001F);
    CHECK_NEAR(work.pos.z, -1.67F, 0.0001F);
    CHECK_FLOAT(work.pos.y, 0.0F);
    CHECK_FLOAT(record->motion.accel.x, 0.0F);
    CHECK_FLOAT(record->motion.accel.z, 0.0F);
    /* what's nearly still stops, but for its last drag */
    place(&record->motion.speed, 0.0099F, 0.0F, -0.0099F);
    amenbo_move(&work, record);
    CHECK_NEAR(record->motion.speed.x, -0.0004F, 0.00001F);
    CHECK_NEAR(record->motion.speed.z, 0.0004F, 0.00001F);
    place(&record->motion.speed, -0.0101F, 0.0F, 0.0101F);
    amenbo_move(&work, record);
    CHECK_NEAR(record->motion.speed.x, -0.0097F, 0.0001F);
    CHECK_NEAR(record->motion.speed.z, 0.0097F, 0.0001F);
    place(&record->motion.speed, -0.01F, 0.0F, 0.01F);
    amenbo_move(&work, record);
    CHECK_NEAR(record->motion.speed.x, -0.0096F, 0.0001F);
    CHECK_NEAR(record->motion.speed.z, 0.0096F, 0.0001F);
}

static Float animated(int mode, Float frame, int flags)
{
    work.mode = (Sint8)mode;
    work.flags = flags;
    record->frame = frame;
    amenbo_animate(&work, record);
    return record->frame;
}

TEST(how_an_amenbo_is_animated)
{
    start();
    CHECK_NEAR(animated(AMENBO_ROW, 5.0F, 0), 5.7F, 0.0001F);
    CHECK_NEAR(animated(AMENBO_ROW, 5.0F, AMENBO_NEW_STROKE), 0.7F, 0.0001F);
    CHECK_INT(work.flags, 0);
    CHECK_NEAR(animated(AMENBO_ROW, 19.4F, 0), 19.9F, 0.0001F);
    CHECK_NEAR(animated(AMENBO_CHASE, 5.0F, 0), 6.2F, 0.0001F);
    CHECK_NEAR(animated(AMENBO_CHASE, 5.0F, AMENBO_NEW_STROKE), 1.2F, 0.0001F);
    CHECK_INT(work.flags, 0);
    CHECK_NEAR(animated(AMENBO_CHASE, 18.9F, 0), 19.9F, 0.0001F);
    CHECK_NEAR(animated(AMENBO_REST, 5.0F, 0), 5.8F, 0.0001F);
    CHECK_INT(work.mode, AMENBO_REST);
    /* @bug: the rest's end reads the record's flags */
    CHECK_FLOAT(animated(AMENBO_REST, 19.3F, 0), 0.0F);
    CHECK_INT(work.mode, AMENBO_CHASE);
    record->flags &= ~ENEMY_UNK_400;
    CHECK_FLOAT(animated(AMENBO_REST, 19.3F, AMENBO_SEES), 0.0F);
    CHECK_INT(work.mode, AMENBO_ROW);
    CHECK_FLOAT(animated(AMENBO_HIT, 19.3F, 0), 19.3F);
    /* the last frame itself shows */
    CHECK_FLOAT(animated(AMENBO_ROW, just_before(20.0F, 0.7F), 0), 20.0F);
    CHECK_FLOAT(animated(AMENBO_CHASE, just_before(20.0F, 1.2F), 0), 20.0F);
    CHECK_FLOAT(animated(AMENBO_REST, just_before(20.0F, 0.8F), 0), 20.0F);
    CHECK_INT(work.mode, AMENBO_REST);
}

TEST(an_amenbo_keeps_on_the_water)
{
    start();
    place(&record->last_pos, 7.0F, 8.0F, 9.0F);
    place(&record->motion.speed, 1.0F, 0.0F, -2.0F);
    amenbo_keep_on_water(&work, record);
    CHECK_INT(work.flags & AMENBO_TURNED_BACK, 0);
    CHECK_FLOAT(work.pos.x, 0.0F);
    on_water = FALSE;
    work.ang.x = work.ang.z = 5;
    amenbo_keep_on_water(&work, record);
    CHECK_INT(work.flags & AMENBO_TURNED_BACK, AMENBO_TURNED_BACK);
    check_point(&work.pos, 7.0F, 8.0F, 9.0F);
    CHECK_FLOAT(record->motion.speed.x, -1.0F);
    CHECK_FLOAT(record->motion.speed.z, 2.0F);
    CHECK_INT(work.ang.x, 0);
    CHECK_INT(work.ang.z, 0);
    on_water = TRUE;
    amenbo_keep_on_water(&work, record);
    CHECK_INT(work.flags & AMENBO_TURNED_BACK, 0);
}

TEST(an_amenbo_chases_and_rests)
{
    start();
    work.mode = AMENBO_CHASE;
    place(&players[0].pos, -100.0F, 0.0F, -50.0F); /* behind it */
    record->aim_y = 0;
    step();
    CHECK_INT(record->sight_angle, NJM_DEG_ANG(180));
    CHECK_PTR(record->action, &amenbo_chase_action);
    CHECK_INT(work.flags & AMENBO_SEES, AMENBO_SEES);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_NEAR(record->frame, 1.2F, 0.0001F);
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 1);
    work.mode = AMENBO_REST;
    record->frame = 0.0F;
    place(&record->motion.speed, 1.0F, 0.0F, 0.0F);
    step();
    CHECK_INT(record->sight_angle, NJM_DEG_ANG(180));
    CHECK_PTR(record->action, &amenbo_rest_action);
    CHECK_NEAR(record->frame, 0.8F, 0.0001F);
    CHECK_FLOAT(work.pos.x, 0.0F); /* a rest holds it still */
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(draws, 1);
}

TEST(an_amenbo_is_hit)
{
    int mode, i;

    for (mode = AMENBO_ROW; mode <= AMENBO_CHASE; mode++) {
        start();
        work.mode = (Sint8)mode;
        TASK_TIMER(&work) = 5;
        hit_by(COLLISION_PLAYER);
        step();
        CHECK_INT(work.mode, AMENBO_HIT);
        CHECK_INT(work.vars.b[1], 0);
        CHECK_INT(work.vars.b[2], 1);
        CHECK_INT(speeds, 1);
        CHECK_INT(sped_player, 0);
        check_point(&sped, 0.0F, 2.0F, 0.0F);
#ifdef SA_US
        CHECK_FLOAT(work.scl.z, 0.35F); /* after its draw */
        CHECK_INT(TASK_TIMER(&work), 0);
#else
        CHECK_NEAR(work.scl.z, 0.308F, 0.0001F);
#endif
    }
    start();
    hit_by(COLLISION_ATTACK);
    amenbo_take_hit(&work, record);
    CHECK_INT(work.mode, AMENBO_HIT);
    CHECK_INT(speeds, 0);
    for (i = 0; work.mode == AMENBO_HIT; i++) {
        CHECK(i < 40);
        step();
        CHECK_INT(draws, 1);
        CHECK_INT(registers, 1);
        CHECK_INT(explosions, 0);
    }
    CHECK_INT(i, 17);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    step();
    CHECK_INT(explosions, 1);
    check_point(&explosion_at, 1.0F, 7.0F, 3.0F);
    CHECK_FLOAT(explosion_scale, 1.4F);
    CHECK_INT(animals, 1);
    CHECK_INT(animal_kind, 1);
    check_point(&animal_at, 1.0F, 17.0F, 3.0F);
    CHECK_INT(made, 11 + DEBRIS_COUNT);
    CHECK_INT(kills, 1);
    CHECK_INT(registers, 0);
}

TEST(without_a_hit)
{
    start();
    collision.hit = &touching;
    amenbo_take_hit(&work, record);
    CHECK_INT(work.mode, AMENBO_ROW);
}

TEST(how_its_scale_springs)
{
    start();
    place(&work.scl, 9.0F, 1.5F, 0.5F);
    amenbo_spring_scale(&work);
    CHECK_NEAR(work.scl.z, 0.28F, 0.0001F);
    CHECK_NEAR(work.scl.y, 1.78F, 0.0001F);
    CHECK_NEAR(work.scl.x, 0.22F, 0.0001F);
}

static void check_drawn(Float x, Float y)
{
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &amenbo_row_action);
    CHECK_PTR(drawn[0].texlist, &e_amenbo_texlist);
    CHECK_FLOAT(drawn[0].frame, 6.5F);
    CHECK_FLOAT(view_radius, 20.0F);
    check_point(&drawn[0].at, 100.0F, 200.0F, 300.0F);
    check_point(&drawn[0].x, -x, 0.0F, 0.0F); /* a half turn in all */
    check_point(&drawn[0].y, 0.0F, y, 0.0F);
    check_point(&drawn[0].z, 0.0F, 0.0F, -x);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(how_an_amenbo_draws)
{
    start();
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    place(&work.scl, 9.0F, 1.5F, 0.5F);
    work.ang.y = 0x4000;
    record->frame = 6.5F;
    draws = 0;
    amenbo_draw_body(&work, record);
    check_drawn(0.22F, 1.78F);
    draws = 0;
    self.draw(&self);
    check_drawn(0.22F, 1.78F); /* which leaves the spring as it is */
    in_view = FALSE;
    draws = 0;
    self.draw(&self);
    amenbo_draw_body(&work, record);
    CHECK_INT(draws, 0);
    CHECK_NEAR(work.scl.y, 1.78F, 0.0001F);
#ifdef SA_US
    in_view = TRUE;
    self.motion = NULL;
    self.draw(&self);
    CHECK_INT(draws, 0);
#endif
}

TEST(an_amenbo_leaves)
{
    start();
    leaving = TRUE;
    step();
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 0);
    CHECK_INT(TASK_TIMER(&work), 0);
}

TEST(an_amenbo_in_the_editor)
{
    start();
    edit_mode = 1;
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    step();
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &amenbo_object);
    CHECK_PTR(drawn[0].texlist, &e_amenbo_texlist);
    check_point(&drawn[0].at, 1.0F, 2.0F, 3.0F);
    check_point(&drawn[0].z, 1.0F, 0.0F, 0.0F);
    CHECK_INT(leaves, 0);
    CHECK_INT(_stack_size_, DEPTH);
}
