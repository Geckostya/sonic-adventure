/* modules/b_chaos7/super.c: Super Sonic's aura and wake, his spin balls and
 * his dash's streak */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos7/super.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/invert.h"
#include "modules/b_chaos0/placed.h"

#define SEEN 8

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct task_motion hero_motion;
static struct player record;
static struct collision_work hero_record;
static struct collision_shape hero_shape;
static NJS_OBJECT sea;
static NJS_MODEL dash_model;
static NJS_POINT3 dash_points[4];
static NJS_TEXLIST *texlist;
static struct {
    NJS_OBJECT *object;
    NJS_TEXLIST *texlist;
    NJS_POINT3 at, x, z;
} seen[SEEN];
static int draws, sprays, saves, frees, rooms, playing;
static Bool no_record;
static struct dust_params spray[4];
static Float alpha;
static char heap[4][256];

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 1);
    return no_record ? NULL : &record;
}

/* it swaps x and z, so a test can tell a turned speed */
void player_turn_to_world(struct task_work *work, NJS_VECTOR *vector)
{
    Float x = vector->x;

    CHECK_PTR(work, &hero);
    vector->x = vector->z;
    vector->z = x;
}

void splash_create_from(struct dust_params *params)
{
    if (sprays < 4) {
        spray[sprays] = *params;
    }
    sprays++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority, 0);
    CHECK_INT(volume, 127);
    CHECK_INT(playing, 0);
    playing = se;
    return 0;
}

void sound_stop(int se)
{
    if (se == playing) {
        playing = 0;
    }
}

void draw_attr_save(void)
{
    saves++;
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    CHECK(and_attr == 0);
    CHECK(or_attr == (NJD_FLAG_IGNORE_LIGHT | NJD_FLAG_USE_ALPHA));
}

void draw_attr_restore(void)
{
    CHECK_FLOAT(alpha, 0.0F);
    saves--;
}

void set_material(NJS_ARGB *mat)
{
    CHECK_FLOAT(mat->r, 0.0F);
    CHECK_FLOAT(mat->g, 0.0F);
    CHECK_FLOAT(mat->b, 0.0F);
    alpha = mat->a;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    texlist = list;
    return 1;
}

static Float alpha_drawn;

void draw_tree(NJS_OBJECT *object)
{
    CHECK(draws < SEEN);
    seen[draws].object = object;
    seen[draws].texlist = texlist;
    seen[draws].at = placed(0.0F, 0.0F, 0.0F);
    seen[draws].x = placed(1.0F, 0.0F, 0.0F);
    seen[draws].z = placed(0.0F, 0.0F, 1.0F);
    alpha_drawn = alpha;
    draws++;
}

void *heap_alloc(int size)
{
    CHECK(size <= (int)sizeof heap[0]);
    if (rooms <= 0) {
        return NULL;
    }
    rooms--;
    memset(heap[rooms], 0x55, sizeof heap[0]);
    return heap[rooms];
}

void heap_free(void *block)
{
    CHECK((char *)block >= heap[0]);
    CHECK((char *)block <= heap[3]);
    frees++;
}

static void begin(void (*start)(struct task *task))
{
    int i;

    children_begin();
    roll_all(0.0F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&hero_motion, 0, sizeof hero_motion);
    memset(&record, 0, sizeof record);
    memset(&hero_shape, 0, sizeof hero_shape);
    hero_record.shapes = &hero_shape;
    hero.collision = &hero_record;
    hero_motion.record = &record;
    hero.pos.x = 100.0F;
    hero.pos.y = 20.0F;
    hero.pos.z = 300.0F;
    hero_shape.center = hero.pos;
    hero_shape.center.y += 5.0F;
    player_work[1] = &hero;
    player_motion[1] = &hero_motion;
    record.upgrades = (Sint16)PLAYER_SONIC_SUPER;
    sea.model = &sea_floor_model;
    for (i = 0; i < 4; i++) {
        dash_points[i].x = dash_points[i].y = dash_points[i].z = 0.0F;
    }
    dash_points[0].x = dash_points[1].x = 1.0F;
    dash_points[2].y = dash_points[3].y = 1.0F;
    dash_model.points = dash_points;
    dash_model.nbPoint = 4;
    sonic_dash_object.model = &dash_model;
    frame_step = 0;
    draws = sprays = saves = frees = playing = 0;
    rooms = 3;
    no_record = FALSE;
    task_create(TASK_WORK, 2, start);
    AURA(CHILD(0))->player = 1;
}

/* the draws of the step alone */
static void step(void)
{
    draws = sprays = 0;
    STEP_CHILD(0);
}

static void steps(int count)
{
    while (count-- > 0) {
        step();
    }
}

static void on_sea(Float speed)
{
    record.ground_object = &sea;
    hero.flags = PLAYER_ON_LAND;
    record.speed.x = speed;
}

TEST(the_aura_changes_with_his_speed)
{
    begin(super_aura_start);
    step();
    CHECK_PTR(seen[0].object, &aura_slow_object);
    CHECK_PTR(seen[0].texlist, &super_aura_textures[0]);
    CHECK_AT(seen[0].at, 100.0F, 25.0F, 300.0F);
    CHECK_AT(seen[0].x, 99.0F, 25.0F, 300.0F); /* mirrored */
    record.speed.x = 7.0F;
    steps(9);
    CHECK_INT(draws, 1);
    CHECK_PTR(seen[0].object, &aura_slow_object);
    CHECK_PTR(seen[0].texlist, &super_aura_textures[1]);
    record.speed.x = 13.0F;
    step();
    CHECK_PTR(seen[0].object, &aura_object);
    CHECK_PTR(seen[0].texlist, &super_aura_textures[5]);
    record.speed.x = 13.1F;
    steps(2);
    CHECK_PTR(seen[0].object, &aura_fast_object);
    CHECK_PTR(seen[0].texlist, &super_aura_fast_textures[6]);
    hero.ang.y = 0x4000;
    step();
    CHECK_AT(seen[0].x, 100.0F, 25.0F, 299.0F);
    frame_step = 1;
    step();
    CHECK_INT(draws, 0);
}

TEST(the_aura_sounds_as_he_runs)
{
    static const struct {
        Float speed;
        int sound;
    } cases[] = {{7.0F, 0}, {7.1F, 0x40b},  {13.0F, 0x40b}, {6.0F, 0x40b},
                 {5.9F, 0}, {20.0F, 0x40b}, {20.0F, 0x40c}, {6.0F, 0x40c},
                 {5.9F, 0}, {6.5F, 0}};
    int i;

    begin(super_aura_start);
    step();
    for (i = 0; i < (int)(sizeof cases / sizeof *cases); i++) {
        record.speed.x = cases[i].speed;
        step();
        CHECK_INT(playing, cases[i].sound);
    }
    record.speed.x = 20.0F;
    steps(2);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(playing, 0);
}

TEST(the_aura_ends_with_his_super_form)
{
    begin(super_aura_start);
    step();
    record.upgrades = 0;
    step();
    CHECK_INT(killed, 1);
    CHECK_INT(draws, 0);
    begin(super_aura_start);
    step();
    no_record = TRUE;
    step();
    CHECK_INT(killed, 1);
}

TEST(his_wake_follows_him_on_the_sea)
{
    begin(super_aura_start);
    step();
    on_sea(4.0F);
    step();
    CHECK_INT(draws, 3);
    CHECK_PTR(seen[1].object, &wake_object);
    CHECK_PTR(seen[2].object, &wake_back_object);
    CHECK_PTR(seen[1].texlist, &super_wake_textures[0]);
    CHECK_AT(seen[1].at, 100.0F, 20.0F, 300.0F);
    CHECK_AT(seen[1].x, 99.2F, 20.0F, 300.0F);
    CHECK_AT(seen[1].z, 100.0F, 20.0F, 300.8F);
    steps(2);
    CHECK_PTR(seen[1].texlist, &super_wake_textures[1]);
    hero.flags = 0; /* he leaves the sea */
    step();
    CHECK_INT(draws, 1);
    CHECK_NEAR(CHILD(0)->scl.x, 0.8F, 1e-4F);
    record.ground_object = NULL;
    step();
    CHECK_FLOAT(CHILD(0)->scl.x, 0.0F);
    on_sea(0.0F);
    step();
    CHECK_INT(draws, 1);
}

TEST(the_wide_wake_grows_and_shrinks)
{
    int i;

    begin(super_aura_start);
    step();
    on_sea(9.0F);
    steps(10);
    CHECK_INT(draws, 5);
    CHECK_NEAR(CHILD(0)->scl.y, 0.5F, 1e-4F);
    CHECK_FLOAT(CHILD(0)->scl.z, 0.0F);
    CHECK_AT(seen[3].x, 99.6F, 20.0F, 300.0F);
    CHECK_AT(seen[3].z, 100.0F, 20.0F, 300.65F);
    record.speed.x = 9.1F;
    steps(40);
    CHECK_NEAR(CHILD(0)->scl.y, 1.0F, 0.051F);
    CHECK_NEAR(CHILD(0)->scl.z, 1.0F, 0.051F);
    record.speed.x = 6.0F;
    steps(10);
    CHECK_NEAR(CHILD(0)->scl.y, 0.5F, 0.051F);
    for (i = 0; i < 20; i++) {
        step();
    }
    CHECK_FLOAT(CHILD(0)->scl.y, 0.0F);
    CHECK_FLOAT(CHILD(0)->scl.z, 0.0F);
    CHECK_INT(draws, 3);
}

TEST(the_wake_throws_two_drops)
{
    begin(super_aura_start);
    step();
    hero_motion.speed.x = 1.0F;
    hero_motion.speed.y = 2.0F;
    on_sea(4.0F);
    roll_all(0.5F);
    step();
    CHECK_INT(sprays, 2);
    CHECK_AT(spray[0].speed, -0.9F, 0.7F, 2.4F);
    CHECK_AT(spray[0].pos, 100.0F - 1.8F - 3.0F, 20.0F + 1.4F - 6.0F,
             300.0F + 4.8F);
    CHECK_FLOAT(spray[0].scale, 0.28F);
    CHECK_AT(spray[1].speed, 0.9F, 0.7F, 2.4F);
    CHECK_AT(spray[1].pos, 100.0F + 1.8F - 3.0F, 20.0F + 1.4F - 6.0F,
             300.0F + 4.8F);
    record.speed.x = 2.0F;
    step();
    CHECK_INT(sprays, 0);
    record.speed.x = 4.0F;
    hero.flags = 0;
    step();
    CHECK_INT(sprays, 0);
    hero.flags = PLAYER_ON_LAND;
    record.ground_object = NULL;
    step();
    CHECK_INT(sprays, 0);
}

/* these two kinds start by the speed before its turn */
TEST(by_chance_the_faster_wakes_throw_more)
{
    begin(super_aura_start);
    step();
    on_sea(7.0F);
    roll_all(0.95F);
    step();
    CHECK_INT(sprays, 4);
    CHECK_AT(spray[2].pos, 100.0F + 5.6F, 20.6F, 300.0F - (2.0F * 2.285F));
    CHECK_AT(spray[2].speed, -2.285F, 0.3F, 2.8F);
    CHECK_FLOAT(spray[2].scale, 0.4F);
    CHECK_AT(spray[3].pos, 100.0F + 5.6F, 20.6F, 300.0F + (2.0F * 2.285F));
    roll_all(0.93F);
    step();
    CHECK_INT(sprays, 2);
    record.speed.x = 10.0F;
    step();
    CHECK_INT(sprays, 2);
    roll_all(0.1F);
    step();
    CHECK_INT(sprays, 4);
    CHECK_AT(spray[2].pos, 100.0F + 4.0F, 21.2F, 300.0F - 2.6F);
    CHECK_AT(spray[2].speed, -1.3F, 0.6F, 2.0F);
    CHECK_FLOAT(spray[2].scale, 0.6F);
    CHECK_AT(spray[3].speed, 1.3F, 0.6F, 2.0F);
    record.speed.x = 9.0F;
    step();
    CHECK_INT(sprays, 2);
}

TEST(a_follow_ball_trails_him_and_fades)
{
    int i;

    begin(super_ball_follow_start);
    step();
    CHECK_PTR(seen[0].object, &sonic_ball_object);
    CHECK_PTR(seen[0].texlist, &super_ball_textures[1]);
    CHECK_AT(seen[0].at, 100.0F, 26.0F, 300.0F);
    CHECK(alpha_drawn == 0.0F);
    hero.pos.x = 200.0F;
    hero.ang.y = 0x4000;
    step();
    CHECK_AT(seen[0].at, 100.0F, 26.0F, 300.0F);
    step();
    CHECK_AT(seen[0].at, 200.0F, 26.0F, 300.0F);
    CHECK_AT(seen[0].x, 200.0F, 26.0F, 301.0F);
    CHECK_NEAR(alpha_drawn, -0.4F, 1e-4F);
    for (i = 3; i <= 5; i++) {
        step();
        CHECK_NEAR(alpha_drawn, -0.2F * (Float)i, 1e-4F);
    }
    CHECK_INT(killed, 0);
    step();
    CHECK_INT(killed, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(saves, 0);
}

TEST(a_follow_ball_starts_a_little_off_him)
{
    begin(super_ball_follow_start);
    rolls[0] = 0.5F; /* 2 off him */
    rolls[1] = rolls[2] = 0.25F; /* a quarter turn about z */
    rolls[4] = rolls[5] = rolls[6] = rolls[7] = 0.75F;
    step();
    CHECK_AT(seen[0].at, 98.0F, 25.0F, 300.0F);
    CHECK_PTR(seen[0].texlist, &super_ball_textures[0]);
    begin(super_ball_follow_start);
    hero.ang.z = 0x4000; /* he lies on his side */
    step();
    CHECK_AT(seen[0].at, 95.0F, 21.0F, 300.0F);
    begin(super_ball_follow_start);
    player_work[1] = NULL;
    step();
    CHECK_AT(seen[0].at, 0.0F, 0.0F, 0.0F);
}

TEST(a_shrink_ball_stays_and_shrinks)
{
    int i;

    begin(super_ball_shrink_start);
    step();
    CHECK_AT(seen[0].at, 100.0F, 25.0F, 300.0F);
    CHECK_AT(seen[0].x, 103.0F, 25.0F, 300.0F);
    CHECK_PTR(seen[0].texlist, &super_ball_textures[1]);
    hero.pos.x = 200.0F;
    for (i = 1; i <= 10; i++) {
        step();
        CHECK_NEAR(seen[0].x.x, 103.0F - (0.4F * (Float)(i - 1)), 1e-3F);
        CHECK_NEAR(alpha_drawn, -0.1F * (Float)i, 1e-4F);
    }
    CHECK_INT(killed, 0);
    step();
    CHECK_INT(killed, 1);
    begin(super_ball_shrink_start);
    hero.ang.z = 0x4000;
    roll_all(0.75F);
    step();
    CHECK_AT(seen[0].at, 95.0F, 20.0F, 300.0F);
    CHECK_PTR(seen[0].texlist, &super_ball_textures[0]);
    begin(super_ball_shrink_start);
    player_work[1] = NULL;
    step();
    CHECK_AT(seen[0].at, 0.0F, 0.0F, 0.0F);
    CHECK_AT(seen[0].x, 3.0F, 0.0F, 0.0F);
}

/* he runs 16 along x, with his middle 5 up */
static void begin_dash(void)
{
    begin(super_dash_start);
    record.consts.center_y = 5.0F;
    step();
    hero.pos.x = 116.0F;
}

TEST(a_dash_stretches_back_to_its_start)
{
    begin_dash();
    CHECK_INT(draws, 0);
    CHECK_INT(rooms, 0);
    step();
    CHECK_PTR(seen[0].object, &sonic_dash_object);
    CHECK_PTR(seen[0].texlist, &super_dash_textures[0]);
    CHECK_AT(seen[0].at, 116.0F, 25.0F, 300.0F);
    CHECK_AT(seen[0].x, 114.0F, 25.0F, 300.0F);
    begin_dash();
    hero.pos.x = 100.0F;
    hero.pos.y = 28.0F; /* straight up */
    step();
    CHECK_AT(seen[0].at, 100.0F, 33.0F, 300.0F);
    CHECK_AT(seen[0].x, 100.0F, 32.0F, 300.0F);
}

TEST(its_second_step_bends_the_copy)
{
    NJS_POINT3 *points;

    begin_dash();
    hero.pos.x = 108.0F;
    step();
    hero.pos.z = 308.0F;
    step();
    CHECK_PTR(seen[0].object, DASH(CHILD(0))->object);
    CHECK_PTR(seen[0].texlist, &super_dash_textures[1]);
    points = DASH(CHILD(0))->object->model->points;
    CHECK_AT(points[0], 1.0F, 0.0F, 0.0F);
    CHECK_AT(points[1], 0.0F, 0.0F, 1.0F);
    CHECK_AT(points[2], 0.0F, 1.0F, 0.0F);
    CHECK_AT(points[3], 0.0F, 1.0F, 0.0F);
    CHECK_FLOAT(dash_points[1].x, 1.0F); /* the model keeps its own */
    begin_dash();
    step();
    step(); /* he stands still, and nothing bends */
    CHECK_AT(DASH(CHILD(0))->object->model->points[1], 1.0F, 0.0F, 0.0F);
}

TEST(a_dash_plays_its_textures)
{
    int i;

    begin_dash();
    for (i = 0; i < 20; i++) {
        step();
        CHECK_PTR(seen[0].texlist, &super_dash_textures[i]);
    }
    CHECK_INT(killed, 0);
    step();
    CHECK_INT(killed, 1);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(frees, 3);
    begin_dash();
    record.own.sonic.dashes[0] = 4;
    for (i = 0; i < 18; i++) {
        step();
        CHECK_PTR(seen[0].texlist, &super_dash_textures_b[i]);
    }
    step();
    CHECK_INT(killed, 1);
    begin_dash();
    record.own.sonic.dashes[0] = 6;
    step();
    CHECK_PTR(seen[0].texlist, &super_dash_textures[0]);
}

TEST(a_dash_needs_room_for_its_copy)
{
    int i;

    for (i = 0; i < 3; i++) {
        begin(super_dash_start);
        rooms = i;
        step();
        CHECK_INT(killed, 1);
        CHECK_INT(frees, i);
        CHECK(children[0].task.destructor == NULL);
    }
}

TEST(a_dash_goes_on_without_its_player)
{
    begin(super_dash_start);
    player_work[1] = NULL;
    step();
    steps(3);
    CHECK_INT(draws, 1);
    CHECK_AT(seen[0].at, 0.0F, 0.0F, 0.0F);
}
