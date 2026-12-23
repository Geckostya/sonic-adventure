/* modules/b_chaos7/breath.c: the breath beam's growth, flight and end, and
 * the lights that rise as he breathes */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos7/breath.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_MATRIX mouth;
static NJS_MODEL flare_model;
static NJS_MATERIAL flare_material;
static NJS_POINT3 target, tail, tip, across, hit_at, light_at;
static struct collision_work touch;
static struct task_work hero, body;
static int draws, flares, texture, starts, hits, knocks, tries, lights;
static int destroyed;
static Float light_scale;
Sint32 chaos7_volume = 77;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 7010.0F * 7010.0F);
    tries++;
    return FALSE;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, 440);
    CHECK_INT(id + priority, 0);
    CHECK_INT(volume, 77);
    starts++;
    return 0;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(se, 443);
    CHECK_INT(id + priority, 0);
    CHECK_INT(volume, 120);
    hit_at.x = x;
    hit_at.y = y;
    hit_at.z = z;
    hits++;
    return 0;
}

void chaos7_knock_player_back(void)
{
    knocks++;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

void set_material(NJS_ARGB *mat)
{
    CHECK_FLOAT(mat->a, 1.0F);
    CHECK_FLOAT(mat->r, 1.0F);
    CHECK_FLOAT(mat->g, 1.0F);
    CHECK_FLOAT(mat->b, 1.0F);
}

void njDrawSprite3D(NJS_SPRITE *sp, Int n, Uint32 attr)
{
    CHECK_PTR(sp, &breath_light_sprite);
    CHECK_INT((int)n, 0);
    CHECK_INT((int)attr, (int)(NJD_SPRITE_SCALE | NJD_SPRITE_ALPHA));
    CHECK_FLOAT(sp->sx, sp->sy);
    light_scale = sp->sx;
    light_at = placed(0.0F, 0.0F, 0.0F);
    lights++;
}

void draw_tree(NJS_OBJECT *object)
{
    if (object == &breath_object) {
        tail = placed(0.0F, 0.0F, 0.0F);
        tip = placed(60.0F, 0.0F, 0.0F);
        across = placed(0.0F, 0.0F, 1.0F);
        draws++;
    } else {
        NJS_POINT3 at = placed(0.0F, 0.0F, 0.0F);

        CHECK_NEAR(at.x, tip.x, 0.02F);
        CHECK_NEAR(at.y, tip.y, 0.02F);
        CHECK_NEAR(at.z, tip.z, 0.02F);
        texture = (int)object->model->mats[0].attr_texId;
        flares++;
    }
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* a mouth at 100, 200, 300 that faces -z */
static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    njUnitMatrix(&mouth);
    njTranslate(&mouth, 100.0F, 200.0F, 300.0F);
    njRotateY(&mouth, 0x4000);
    flare_model.mats = &flare_material;
    breath_flare_object.model = &flare_model;
    breath_object.evalflags = 0x100003;
    frame_step = 0;
    draws = flares = starts = hits = knocks = tries = 0;
    target.x = 100.0F;
    target.y = 200.0F;
    target.z = -99700.0F;
    chaos7_breath_create(&mouth, &target);
    CHECK_INT((int)breath_object.evalflags, 3);
}

static void grow(void)
{
    int count = 0;

    begin();
    while (CHILD(0)->mode != BREATH_STEERING) {
        step(1);
        CHECK(++count < 60);
    }
    CHECK_NEAR((Float)count, 30.0F, 1.0F);
}

#define CHECK_CLOSE(p, px, py, pz)                                             \
    do {                                                                       \
        CHECK_NEAR((p).x, px, 0.2F);                                           \
        CHECK_NEAR((p).y, py, 0.2F);                                           \
        CHECK_NEAR((p).z, pz, 0.2F);                                           \
    } while (0)

TEST(it_grows_out_of_the_mouth)
{
    begin();
    step(12);
    CHECK_CLOSE(tail, 100.0F, 200.0F, 300.0F);
    CHECK_CLOSE(tip, 100.0F, 200.0F, 300.0F - (60.0F * 3.0F));
    CHECK_NEAR(fabsf(across.x - 100.0F), 6.0F, 0.01F);
    njTranslate(&mouth, 0.0F, 10.0F, 0.0F); /* the mouth takes it along */
    step(1);
    CHECK_CLOSE(tail, 100.0F, 210.0F, 300.0F);
    CHECK_INT(starts, 0);
    CHECK_INT(draws, 13);
    CHECK_INT(flares, 13);
    CHECK_INT(registered, 13);
    CHECK_INT(tries, 13);
    grow();
    CHECK_INT(starts, 1);
    CHECK_CLOSE(tip, 100.0F, 200.0F, 300.0F - (60.0F * CHILD(0)->scl.x));
    CHECK_NEAR(CHILD(0)->scl.x, 6.0F, 0.17F);
}

TEST(its_flare_plays_four_textures)
{
    int i;

    begin();
    for (i = 1; i <= 30; i++) {
        step(1);
        CHECK_INT(texture, 51 + ((i / 3) % 4));
    }
    frame_step = 1;
    step(1);
    CHECK_INT(draws, 30);
}

TEST(it_steers_a_little_each_step)
{
    grow();
    step(1);
    CHECK_CLOSE(tail, 100.0F, 200.0F, 280.0F);
    grow();
    target.x = 1e6F;
    target.z = 300.0F;
    step(1);
    CHECK_CLOSE(children[0].motion.speed, 14.142F, 0.0F, -14.142F);
    step(1);
    CHECK_CLOSE(children[0].motion.speed, 14.79F, 0.0F, -13.46F);
    CHECK_CLOSE(tail, 128.93F, 200.0F, 272.4F);
    CHECK_INT(CHILD(0)->mode, BREATH_STEERING);
}

TEST(near_its_target_it_flies_straight)
{
    NJS_VECTOR speed;

    grow();
    target.z = 300.0F - 401.0F;
    target.y = 2000.0F; /* the height doesn't count */
    step(1);
    CHECK_INT(CHILD(0)->mode, BREATH_STEERING);
    step(1);
    CHECK_INT(CHILD(0)->mode, BREATH_FLYING);
    speed = children[0].motion.speed;
    target.x = -9e5F;
    step(5);
    CHECK_FLOAT(children[0].motion.speed.x, speed.x);
    CHECK_FLOAT(children[0].motion.speed.y, speed.y);
    CHECK_FLOAT(children[0].motion.speed.z, speed.z);
}

TEST(it_ends_in_a_column_as_its_tip_dives)
{
    Float down;
    int i;

    for (i = 0; i < 2; i++) {
        grow();
        /* two steps, and the tip ahead of them */
        down = njSin(0x2000) * (40.0F + (60.0F * CHILD(0)->scl.x));
        target.y = -5000.0F;
        target.z = 300.0F;
        step(1);
        CHECK_INT(hits, 0);
        no_tasks = i;
        step(1);
        CHECK_INT(hits, 1);
        CHECK_INT(killed, 1);
        CHECK_NEAR(hit_at.x, 100.0F, 0.2F);
        CHECK_NEAR(hit_at.y, 200.0F - down, 0.2F);
        CHECK_NEAR(hit_at.z, 300.0F - down, 0.2F);
        CHECK_INT(made, 2 - i);
    }
    CHECK_INT(destroyed, 0);
}

TEST(its_column_stands_on_the_sea)
{
    grow();
    target.y = -5000.0F;
    target.z = 300.0F;
    step(2);
    CHECK(children[1].task.step == chaos7_column_step);
    CHECK_FLOAT(CHILD(1)->pos.y, 0.0F);
    CHECK_FLOAT(CHILD(1)->pos.z, hit_at.z);
    CHECK_FLOAT(CHILD(1)->scl.x, 8.0F);
}

TEST(it_knocks_a_player_back)
{
    begin();
    children[0].collision.hit = &touch;
    touch.kind = COLLISION_PLAYER;
    step(1);
    CHECK_INT(knocks, 0);
    children[0].collision.flags = COLLISION_HIT;
    step(1);
    CHECK_INT(knocks, 1);
    touch.kind = COLLISION_ENEMY;
    step(1);
    CHECK_INT(knocks, 1);
    begin();
    children_begin();
    no_tasks = TRUE;
    chaos7_breath_create(&mouth, &target);
    CHECK_INT(made, 0);
}

static void begin_light(void)
{
    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    frame_step = 0;
    lights = destroyed = 0;
    memset(&hero, 0, sizeof hero);
    memset(&body, 0, sizeof body);
    player_work[0] = &hero;
    boss_work = &body;
    body.pos.x = 1000.0F;
    body.pos.z = hero.pos.z = 500.0F;
    task_create(TASK_WORK, 2, chaos7_breath_light_start);
    CHILD(0)->pos.y = 99.0F;
    step(1);
}

TEST(a_light_rides_a_closing_circle)
{
    begin_light();
    CHECK_INT(lights, 0);
    step(1);
    CHECK_NEAR(light_at.x, 800.0F - 173.8F, 0.1F);
    CHECK_NEAR(light_at.y, 5.0F, 0.01F);
    CHECK_NEAR(light_at.z, 500.0F, 0.1F);
    CHECK_NEAR(light_scale, 1.0F / 30.0F, 1e-4F);
    hero.pos.x = 1000.0F;
    hero.pos.z = -500.0F; /* the center stays on his side of Chaos */
    step(9);
    CHECK_NEAR(light_at.x, 1000.0F - 163.0F, 0.1F);
    CHECK_NEAR(light_at.y, 50.0F, 0.01F);
    CHECK_NEAR(light_at.z, 300.0F, 0.1F);
    step(110);
    CHECK_NEAR(light_at.x, 950.0F, 0.1F);
}

TEST(a_light_pulses_and_fades_at_the_top)
{
    int count = 1;
    Float top;

    begin_light();
    step(1);
    while (CHILD(0)->mode != LIGHT_RISING) {
        step(1);
        CHECK(++count < 60);
    }
    CHECK_NEAR((Float)count, 30.0F, 1.0F);
    step(1);
    CHECK_NEAR(light_scale, 1.0F + (0.5F * njSin(6144)), 1e-3F);
    step(1);
    CHECK_NEAR(light_scale, 1.0F + (0.5F * njSin(12288)), 1e-3F);
    while (CHILD(0)->mode != LIGHT_FADING) {
        step(1);
        CHECK(++count < 200);
    }
    CHECK_NEAR(light_at.y, 535.0F, 0.1F);
    top = light_scale;
    step(1);
    CHECK_NEAR(light_scale, top - (1.0F / 30.0F), 1e-3F);
    for (count = 0; destroyed == 0; count++) {
        step(1);
        CHECK(count < 60);
    }
    frame_step = 1;
    count = lights;
    breath_light_draw(&children[0].task);
    CHECK_INT(lights, count);
}

TEST(a_light_starts_by_chance)
{
    begin_light();
    CHECK_FLOAT(CHILD(0)->pos.y, 0.0F);
    CHECK_FLOAT(CHILD(0)->scl.x, 0.0F);
    CHECK_FLOAT(CHILD(0)->scl.y, 1.0F);
    CHECK_INT(CHILD(0)->ang.y, 6144);
    CHECK_NEAR((Float)CHILD(0)->ang.z, 32768.0F, 8.0F);
    CHECK_FLOAT(LIGHT_RADIUS(CHILD(0)), 175.0F);
    children_begin();
    roll_all(0.0F);
    task_create(TASK_WORK, 2, chaos7_breath_light_start);
    step(1);
    CHECK_FLOAT(CHILD(0)->scl.y, 0.5F);
    CHECK_INT(CHILD(0)->ang.y, 4096);
    CHECK_INT(CHILD(0)->ang.z, 0);
    CHECK_FLOAT(LIGHT_RADIUS(CHILD(0)), 150.0F);
}
