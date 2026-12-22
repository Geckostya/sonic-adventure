/* src/player/lockon.c: the cubes and the number round what E-102 aims at */
#include <stdlib.h>

#include "check.h"
#include "fakes/xmtrx.h"

#include "player/lockon.c"

static NJS_MATRIX stack[8];
static struct task task, child, target, shot;
static struct task_work work, child_work, target_work, shot_work, camera;
static struct lockon_extra extra;
static struct lockon_target record;
static struct collision_work collision;
static struct collision_shape shape;
static struct e102 own;
static NJS_COLOR inner_colors[CUBE_POINTS], outer_colors[CUBE_POINTS];
static int kills, children, child_steps, sounds, releases;
static Bool no_child;
static struct task *released;

void task_kill(struct task *of)
{
    CHECK_PTR(of, &task);
    kills++;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *of),
                               struct task *parent)
{
    CHECK_INT(flags, TASK_WORK);
    CHECK_PTR(parent, &task);
    children++;
    child.work = &child_work;
    child.step = step;
    return no_child ? NULL : &child;
}

void task_step_children(struct task *of)
{
    child_steps++;
}

void *heap_calloc(int count, int size)
{
    CHECK_INT(count * size, sizeof(struct lockon_target));
    return &record;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(se, SE_LOCKON);
    CHECK_FLOAT(x, work.pos.x);
    CHECK_FLOAT(y, work.pos.y);
    CHECK_FLOAT(z, work.pos.z);
    sounds++;
    return 0;
}

void collision_get_shape_center(struct task_work *of,
                                struct collision_shape *of_shape,
                                NJS_POINT3 *pos)
{
    CHECK_PTR(of, &target_work);
    CHECK_PTR(of_shape, &shape);
    *pos = of->pos;
    pos->y += 1.0F;
}

void e102_release_shot(struct task *of, NJS_VECTOR *speed)
{
    CHECK_PTR(speed, NULL);
    released = of;
    releases++;
}

/* the strips drawn, by where their x and y axes went */
static struct {
    struct lockon_strip *strip;
    NJS_POINT3 at;
    NJS_VECTOR x, y;
} strips[4];
static int strip_count;

void e102_draw_strip(struct lockon_strip *strip, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F}, y = {0.0F, 1.0F, 0.0F};

    CHECK_INT(attr, NJD_TRANSPARENT);
    strips[strip_count].strip = strip;
    njCalcPoint(NULL, &zero, &strips[strip_count].at);
    njCalcVector(NULL, &x, &strips[strip_count].x);
    njCalcVector(NULL, &y, &strips[strip_count++].y);
}

static struct {
    int number;
    NJS_POINT3 at;
} sprites[4];
static int sprite_count;

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(sp, &lockon_sprite);
    CHECK_INT(attr, NJD_SPRITE_COLOR | NJD_SPRITE_ALPHA);
    sprites[sprite_count].number = n;
    njCalcPoint(NULL, &zero, &sprites[sprite_count++].at);
}

static void setup(void)
{
    njInitMatrix(stack, 8, 0);
    task.work = &work;
    task.extra = (void *)&extra;
    task.step = lockon_step;
    target.work = &target_work;
    target.motion = (struct task_motion *)&record;
    target_work.collision = &collision;
    target_work.pos.x = 10.0F;
    target_work.pos.y = 20.0F;
    target_work.pos.z = 30.0F;
    collision.shapes = &shape;
    shape.radius = 4.0F;
    extra.target = &target;
    extra.number = 7;
    extra.e102 = &own;
    own.aim_time = 180;
    own.inner.lines.col = inner_colors;
    own.outer.lines.col = outer_colors;
    e102_current = &own;
    e102_in_play = TRUE;
    camera_work = &camera;
    frame_step = 0;
}

static void step(int times)
{
    while (times-- > 0) {
        own.lockon_count = 0;
        strip_count = sprite_count = 0;
        lockon_step(&task);
    }
}

TEST(a_lockon_takes_its_target_on_its_first_step)
{
    setup();
    step(1);
    CHECK_INT(kills, 0);
    CHECK_INT(work.mode, LOCKON_GROW);
    CHECK_PTR(record.lockon, &task);
    CHECK_FLOAT(extra.radius, 4.0F);
    CHECK_INT(sounds, 1);
    CHECK_INT(children, 1);
    CHECK(child.step == lockon_number_step);
    CHECK_INT(NUMBER(&child_work)->number[0], 7);
    CHECK_PTR(NUMBER(&child_work)->pos, &work.pos);
    CHECK_INT(child_steps, 1);
    CHECK(task.draw == lockon_draw);
    CHECK_PTR(own.lockons[0], &task);
    CHECK_INT(own.lockon_count, 1);
    CHECK_FLOAT(work.pos.x, 10.0F);
    CHECK_FLOAT(work.pos.y, 21.0F);
    CHECK_FLOAT(work.pos.z, 30.0F);
}

TEST(a_target_with_no_record_is_given_one)
{
    setup();
    target.motion = NULL;
    step(1);
    CHECK_PTR(target.motion, &record);
    CHECK_PTR(record.lockon, &task);
}

TEST(a_target_with_no_collision_has_a_radius_of_10_and_no_number)
{
    setup();
    target_work.collision = NULL;
    work.pos.x = 5.0F;
    step(1);
    CHECK_FLOAT(extra.radius, 10.0F);
    CHECK_INT(children, 0);
    CHECK_FLOAT(work.pos.x, 5.0F);
}

TEST(a_shape_can_refuse_the_number)
{
    setup();
    shape.flags = LOCKON_NO_NUMBER;
    step(1);
    CHECK_INT(children, 0);
    CHECK_FLOAT(extra.radius, 4.0F);
}

TEST(a_lockon_does_without_a_number_or_a_sound)
{
    setup();
    no_child = TRUE;
    e102_in_play = FALSE;
    step(1);
    CHECK_INT(sounds, 0);
    CHECK_INT(work.mode, LOCKON_GROW);
}

TEST(a_lockon_ends_with_its_target)
{
    setup();
    extra.target = NULL;
    step(1);
    CHECK_INT(kills, 1);
    extra.target = &target;
    target.work = NULL;
    step(1);
    CHECK_INT(kills, 2);
    target.work = &target_work;
    step(1);
    CHECK_INT(kills, 2);
    target.work = NULL;
    step(1);
    CHECK_INT(kills, 3);
    extra.target = NULL;
    step(1);
    CHECK_INT(kills, 4);
    CHECK_INT(own.lockon_count, 0);
}

TEST(a_lockon_grows_over_10_steps)
{
    setup();
    step(1);
    CHECK_NEAR(LOCKON(&work)->scale, 0.015F, 0.0001F);
    step(9);
    CHECK_NEAR(LOCKON(&work)->scale, 0.15F, 0.0001F);
    step(20);
    CHECK_NEAR(LOCKON(&work)->scale, 0.15F, 0.0151F);
}

TEST(the_cubes_turn_opposite_ways_at_the_targets_size)
{
    Float size;

    setup();
    extra.ang.y = 0x4000 - SPIN_Y;
    extra.ang.z = -SPIN_Z;
    step(1);
    CHECK_INT(extra.ang.y, 0x4000);
    CHECK_INT(extra.ang.z, 0);
    size = LOCKON(&work)->scale * 4.0F;
    CHECK_INT(strip_count, 2);
    CHECK_PTR(strips[0].strip, &own.inner);
    CHECK_PTR(strips[1].strip, &own.outer);
    CHECK_FLOAT(strips[0].at.y, 21.0F);
    /* the inner turns x to -z by y, the outer x to -y by z */
    CHECK_NEAR(strips[0].x.z, -size, 0.0001F);
    CHECK_NEAR(strips[0].y.y, size, 0.0001F);
    CHECK_NEAR(strips[1].x.y, -size, 0.0001F);
    CHECK_NEAR(strips[1].y.x, size, 0.0001F);
    CHECK_INT(_stack_size_, 1);
}

static void check_colors(int points, Uint32 inner, Uint32 outer)
{
    int i;

    for (i = 0; i < CUBE_POINTS; i++) {
        CHECK_INT(inner_colors[i].color, i < points ? inner : 0);
        CHECK_INT(outer_colors[i].color, i < points ? outer : 0);
    }
}

TEST(the_cubes_go_blue_over_his_last_60_steps_of_aim)
{
    setup();
    step(1);
    check_colors(CUBE_POINTS, 0xffff0000, 0xffffff00);
    own.aim_time = 60;
    step(1);
    check_colors(CUBE_POINTS, 0xffff0000, 0xffffff00);
    own.aim_time = 30;
    step(1);
    check_colors(CUBE_POINTS, 0xff7f007f, 0xff7f7f7f);
    own.aim_time = 0;
    step(1);
    check_colors(CUBE_POINTS, 0xff0000ff, 0xff0000ff);
}

TEST(the_cubes_draw_once_a_frame)
{
    setup();
    frame_step = 1;
    step(1);
    CHECK_INT(strip_count, 0);
    CHECK_INT(own.lockon_count, 1);
}

TEST(a_lockons_end_frees_cannon_shot_and_target)
{
    setup();
    step(1);
    own.target = &task;
    own.aim_draws = 5;
    shot.work = &shot_work;
    extra.shot = &shot;
    SHOT(&shot)->lockon = &task;
    task.destructor(&task);
    CHECK_PTR(own.target, NULL);
    CHECK_INT(own.aim_draws, 0);
    CHECK_PTR(SHOT(&shot)->lockon, NULL);
    CHECK_INT(releases, 0);
    CHECK_PTR(record.lockon, NULL);
}

TEST(a_lockons_end_lets_a_marked_shot_fly_on)
{
    setup();
    step(1);
    own.target = &child;
    own.aim_draws = 5;
    work.flags = LOCKON_SHOT_FLIES_ON;
    extra.shot = &shot;
    task.destructor(&task);
    CHECK_PTR(released, &shot);
    CHECK_PTR(own.target, &child);
    CHECK_INT(own.aim_draws, 5);
    /* a shot with no work, a target with no record, and none at all */
    work.flags = 0;
    shot.work = NULL;
    target.motion = NULL;
    task.destructor(&task);
    extra.shot = NULL;
    extra.target = NULL;
    task.destructor(&task);
    CHECK_INT(releases, 1);
}

TEST(a_release_ends_the_lockon_next_step)
{
    setup();
    step(1);
    lockon_release(&target);
    CHECK(task.step == task_destroy);
    CHECK_PTR(record.lockon, NULL);
    CHECK_PTR(extra.target, NULL);
    CHECK_INT(work.flags, 0);
}

TEST(a_release_with_nothing_to_release_does_nothing)
{
    static void (*const release[])(struct task *of) = {
        lockon_release, lockon_release_hit, lockon_release_hit_fading};
    int i;

    setup();
    for (i = 0; i < 3; i++) {
        target.motion = NULL;
        release[i](NULL);
        release[i](&target);
        target.motion = (struct task_motion *)&record;
        record.lockon = NULL;
        release[i](&target);
        record.lockon = &task;
        task.work = NULL;
        release[i](&target);
        CHECK_PTR(record.lockon, &task);
        CHECK(task.step == lockon_step);
        task.work = &work;
    }
    CHECK_INT(work.flags, 0);
}

TEST(a_laser_pierces_only_a_target_it_hit)
{
    int laser, hit;

    setup();
    shot.work = &shot_work;
    for (laser = 0; laser < 2; laser++) {
        for (hit = 0; hit < 2; hit++) {
            record.lockon = &task;
            extra.shot = &shot;
            extra.upgrades = laser ? PLAYER_E102_LASER : ~PLAYER_E102_LASER;
            record.flags = hit ? LOCKON_HIT : 0;
            SHOT(&shot)->flags = 0;
            lockon_release(&target);
            CHECK_INT(SHOT(&shot)->flags, laser && hit ? SHOT_PIERCED : 0);
        }
    }
    record.lockon = &task;
    extra.shot = NULL;
    lockon_release(&target);
    CHECK_PTR(record.lockon, NULL);
}

TEST(a_hit_release_lets_the_shot_fly_on)
{
    setup();
    step(1);
    lockon_release_hit(&target);
    CHECK_INT(work.flags, LOCKON_SHOT_FLIES_ON);
    CHECK(task.step == task_destroy);
}

TEST(a_fading_release_turns_blue_for_60_steps)
{
    Float size;
    int i;

    setup();
    step(10);
    size = LOCKON(&work)->scale * 4.0F;
    LOCKON(&work)->fade = 40;
    lockon_release_hit_fading(&target);
    CHECK_INT(work.flags, LOCKON_SHOT_FLIES_ON | LOCKON_FADES);
    CHECK(task.step == lockon_fade_step);
    CHECK_INT(LOCKON(&work)->fade, 0);
    memset(inner_colors, 0, sizeof inner_colors);
    memset(outer_colors, 0, sizeof outer_colors);
    extra.ang.y = 0x4000 - SPIN_Y;
    extra.ang.z = -SPIN_Z;
    strip_count = 0;
    task.step(&task);
    CHECK(task.draw == lockon_fade_draw);
    CHECK_INT(strip_count, 2);
    CHECK_PTR(strips[0].strip, &own.inner);
    CHECK_PTR(strips[1].strip, &own.outer);
    CHECK_NEAR(strips[0].x.z, -size, 0.0001F);
    CHECK_NEAR(strips[1].x.y, -size, 0.0001F);
    CHECK_FLOAT(strips[1].at.x, 10.0F);
    CHECK_INT(_stack_size_, 1);
    /* only 16 of the 24 points take the fade's color */
    check_colors(FADE_POINTS, 0xfffa0004, 0xfffafa04);
    for (i = 1; i < 60; i++) {
        strip_count = 0;
        task.step(&task);
    }
    check_colors(FADE_POINTS, 0xff0000ff, 0xff0000ff);
    CHECK_INT(kills, 0);
    strip_count = 0;
    task.step(&task);
    CHECK_INT(kills, 1);
    CHECK_INT(strip_count, 0);
}

static void number(int value)
{
    setup();
    child.work = &child_work;
    child.step = lockon_number_step;
    NUMBER(&child_work)->number[0] = value;
    NUMBER(&child_work)->pos = &target_work.pos;
    sprite_count = 0;
    child.step(&child);
}

TEST(a_number_draws_its_mark_then_its_digits)
{
    number(7);
    CHECK_INT(sprite_count, 2);
    CHECK_INT(sprites[0].number, E102TIME_LOCKON0);
    CHECK_INT(sprites[1].number, 7);
    CHECK_FLOAT(sprites[0].at.x, 10.0F);
    CHECK_FLOAT(sprites[0].at.y, 20.0F);
    CHECK_NEAR(sprites[0].at.z, 40.0F, 0.001F);
    CHECK_FLOAT(sprites[1].at.x, 18.0F);
    CHECK(child.draw == lockon_number_draw);
    CHECK_INT(child_work.mode, NUMBER_SHOW);
    CHECK_INT(_stack_size_, 1);
    number(9);
    CHECK_INT(sprite_count, 2);
    number(10);
    CHECK_INT(sprite_count, 3);
    CHECK_INT(sprites[1].number, 1);
    CHECK_INT(sprites[2].number, 0);
    CHECK_FLOAT(sprites[2].at.x, 26.0F);
    number(99);
    CHECK_INT(sprites[1].number, 9);
    CHECK_INT(sprites[2].number, 9);
}

TEST(a_number_faces_the_camera_and_draws_once_a_frame)
{
    number(1);
    camera.ang.y = 0x4000;
    sprite_count = 0;
    child.step(&child);
    CHECK_NEAR(sprites[0].at.x, 20.0F, 0.001F);
    CHECK_NEAR(sprites[0].at.z, 30.0F, 0.001F);
    CHECK_NEAR(sprites[1].at.z, 22.0F, 0.001F);
    frame_step = 1;
    sprite_count = 0;
    child_work.mode = NUMBER_START;
    child.step(&child);
    child.draw(&child);
    CHECK_INT(sprite_count, 0);
    CHECK_INT(child_work.mode, NUMBER_START);
}

TEST(a_lockon_and_its_shot_find_each_other)
{
    setup();
    shot.work = &shot_work;
    CHECK_PTR(lockon_get_shot(NULL), NULL);
    CHECK_PTR(lockon_of_shot(NULL), NULL);
    CHECK_PTR(lockon_get_shot(&task), NULL);
    CHECK_PTR(lockon_of_shot(&shot), NULL);
    extra.shot = &shot;
    SHOT(&shot)->lockon = &task;
    CHECK_PTR(lockon_get_shot(&task), &shot);
    CHECK_PTR(lockon_of_shot(&shot), &task);
}
