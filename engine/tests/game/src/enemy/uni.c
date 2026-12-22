/* src/enemy/uni.c: the sea urchins, their spikes and their fireballs */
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
#include "enemy/uni.c"
#undef rand

#define SOUND_RULES {SE_BURNING, 1, 1, 0}
#include "src/enemy/enemies.h"

static Bool held, second_picture;
static struct task *released;
static NJS_MODEL ball;

Bool stage_paused(void)
{
    return held;
}

int present_drawing(const struct task *task)
{
    return second_picture;
}

void lockon_release(struct task *task)
{
    released = task;
}

typedef void (*start_fn)(struct task *task);

static const start_fn kinds[3] = {uni_a_start, uni_b_start, uni_c_start};

/* where the disc starts E UNI B's and C's children, near enough */
static void data_setup(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        uni_b_spike_places[i].phase = i * 0x4000;
        uni_b_spike_places[i].tilt_x = i * 0x100;
        uni_b_spike_places[i].tilt_z = i * 0x10;
    }
    uni_c_ball_object[0].model = &ball;
}

/* a uni of one kind at the origin on a floor far below its height, its four
 * children started */
static void start(int kind)
{
    world_setup();
    data_setup();
    released = NULL;
    held = second_picture = FALSE;
    camera.pos.z = 100.0F;
    work.ang.z = 5;
    kinds[kind](&self);
    task_step_children(&self);
    place(&work.pos, 0.0F, 0.0F, 0.0F);
    place(&record->home, 0.0F, 0.0F, 0.0F);
    place(&record->last_pos, 0.0F, 0.0F, 0.0F);
    draws = registers = 0;
}

static void step(void)
{
    draws = registers = sounds = flame_count = 0;
    self.step(&self);
}

/* the first child, whose phase is 0 */
#define CHILD (&tasks[0])
#define SPIKE (&works[0])
#define SPIKE_RECORD LOCKON_TARGET(&tasks[0])

static void step_child(void)
{
    draws = registers = flame_count = 0;
    CHILD->step(CHILD);
}

static const start_fn child_steps[3] = {uni_a_spike_step, uni_b_spike_step,
                                        uni_c_fireball_step};

TEST(a_uni_starts)
{
    int kind, i;
    static const Float heights[3] = {12.0F, 9.0F, 8.0F};
    static const start_fn steps[3] = {uni_a_step, uni_b_step, uni_c_step};

    for (kind = 0; kind < 3; kind++) {
        world_setup();
        data_setup();
        random_count = 1;
        randoms[0] = UNIT / 4;
        floor_y = 30.0F;
        place(&work.pos, 1.0F, 2.0F, 3.0F);
        work.ang.y = 0x1234;
        work.ang.z = 5;
        work.timer = 9;
        work.tick = 9;
        kinds[kind](&self);
        CHECK_INT(work.tick, 0);
        CHECK_INT(collision.kind, COLLISION_ENEMY);
        CHECK_INT(collision.count, 1);
        CHECK_INT(own_shapes[0].flags, uni_shape.flags);
        check_point(&work.pos, 1.0F, 30.0F + heights[kind], 3.0F);
        check_point(&record->home, 1.0F, 30.0F + heights[kind], 3.0F);
        CHECK_PTR(self.step, steps[kind]);
        CHECK_PTR(self.draw, kind == 2 ? uni_c_draw : uni_a_draw);
        CHECK_INT(work.flags, UNI_SOLID);
        CHECK_INT(TASK_TIMER(&work), 0);
        CHECK_FLOAT(record->sight_distance, kind == 2 ? 160000.0F : 90000.0F);
        CHECK_FLOAT(record->near_distance, kind == 2 ? 78400.0F : 40000.0F);
        CHECK_INT(record->sight_angle, 0x8000);
        CHECK_INT(record->turn_speed, kind == 2 ? 0x100 : 0x2b0);
        CHECK_INT(record->aim_y, 0x1234);
        CHECK_FLOAT(record->top, 5.0F);
        CHECK_FLOAT(record->radius, 5.0F);
        CHECK_FLOAT(record->bottom, -5.0F);
        CHECK_FLOAT(record->wall_bounce, 1.0F);
        CHECK_FLOAT(record->floor_bounce, 1.0F);
        CHECK_FLOAT(record->unk_c4, 1.0F);
        CHECK_FLOAT(record->shadow_size, 1.6F);
        CHECK_FLOAT(record->shadow_ratio, 1.0F);
        CHECK_FLOAT(record->motion.gravity, 0.1F);
        CHECK_NEAR(record->angles[UNI_PHASE], 0x4000, 1);
        CHECK((record->flags & (ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW)) ==
              (ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW));
        CHECK_INT(piece_found, 5);
        CHECK_INT(made, 4);
        for (i = 0; i < 4; i++) {
            CHECK_INT(works[i].submode, i);
            CHECK_INT(TASK_TIMER(&works[i]), 0);
        }
        self.destructor(&self);
        /* with no room it has none */
        world_setup();
        room = 0;
        kinds[kind](&self);
        CHECK(self.child == NULL);
    }
}

TEST(a_uni_c_without_ground)
{
    static const Float heights[2] = {NO_GROUND, NO_GROUND - 1.0F};
    int i;

    for (i = 0; i < 2; i++) {
        world_setup();
        data_setup();
        work.scl.z = heights[i];
        work.pos.y = 77.0F;
        uni_c_start(&self);
        CHECK_FLOAT(work.pos.y, i == 0 ? 77.0F : 8.0F);
    }
}

TEST(the_children_start)
{
    int kind, i;

    for (kind = 0; kind < 3; kind++) {
        world_setup();
        data_setup();
        work.ang.y = 0x1234;
        kinds[kind](&self);
        random_count = 2;
        randoms[0] = UNIT / 4;
        randoms[1] = UNIT / 2;
        random_next = 0;
        task_step_children(&self);
        for (i = 0; i < 4; i++) {
            struct lockon_target *has = LOCKON_TARGET(&tasks[i]);
            struct spike_place *from =
                kind == 0 ? &uni_a_spike_places[i] : &uni_b_spike_places[i];

            CHECK_PTR(tasks[i].step, child_steps[kind]);
            CHECK_INT(works[i].mode, SPIKE_ORBIT);
            CHECK_INT(works[i].tick, 0);
            CHECK_INT(works[i].collision->kind, COLLISION_OBJECT);
            CHECK_INT(works[i].collision->count, 1);
            CHECK_INT(works[i].flags, UNI_SOLID);
            CHECK_NEAR(works[i].ang.x, 0x4000, 1);
            CHECK_NEAR(works[i].ang.z, 0x8000, 1);
            CHECK_INT(has->aim_y, 0x1234);
            CHECK_INT(has->turn_speed, 0xe0);
            CHECK_FLOAT(ORBIT_RADIUS(has), kind == 2 ? 7.0F : 10.0F);
            CHECK_FLOAT(has->top, 3.0F);
            CHECK_FLOAT(has->bottom, -3.0F);
            CHECK_FLOAT(has->radius, kind == 0 ? 15.0F : 3.0F);
            CHECK_FLOAT(has->wall_bounce, kind == 1 ? 1.0F : 0.7F);
            CHECK_FLOAT(has->floor_bounce, kind == 0   ? 0.7F
                                           : kind == 1 ? 1.0F
                                                       : 0.9F);
            CHECK_FLOAT(has->unk_c4, kind == 1 ? 1.0F : 0.7F);
            CHECK_FLOAT(has->shadow_size, 1.6F);
            CHECK_FLOAT(has->shadow_ratio, 1.0F);
            CHECK((has->flags & (ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW)) ==
                  (ENEMY_KEEP_ON_LEDGE | ENEMY_SHADOW));
            CHECK_INT(has->angles[UNI_PHASE], from->phase);
            CHECK_INT(has->angles[UNI_TILT_X], from->tilt_x);
            CHECK_INT(has->angles[UNI_TILT_Z], from->tilt_z);
            tasks[i].destructor(&tasks[i]);
        }
    }
}

/* every orbit a child makes: about its body, turned by it, then tilted */
static void check_orbit(int kind, int mode)
{
    start(kind);
    SPIKE->mode = (Sint8)mode;
    place(&work.pos, 100.0F, 200.0F, 300.0F);
    ORBIT_RADIUS(SPIKE_RECORD) = 10.0F;
    work.ang.y = 0x4000;
    SPIKE_RECORD->angles[UNI_PHASE] = 0x2000;
    SPIKE_RECORD->angles[UNI_TILT_X] = 0;
    SPIKE_RECORD->angles[UNI_TILT_Z] = 0;
    step_child();
    check_point(&SPIKE->pos, 107.0711F, 200.0F, 292.9289F);
    work.ang.y = 0;
    ORBIT_RADIUS(SPIKE_RECORD) = 10.0F;
    SPIKE_RECORD->angles[UNI_PHASE] = 0x12000; /* only its low half counts */
    SPIKE_RECORD->angles[UNI_TILT_X] = 0;
    SPIKE_RECORD->angles[UNI_TILT_Z] = 0x4000;
    step_child();
    check_point(&SPIKE->pos, 100.0F, 207.0711F, 307.0711F);
    CHECK_INT(_stack_size_, DEPTH);
}

TEST(how_the_children_circle)
{
    check_orbit(0, SPIKE_ORBIT);
    check_orbit(1, SPIKE_ORBIT);
    check_orbit(1, SPIKE_FLY);
    check_orbit(2, FIREBALL_ORBIT);
    check_orbit(2, FIREBALL_SPREAD);
    check_orbit(2, FIREBALL_HOLD);
    check_orbit(2, FIREBALL_RETURN);
}

TEST(how_the_circles_tilt)
{
    static const int cases[7][2] = {
        {0, SPIKE_ORBIT},     {1, SPIKE_ORBIT},   {1, SPIKE_FLY},
        {2, FIREBALL_ORBIT},  {2, FIREBALL_HOLD}, {2, FIREBALL_RETURN},
        {2, FIREBALL_SPREAD},
    };
    int i;

    for (i = 0; i < 7; i++) {
        start(cases[i][0]);
        SPIKE->mode = (Sint8)cases[i][1];
        ORBIT_RADIUS(SPIKE_RECORD) = 10.0F;
        SPIKE_RECORD->angles[UNI_PHASE] = 0x4000; /* out along z */
        SPIKE_RECORD->angles[UNI_TILT_X] = i == 6 ? 0x4200 : 0x4000;
        SPIKE_RECORD->angles[UNI_TILT_Z] = 0;
        step_child();
        check_point(&SPIKE->pos, 0.0F, -10.0F, 0.0F);
    }
}

TEST(a_spike_of_a_orbits)
{
    int phase;

    start(0);
    step_child();
    CHECK_INT(SPIKE_RECORD->angles[UNI_PHASE], 0x400);
    CHECK_INT(draws, 1);
    CHECK_INT(registers, 1);
    CHECK_INT(TASK_TIMER(SPIKE), 1);
    check_point(&SPIKE_RECORD->last_pos, 10.0F, 0.0F, 0.0F);
    CHECK_INT(SPIKE->mode, SPIKE_ORBIT);
    /* thrown only at one place, while the uni throws */
    for (phase = 0xbfff; phase <= 0xc801; phase++) {
        SPIKE->mode = SPIKE_ORBIT;
        work.mode = UNI_A_THROW;
        SPIKE_RECORD->angles[UNI_PHASE] = phase;
        uni_a_spike_orbit(CHILD, SPIKE_RECORD);
        CHECK_INT(SPIKE->mode,
                  phase > 0xc000 && phase < 0xc800 ? SPIKE_FLY : SPIKE_ORBIT);
        work.mode = UNI_A_APPROACH;
        SPIKE->mode = SPIKE_ORBIT;
        SPIKE_RECORD->angles[UNI_PHASE] = phase;
        uni_a_spike_orbit(CHILD, SPIKE_RECORD);
        CHECK_INT(SPIKE->mode, SPIKE_ORBIT);
    }
}

TEST(a_spike_of_a_flies)
{
    start(0);
    work.mode = UNI_A_THROW;
    work.ang.y = 0x4000;
    SPIKE_RECORD->angles[UNI_PHASE] = 0xc400;
    TASK_TIMER(SPIKE) = 9;
    step_child();
    CHECK_INT(SPIKE->mode, SPIKE_FLY);
    CHECK_INT(TASK_TIMER(SPIKE), 1);
    check_point(&SPIKE_RECORD->motion.speed, 0.0F, -0.1F, -1.45F);
    place(&SPIKE->pos, 0.0F, 50.0F, 0.0F);
    SPIKE_RECORD->motion.accel.y = 0.2F;
    SPIKE_RECORD->motion.accel.x = 1.0F;
    step_child();
    CHECK_NEAR(SPIKE_RECORD->motion.speed.y, 0.0996F, 0.0001F);
    check_point(&SPIKE->pos, 0.0F, 50.0996F, -1.45F);
    CHECK_FLOAT(SPIKE_RECORD->motion.accel.x, 0.0F);
    CHECK_FLOAT(SPIKE_RECORD->motion.accel.y, 0.0F);
    CHECK_FLOAT(ORBIT_RADIUS(SPIKE_RECORD), 10.3F);
    CHECK_INT(SPIKE_RECORD->angles[UNI_PHASE], 0xc400 + 0x400 + 0x200);
    CHECK_INT(SPIKE->mode, SPIKE_FLY);
    CHECK_INT(registers, 1);
    /* the floor bursts it */
    sides[SIDE_BELOW].level = 60.0F;
    step_child();
    CHECK_INT(SPIKE->mode, SPIKE_BURST);
    CHECK_INT(explosions, 0);
    place(&SPIKE->pos, 1.0F, 2.0F, 3.0F);
    step_child();
    CHECK_INT(explosions, 1);
    check_point(&explosion_at, 1.0F, 4.0F, 3.0F);
    CHECK_FLOAT(explosion_scale, 1.0F);
    CHECK_INT(kills, 1);
    CHECK_INT(registers, 0);
    SPIKE->mode = SPIKE_IDLE; /* an idle one bursts too */
    step_child();
    CHECK_INT(explosions, 2);
}

/* a wall 2 ahead of the child along x */
static void wall_ahead(void)
{
    sides[SIDE_PLUS_X].found = TRUE;
    sides[SIDE_PLUS_X].level = SPIKE->pos.x + 2.0F;
    sides[SIDE_PLUS_X].normal.x = -1.0F;
}

TEST(a_wall_bursts_a_spike)
{
    start(0);
    SPIKE->mode = SPIKE_FLY;
    place(&SPIKE->pos, 0.0F, 50.0F, 0.0F);
    wall_ahead();
    step_child();
    CHECK_INT(SPIKE->mode, SPIKE_BURST);
    start(1);
    SPIKE->mode = SPIKE_FLY;
    place(&SPIKE->pos, 10.0F, 0.0F, 0.0F);
    wall_ahead();
    step_child();
    CHECK_INT(SPIKE->mode, SPIKE_BURST);
}

TEST(a_spike_of_b_spirals)
{
    start(1);
    step_child();
    CHECK_INT(SPIKE_RECORD->angles[UNI_PHASE], 0x200);
    CHECK_INT(SPIKE->mode, SPIKE_ORBIT);
    CHECK_INT(registers, 1);
    CHECK_INT(draws, 1);
    work.mode = UNI_B_APPROACH;
    work.ang.y = 0x4000;
    step_child();
    CHECK_INT(SPIKE->mode, SPIKE_FLY);
    CHECK_INT(TASK_TIMER(SPIKE), 1);
    check_point(&SPIKE_RECORD->motion.speed, 0.0F, 0.0F, -1.0F);
    SPIKE_RECORD->angles[UNI_PHASE] = 0;
    step_child();
    CHECK_INT(SPIKE_RECORD->turn_speed, 0xe4);
    CHECK_NEAR(ORBIT_SPREAD(SPIKE_RECORD), 0.003F, 0.00001F);
    CHECK_INT(SPIKE_RECORD->angles[UNI_PHASE], 0xe4);
    CHECK_NEAR(ORBIT_RADIUS(SPIKE_RECORD), 10.003F, 0.0001F);
    CHECK_INT(SPIKE->mode, SPIKE_FLY);
    CHECK_INT(TASK_TIMER(SPIKE), 2);
    SPIKE_RECORD->turn_speed = 0x400;
    ORBIT_SPREAD(SPIKE_RECORD) = 2.5F;
    step_child();
    CHECK_INT(SPIKE_RECORD->turn_speed, 0x400);
    CHECK_FLOAT(ORBIT_SPREAD(SPIKE_RECORD), 2.5F);
    /* it bursts on whatever it touches */
    SPIKE->collision->flags |= COLLISION_HIT;
    step_child();
    CHECK_INT(SPIKE->mode, SPIKE_BURST);
    CHECK_INT(registers, 1);
    step_child();
    CHECK_INT(explosions, 1);
    CHECK_INT(kills, 1);
    CHECK_INT(registers, 0);
    start(1);
    SPIKE->mode = SPIKE_FLY;
    sides[SIDE_BELOW].level = 60.0F;
    step_child();
    CHECK_INT(SPIKE->mode, SPIKE_BURST);
}

TEST(a_spike_bursts_with_its_body)
{
    int mode;

    for (mode = SPIKE_ORBIT; mode <= SPIKE_IDLE; mode++) {
        start(1);
        work.mode = UNI_HIT;
        SPIKE->mode = (Sint8)mode;
        SPIKE->timer = 9;
        step_child();
        CHECK_INT(SPIKE->mode, SPIKE_BURST);
        CHECK_INT(TASK_TIMER(SPIKE), 1);
        SPIKE->mode = (Sint8)mode;
        work.mode = UNI_WAIT;
        step_child();
        CHECK_INT(SPIKE->mode, mode);
    }
    start(0);
    work.mode = UNI_HIT;
    step_child();
    CHECK_INT(SPIKE->mode, SPIKE_BURST);
}

TEST(a_fireball_orbits)
{
    start(2);
    SPIKE_RECORD->angles[UNI_TILT_X] = 0;
    work.flags |= UNI_SEES;
    TASK_TIMER(SPIKE) = 60; /* its last step to wait */
    step_child();
    CHECK_INT(SPIKE_RECORD->angles[UNI_PHASE], 0x360);
    CHECK_INT(SPIKE_RECORD->angles[UNI_TILT_X], 0x1a0);
    CHECK_INT(SPIKE->mode, FIREBALL_ORBIT);
    CHECK_INT(registers, 1);
    work.flags &= ~UNI_SEES;
    step_child();
    CHECK_INT(SPIKE->mode, FIREBALL_ORBIT);
    work.flags |= UNI_SEES;
    work.ang.y = 0x4000;
    TASK_TIMER(SPIKE) = 61;
    step_child();
    CHECK_INT(SPIKE->mode, FIREBALL_SPREAD);
    CHECK_INT(TASK_TIMER(SPIKE), 1);
    CHECK_INT(SPIKE_RECORD->turn_speed, 0x360);
    check_point(&SPIKE_RECORD->motion.speed, 0.0F, 0.0F, -1.0F);
}

TEST(a_fireball_spreads_and_returns)
{
    int i;

    start(2);
    SPIKE->mode = FIREBALL_SPREAD;
    SPIKE_RECORD->turn_speed = 0x360;
    SPIKE_RECORD->angles[UNI_TILT_X] = 0x300;
    step_child();
    CHECK_INT(SPIKE_RECORD->angles[UNI_TILT_X], 0x100);
    CHECK_INT(SPIKE_RECORD->turn_speed, 0x362);
    CHECK_INT(SPIKE_RECORD->angles[UNI_PHASE], 0x362);
    CHECK_NEAR(ORBIT_SPREAD(SPIKE_RECORD), 0.015F, 0.0001F);
    CHECK_NEAR(ORBIT_RADIUS(SPIKE_RECORD), 7.015F, 0.0001F);
    ORBIT_SPREAD(SPIKE_RECORD) = 2.5F;
    SPIKE_RECORD->turn_speed = 0x500;
    ORBIT_RADIUS(SPIKE_RECORD) = 47.5F;
    step_child();
    CHECK_INT(SPIKE_RECORD->angles[UNI_TILT_X], 0);
    CHECK_FLOAT(ORBIT_SPREAD(SPIKE_RECORD), 2.5F);
    CHECK_INT(SPIKE_RECORD->turn_speed, 0x500);
    CHECK_FLOAT(ORBIT_RADIUS(SPIKE_RECORD), 50.0F);
    CHECK_INT(SPIKE->mode, FIREBALL_SPREAD);
    step_child();
    CHECK_INT(SPIKE->mode, FIREBALL_HOLD);
    CHECK_INT(TASK_TIMER(SPIKE), 1);
    SPIKE_RECORD->angles[UNI_PHASE] = 0;
    for (i = 0; SPIKE->mode == FIREBALL_HOLD; i++) {
        CHECK(i < 99);
        CHECK_INT(SPIKE_RECORD->angles[UNI_PHASE], i * 0x500);
        CHECK_FLOAT(ORBIT_RADIUS(SPIKE_RECORD), 52.5F);
        step_child();
    }
    CHECK_INT(i, 61);
    CHECK_INT(SPIKE->mode, FIREBALL_RETURN);
    CHECK_FLOAT(ORBIT_SPREAD(SPIKE_RECORD), 0.0F);
    SPIKE_RECORD->angles[UNI_PHASE] = 0;
    step_child();
    CHECK_INT(SPIKE_RECORD->turn_speed, 0x4fc);
    CHECK_INT(SPIKE_RECORD->angles[UNI_PHASE], 0x4fc);
    CHECK_NEAR(ORBIT_SPREAD(SPIKE_RECORD), -0.002F, 0.00001F);
    CHECK_NEAR(ORBIT_RADIUS(SPIKE_RECORD), 52.498F, 0.0001F);
    ORBIT_SPREAD(SPIKE_RECORD) = -2.0F;
    SPIKE_RECORD->turn_speed = 0x360;
    ORBIT_RADIUS(SPIKE_RECORD) = 9.0F;
    work.mode = 7;
    step_child();
    CHECK_FLOAT(ORBIT_SPREAD(SPIKE_RECORD), -2.0F);
    CHECK_INT(SPIKE_RECORD->turn_speed, 0x360);
    CHECK_FLOAT(ORBIT_RADIUS(SPIKE_RECORD), 7.0F);
    CHECK_INT(SPIKE->mode, FIREBALL_RETURN);
    step_child();
    CHECK_INT(SPIKE->mode, FIREBALL_ORBIT);
    CHECK_FLOAT(ORBIT_SPREAD(SPIKE_RECORD), 0.0F);
#ifdef SA_US
    CHECK_INT(work.mode, UNI_WAIT);
#else
    CHECK_INT(work.mode, 7);
#endif
    SPIKE->mode = FIREBALL_RETURN;
    SPIKE_RECORD->turn_speed = 0x361;
    step_child();
    CHECK_INT(SPIKE_RECORD->turn_speed, 0x35d);
}

TEST(a_fireball_falls)
{
    int mode;

    for (mode = FIREBALL_ORBIT; mode <= FIREBALL_RETURN; mode++) {
        start(2);
        work.mode = UNI_HIT;
        work.ang.y = 0x6000;
        SPIKE->mode = (Sint8)mode;
        SPIKE_RECORD->angles[UNI_PHASE] =
            mode == FIREBALL_ORBIT ? 0x2000 - 0x360 : 0x2000;
        SPIKE_RECORD->turn_speed = mode == FIREBALL_SPREAD ? -2 : 0;
        ORBIT_RADIUS(SPIKE_RECORD) = 20.0F;
        TASK_TIMER(SPIKE) = 9;
        step_child();
        CHECK_INT(SPIKE->mode, FIREBALL_FALL);
        CHECK_INT(TASK_TIMER(SPIKE), 1);
        check_point(&SPIKE_RECORD->motion.speed, 1.0F, 0.0F, 0.0F);
        CHECK_NEAR(SPIKE_RECORD->motion.speed.z, 0.0F, 3.0e-5F);
    }
    place(&SPIKE->pos, 0.0F, 50.0F, 0.0F);
    place(&SPIKE_RECORD->motion.speed, 1.0F, 1.0F, 2.0F);
    place(&SPIKE_RECORD->motion.accel, 0.5F, 0.5F, 0.5F);
    step_child();
    CHECK_NEAR(SPIKE_RECORD->motion.speed.x, 1.488F, 0.0001F);
    CHECK_NEAR(SPIKE_RECORD->motion.speed.y, 1.2F, 0.0001F);
    CHECK_NEAR(SPIKE_RECORD->motion.speed.z, 2.476F, 0.0001F);
    check_point(&SPIKE->pos, 1.488F, 51.2F, 2.476F);
    check_point(&SPIKE_RECORD->motion.accel, 0.0F, 0.0F, 0.0F);
    CHECK_INT(SPIKE->mode, FIREBALL_FALL);
    sides[SIDE_BELOW].level = 60.0F;
    step_child();
    CHECK_INT(SPIKE->mode, FIREBALL_BURST);
    CHECK_INT(registers, 1);
    step_child();
    CHECK_INT(explosions, 1);
    CHECK_INT(kills, 1);
    CHECK_INT(registers, 0);
}

TEST(the_children_in_the_editor)
{
    int kind;

    for (kind = 0; kind < 3; kind++) {
        start(kind);
        edit_mode = 1;
        step_child();
        CHECK_INT(draws, 0);
        CHECK_INT(registers, 0);
        CHECK_INT(TASK_TIMER(SPIKE), 0);
    }
}

/* one draw of the child, a quarter turn about x or z */
static void check_child(int kind, int drawn_count)
{
    Float size = kind == 2 ? 0.6F : 1.0F;

    CHECK_INT(draws, drawn_count);
    if (kind == 2) {
        CHECK_PTR(drawn[0].what, &ball);
        CHECK_PTR(drawn[0].texlist, &uni_c_unibody_texlist);
    } else {
        CHECK_PTR(drawn[0].what, &togeball_object);
        CHECK_PTR(drawn[0].texlist, &togeball_togeball_texlist);
    }
    check_point(&drawn[0].at, 100.0F, 200.0F, 300.0F);
    if (SPIKE->ang.x == 0x4000) {
        check_point(&drawn[0].y, 0.0F, 0.0F, size);
    } else {
        check_point(&drawn[0].x, 0.0F, size, 0.0F);
    }
    CHECK_FLOAT(drawn[0].material[0], 0.0F);
    CHECK_INT(_stack_size_, DEPTH);
}

static void draw_step(int kind)
{
    draws = 0;
    material[0] = 9.0F;
    if (kind == 0) {
        uni_a_spike_draw_spinning(SPIKE, SPIKE_RECORD);
    } else if (kind == 1) {
        uni_b_spike_draw_spinning(SPIKE, SPIKE_RECORD);
    } else {
        uni_c_fireball_draw_burning(SPIKE, SPIKE_RECORD);
    }
}

TEST(how_the_children_draw)
{
    int kind;

    for (kind = 0; kind < 3; kind++) {
        start(kind);
        place(&SPIKE->pos, 100.0F, 200.0F, 300.0F);
        SPIKE->ang.x = 0x4000 - 0x200;
        SPIKE->ang.z = -0x300;
        draw_step(kind);
        check_child(kind, 1);
        CHECK_INT(SPIKE->ang.x, 0x4000);
        CHECK_INT(SPIKE->ang.z, 0);
        CHECK_FLOAT(view_radius, 20.0F);
        draws = 0;
        material[0] = 9.0F;
        CHILD->draw(CHILD); /* the same again, with no spin */
        check_child(kind, 1);
        SPIKE->ang.x = -0x200;
        SPIKE->ang.z = 0x4000 - 0x300;
        draw_step(kind);
        check_child(kind, 1);
        /* the second picture's is half a spin on */
        second_picture = TRUE;
        SPIKE->ang.x = -0x100;
        SPIKE->ang.z = 0x4000 - 0x180;
        draws = 0;
        CHILD->draw(CHILD);
        check_child(kind, 1);
        CHECK_INT(SPIKE->ang.x, 0);
        CHECK_INT(SPIKE->ang.z, 0x4000);
        in_view = FALSE;
        draw_step(kind);
        CHECK_INT(draws, 0);
        CHECK_INT(SPIKE->ang.x, 0);
        CHECK_INT(flame_count, kind == 2 ? 0 : flame_count);
    }
}

TEST(a_fireballs_flames)
{
    start(2);
    place(&SPIKE->pos, 0.0F, 0.0F, 50.0F);
    ORBIT_RADIUS(SPIKE_RECORD) = 19.9F;
    draw_step(2);
    draw_step(2);
    CHECK_INT(flame_count, 0);
    draw_step(2);
    CHECK_INT(flame_count, 1);
    CHECK_INT(SPIKE->tick, 0);
    check_point(&flames[0].pos, 0.0F, 0.0F, 54.0F);
    check_point(&flames[0].speed, 0.0F, 0.1F, 0.0F);
    CHECK_FLOAT(flames[0].scale, 0.9F);
    ORBIT_RADIUS(SPIKE_RECORD) = 20.0F;
    place(&camera.pos, -30.0F, 40.0F, 50.0F);
    SPIKE->tick = 1;
    draw_step(2);
    CHECK_INT(flame_count, 2);
    CHECK_INT(SPIKE->tick, 0);
    check_point(&flames[1].pos, -2.4F, 3.2F, 50.0F);
    check_point(&flames[1].speed, 0.0F, 0.1F, 0.0F);
    CHECK_FLOAT(flames[1].scale, 1.0F);
    place(&SPIKE->pos, 10.0F, 20.0F, 50.0F);
    place(&camera.pos, -20.0F, 60.0F, 50.0F);
    draw_step(2);
    check_point(&flames[2].pos, 7.6F, 23.2F, 50.0F);
}

#ifdef SA_US
/* the US release draws the shadows in the draws, while the game is paused */
TEST(the_shadows_draw)
{
    int kind;

    for (kind = 0; kind < 3; kind++) {
        struct surface *under;

        start(kind);
        held = TRUE;
        place(&SPIKE->pos, 100.0F, 200.0F, 300.0F);
        SPIKE->ang.x = SPIKE->ang.z = 0;
        SPIKE->ang.y = 0x4000;
        under = &SPIKE_RECORD->ground.sides[SIDE_BELOW];
        SPIKE_RECORD->ground.pos.y = 113.0F;
        SPIKE_RECORD->shadow_ratio = 2.0F;
        under->level = 10.0F; /* 100 below its bottom, for a quarter */
        draws = 0;
        CHILD->draw(CHILD);
        CHECK_INT(draws, 2);
        CHECK_PTR(drawn[1].what, shadow_object);
        check_point(&drawn[1].at, 100.0F, 10.2F, 300.0F);
        check_point(&drawn[1].x, 0.0F, 0.0F, -0.4F);
        check_point(&drawn[1].y, 0.0F, 0.4F, 0.0F);
        check_point(&drawn[1].z, 3.2F, 0.0F, 0.0F);
        CHECK_FLOAT(drawn[1].material[0], -0.05F);
        CHECK_FLOAT(material[0], 0.0F);
        CHECK_INT(_stack_size_, DEPTH);
        SPIKE->ang.y = 0;
        under->ang_x = 0x4000;
        draws = 0;
        CHILD->draw(CHILD);
        check_point(&drawn[1].y, 0.0F, 0.0F, 0.4F);
        under->ang_x = 0;
        under->ang_z = 0x4000;
        draws = 0;
        CHILD->draw(CHILD);
        check_point(&drawn[1].x, 0.0F, 0.4F, 0.0F);
        SPIKE_RECORD->flags &= ~ENEMY_SHADOW;
        draws = 0;
        CHILD->draw(CHILD);
        CHECK_INT(draws, 1);
        /* and the uni's own */
        record->ground.sides[SIDE_BELOW].level = -5.0F;
        draws = 0;
        self.draw(&self);
        CHECK_INT(draws, 2);
        held = FALSE;
        draws = 0;
        self.draw(&self);
        CHECK_INT(draws, 1);
    }
}
#endif

TEST(how_a_uni_draws)
{
    int kind;

    for (kind = 0; kind < 3; kind++) {
        start(kind);
        place(&work.pos, 100.0F, 200.0F, 300.0F);
        work.ang.y = 0x4000;
        record->angles[UNI_PHASE] = 0x4000;
        material[0] = 9.0F;
        draws = 0;
        self.draw(&self);
        CHECK_INT(draws, 1);
        CHECK_PTR(drawn[0].what, kind == 2 ? &uni_c_object : &uni_a_object);
        CHECK_PTR(drawn[0].texlist,
                  kind == 2 ? &uni_c_unibody_texlist : &uni_a_unibody_texlist);
        CHECK_FLOAT(drawn[0].material[0], 0.0F);
        CHECK_FLOAT(view_radius, 20.0F);
        check_point(&drawn[0].at, 100.0F, 200.4F, 300.0F);
        check_point(&drawn[0].x, 0.0F, 0.0F, 1.0F);
        CHECK_INT(_stack_size_, DEPTH);
        frame_redrawing = TRUE;
        record->angles[UNI_PHASE] = 0x4300;
        draws = 0;
        self.draw(&self);
        frame_redrawing = FALSE;
        CHECK_NEAR(drawn[0].at.y, 200.4F, 0.0001F);
        /* level, at the turn's start */
        work.pos.y = 0.0F;
        record->angles[UNI_PHASE] = 0;
        draws = 0;
        self.draw(&self);
        frame_redrawing = TRUE;
        record->angles[UNI_PHASE] = 0x300;
        self.draw(&self);
        frame_redrawing = FALSE;
        CHECK_NEAR(drawn[0].at.y, 0.0F, 1.0e-5F);
        CHECK_NEAR(drawn[1].at.y, 0.0F, 1.0e-5F);
        draws = 1;
        in_view = FALSE;
        self.draw(&self);
        CHECK_INT(draws, 1);
    }
}

TEST(a_uni_waits)
{
    int kind;

    for (kind = 0; kind < 2; kind++) {
        start(kind);
        record->motion.speed.x = 1.0F;
        record->angles[UNI_PHASE] = 0;
        step();
        CHECK_INT(work.mode, UNI_WAIT);
        check_point(&work.pos, 0.97F, 0.0F, 0.0F);
        CHECK_INT(draws, 5);
        CHECK_INT(registers, 5);
        CHECK_INT(record->angles[UNI_PHASE], 0x300);
        CHECK_INT(TASK_TIMER(&work), 1);
        CHECK_INT(piece_found, 5);
        CHECK_FLOAT(leave_range, 490000.0F);
        check_point(&record->last_pos, 0.97F, 0.0F, 0.0F);
        place(&players[0].pos, 0.0F, 0.0F, -299.0F);
        step();
        CHECK_INT(work.mode, kind == 0 ? UNI_A_APPROACH : UNI_B_APPROACH);
        CHECK_INT(TASK_TIMER(&work), 1);
        work.flags &= ~UNI_SOLID;
        step();
        CHECK_INT(registers, 4);
        leaving = TRUE;
        step();
        CHECK_INT(draws, 0);
        CHECK_INT(registers, 0);
    }
}

TEST(a_uni_a_approaches_and_throws)
{
    start(0);
    place(&players[0].pos, 0.0F, 0.0F, -100.0F);
    work.mode = UNI_A_APPROACH;
    work.pos.y = 8.0F;
    record->last_pos.y = 8.0F;
    TASK_TIMER(&work) = 9;
    step();
    CHECK_INT(work.mode, UNI_A_APPROACH);
    CHECK_INT(work.ang.y, 0x2b0);
    CHECK_INT(work.flags, UNI_SOLID | UNI_SEES);
    CHECK_NEAR(record->motion.speed.x, 0.02F * njCos(0x2b0), 0.0001F);
    CHECK_NEAR(record->motion.speed.z, -0.02F * njSin(0x2b0), 0.0001F);
    CHECK_NEAR(work.pos.y, 8.1F, 0.0001F);
    CHECK_INT(draws, 5);
    work.ang.y = 0x4000 - 0xf0;
    TASK_TIMER(&work) = 9;
    step();
    CHECK_INT(work.mode, UNI_A_THROW);
    CHECK_INT(TASK_TIMER(&work), 1);
    place(&record->motion.speed, 0.0F, 0.0F, 0.0F);
    work.ang.y = 0;
    step();
    CHECK_INT(work.mode, UNI_A_THROW);
    CHECK_INT(work.ang.y, 0x2b0);
    CHECK_NEAR(record->motion.speed.x, 0.02F * njCos(0x2b0), 0.0001F);
    CHECK_NEAR(record->motion.speed.z, -0.02F * njSin(0x2b0), 0.0001F);
    CHECK_INT(draws, 6); /* the thrown spike's shadow with them */
}

TEST(a_uni_b_approaches)
{
    start(1);
    place(&players[0].pos, 0.0F, 0.0F, -100.0F);
    work.mode = UNI_B_APPROACH;
    step();
    CHECK_INT(work.ang.y, 0x2b0);
    CHECK_INT(work.flags, UNI_SOLID | UNI_SEES);
    CHECK_NEAR(record->motion.speed.x, 0.02F * njCos(0x2b0), 0.0001F);
    CHECK_NEAR(record->motion.speed.z, -0.02F * njSin(0x2b0), 0.0001F);
    CHECK_NEAR(work.pos.y, 0.1F, 0.0001F);
    CHECK_INT(draws, 5);
    CHECK_INT(work.mode, UNI_B_APPROACH);
}

TEST(a_uni_c_swims)
{
    start(2);
    place(&players[0].pos, 0.0F, 0.0F, -100.0F);
    record->angles[UNI_PHASE] = 0;
    work.ang.z = 77; /* which the editor's cursor may write */
    step();
    CHECK_INT(work.ang.z, 5);
    CHECK_INT(work.ang.y, 0x100);
    CHECK_INT(work.flags, UNI_SOLID | UNI_SEES);
    CHECK_NEAR(record->motion.speed.x, 0.008F * njCos(0x100), 0.0001F);
    CHECK_NEAR(record->motion.speed.z, -0.008F * njSin(0x100), 0.00001F);
    CHECK_NEAR(work.pos.y, 0.1F, 0.0001F);
    CHECK_INT(record->angles[UNI_PHASE], 0x300);
    CHECK_INT(draws, 5);
    CHECK_INT(registers, 5);
    CHECK_INT(TASK_TIMER(&work), 1);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound_last, SE_BURNING);
    CHECK_INT(sound_id, (int)(size_t)(void *)&work);
    check_point(&sound_at, work.pos.x, work.pos.y, work.pos.z);
    work.flags &= ~UNI_SOLID;
    step();
    CHECK_INT(registers, 4);
    leaving = TRUE;
    step();
    CHECK_INT(draws, 0);
}

TEST(how_a_uni_moves)
{
    start(0);
    place(&record->motion.speed, 1.0F, 2.0F, 3.0F);
    place(&record->motion.accel, 0.1F, 0.2F, 0.3F);
    uni_move(&work, record);
    check_point(&record->motion.speed, 1.07F, 2.14F, 3.21F);
    check_point(&work.pos, 1.07F, 2.14F, 3.21F);
    check_point(&record->motion.accel, 0.0F, 0.0F, 0.0F);
}

TEST(how_a_uni_turns)
{
    start(0);
    work.scl.x = 10.0F;
    work.pos.x = 60.0F;
    uni_mark_far(&work, record);
    CHECK_INT(work.flags & UNI_FAR, 0);
    work.pos.x = 60.1F;
    uni_mark_far(&work, record);
    CHECK_INT(work.flags & UNI_FAR, UNI_FAR);
    work.flags |= UNI_SEES;
    CHECK_INT(uni_turn(&work, record), FALSE);
    CHECK_INT((Sint16)work.ang.y, -0x2b0); /* home, not after the player */
    work.pos.x = 0.0F;
    uni_mark_far(&work, record);
    CHECK_INT(work.flags & UNI_FAR, 0);
    work.ang.y = 0;
    place(&players[0].pos, 100.0F, 0.0F, 0.0F);
    CHECK_INT(uni_turn(&work, record), TRUE);
    work.ang.y = 0x100;
    CHECK_INT(uni_turn(&work, record), FALSE);
    work.ang.y = 0;
    work.flags &= ~UNI_SEES;
    CHECK_INT(uni_turn(&work, record), FALSE);
    work.flags |= UNI_SEES;
    players[0].pos.x = 301.0F;
    uni_mark_sight(&work, record);
    CHECK_INT(work.flags & UNI_SEES, 0);
}

TEST(how_a_uni_hovers)
{
    start(0);
    work.pos.y = 8.1F;
    uni_hover(&work, record);
    CHECK_NEAR(work.pos.y, 8.0F, 0.0001F);
    work.pos.y = 8.0F;
    uni_hover(&work, record);
    CHECK_NEAR(work.pos.y, 8.1F, 0.0001F);
    record->last_pos.y = 50.0F;
    uni_hover(&work, record);
    CHECK_NEAR(work.pos.y, 8.0F, 0.0001F);
    work.pos.y = 8.1F;
    /* a drop of more than 50 sends it back */
    place(&record->last_pos, 1.0F, 51.0F, 3.0F);
    uni_hover(&work, record);
    check_point(&work.pos, 1.0F, 51.0F, 3.0F);
    record->last_pos.y = 49.0F;
    uni_hover(&work, record);
    CHECK_NEAR(work.pos.y, 50.9F, 0.0001F);
    work.scl.z = NO_GROUND;
    uni_hover(&work, record);
    CHECK_NEAR(work.pos.y, 50.9F, 0.0001F);
}

/* one step to take the hit, in which its children start to burst, and one
 * to burst and go, in which they don't run again */
static void check_hit(int kind, int mode)
{
    start(kind);
    work.mode = (Sint8)mode;
    collision.flags |= COLLISION_HIT;
    hit_by(COLLISION_PLAYER);
    self.work->collision->owner = &self;
    step();
    CHECK_INT(work.mode, UNI_HIT);
    CHECK_INT(work.vars.b[1], 0);
    CHECK_INT(work.vars.b[2], 1);
    CHECK_FLOAT(work.scl.z, 0.35F);
    CHECK_INT(SPIKE->mode, kind == 2 ? FIREBALL_FALL : SPIKE_BURST);
#ifdef SA_US
    CHECK(self.draw == NULL);
#else
    CHECK(self.draw != NULL);
#endif
    CHECK_INT(explosions, 0);
    place(&work.pos, 1.0F, 2.0F, 3.0F);
    step();
    CHECK_INT(explosions, 1);
    check_point(&explosion_at, 1.0F, 7.0F, 3.0F);
    CHECK_FLOAT(explosion_scale, 1.4F);
    CHECK_INT(animals, 1);
    CHECK_INT(animal_kind, 0);
    check_point(&animal_at, 1.0F, 17.0F, 3.0F);
    CHECK_INT(made, 4 + DEBRIS_COUNT);
    CHECK_INT(piece_taken & 0xff, 5);
    CHECK_INT(kills, 1);
    CHECK_PTR(self.step, task_destroy_children);
    CHECK_PTR(released, &self);
    CHECK_INT(registers, 0);
}

TEST(a_uni_is_hit)
{
    check_hit(0, UNI_WAIT);
    check_hit(0, UNI_A_APPROACH);
    check_hit(0, UNI_A_THROW);
    check_hit(1, UNI_WAIT);
    check_hit(1, UNI_B_APPROACH);
    check_hit(2, UNI_WAIT);
}

TEST(a_uni_not_hit)
{
    start(0);
    hit_by(COLLISION_PLAYER);
    work.flags &= ~COLLISION_DAMAGED;
    collision.flags |= COLLISION_HIT;
    uni_take_hit(&work, record);
    CHECK_INT(work.mode, UNI_WAIT);
#ifndef SA_US
    work.flags |= COLLISION_DAMAGED;
    collision.flags &= ~COLLISION_HIT;
    uni_take_hit(&work, record);
    CHECK_INT(work.mode, UNI_WAIT);
#endif
}

TEST(a_uni_in_the_editor)
{
    static const char *const notes[2][6] = {
        {"->             ", "-> ROT Y       ", "-> EMERALD     ",
         "-> MOVE RANGE", "->             ", "->             "},
        {"->             ", "-> ROT Y       ", "-> EMERALD     ",
         "-> MOVE RANGE", "->             ", "->1000<sclz NOCOLLI"}};
    int kind, i;

    for (kind = 0; kind < 3; kind++) {
        start(kind);
        edit_mode = 1;
        place(&work.pos, 100.0F, 200.0F, 300.0F);
        work.scl.x = 10.0F;
        work.ang.y = 0x4000;
        step();
        CHECK_INT(line_count, 32);
        for (i = 0; i < 32; i++) {
            check_point(&lines[i].from, 100.0F + (60.0F * njCos(i * 0x800)),
                        200.0F, 300.0F - (60.0F * njSin(i * 0x800)));
            check_point(&lines[i].to, 100.0F + (60.0F * njCos((i + 1) * 0x800)),
                        200.0F, 300.0F - (60.0F * njSin((i + 1) * 0x800)));
        }
        CHECK_INT(draws, 1);
        CHECK_INT(registers, 0);
        CHECK_PTR(drawn[0].what, kind == 2 ? &uni_c_object : &uni_a_object);
        CHECK_PTR(drawn[0].texlist,
                  kind == 2 ? &uni_c_unibody_texlist : &uni_a_unibody_texlist);
        check_point(&drawn[0].at, 100.0F, 200.0F, 300.0F);
        check_point(&drawn[0].x, 0.0F, 0.0F, 1.0F);
        CHECK_INT(prints, 0);
        placing = TRUE;
        work.tick = 50;
        step();
        CHECK_INT(prints, kind == 2 ? 7 : 6);
        check_notes(prints - 6, notes[kind == 2]);
        CHECK_INT(work.tick, 51);
        step();
        CHECK_INT(work.tick, 0);
        CHECK_INT(_stack_size_, DEPTH);
    }
    for (i = 25; i < 27; i++) { /* E UNI C's name blinks */
        prints = 0;
        work.tick = (Uint8)i;
        step();
        check_print(0, 8, 8, i == 25 ? "<             >" : "< BURNING UNI >");
    }
}

TEST(how_a_spike_drifts)
{
    start(0);
    place(&SPIKE->pos, 1.0F, 2.0F, 3.0F);
    place(&SPIKE_RECORD->motion.speed, 0.5F, 0.25F, 0.75F);
    uni_spike_drift(SPIKE, SPIKE_RECORD);
    check_point(&SPIKE->pos, 1.5F, 2.2496F, 3.75F);
}
