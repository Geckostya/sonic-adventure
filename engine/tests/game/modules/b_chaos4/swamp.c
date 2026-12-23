/* modules/b_chaos4/swamp.c: the waves and their ripples, the calm surface,
 * the fade between the two, and the bottom */
#include "check.h"

#include <ninja.h>
#include <stdlib.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos4/swamp.c"

#define OWN_HEAP_CALLOC
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define POINTS 4
#define CALM 1
#define SWAMP swamp_current

Float life_gauge_health;

static NJS_MATRIX stack[16];
static NJS_POINT3 points[POINTS];
static NJS_MODEL model;
static NJS_OBJECT lent[4];
static struct task_work hero;
static struct player record;
static struct task ground;
static struct task_force force;
static int character, lends, returned, blocks, allowed, domes, waters, calms,
    shakes, falls, silences, splashes;
static Sint32 added_flags[4];
static NJS_OBJECT *added[4];
static int adds;
static NJS_ARGB color;
static Float water_y;
static NJS_POINT3 splash_at;

void *heap_calloc(int count, int size)
{
    if (blocks == allowed) {
        return NULL;
    }
    blocks++;
    return calloc((size_t)count, (size_t)size);
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    blocks--;
    free(mem);
}

NJS_OBJECT *world_object_alloc(void)
{
    return &lent[lends++];
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK(object >= lent && object < lent + lends);
    returned++;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, &children[made - 1].task);
    added_flags[adds] = flags;
    added[adds++] = object;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &record;
}

int get_character(void)
{
    return character;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(power, 3);
    CHECK_INT(freq, 30);
    CHECK_INT(time, 1);
    shakes++;
}

void chaos4_splash_create(NJS_POINT3 *pos)
{
    splash_at = *pos;
    splashes++;
}

void chaos4_dome_draw(void)
{
    domes++;
}

void set_material(NJS_ARGB *mat)
{
    color = *mat;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_FLOAT(color.r, 0.0F);
    CHECK_FLOAT(color.g, 0.0F);
    CHECK_FLOAT(color.b, 0.0F);
    if (object == &calm_object) {
        calms++;
    } else {
        CHECK_PTR(object, &lent[1]);
        water_y = object->model->points[0].y;
        waters++;
    }
}

void player_fall(Uint8 player)
{
    CHECK_INT(player, 0);
    falls++;
}

void stream_destroy(void)
{
    silences++;
}

static void begin(void)
{
    int i;

    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&record, 0, sizeof record);
    memset(&force, 0, sizeof force);
    memset(points, 0, sizeof points);
    for (i = 0; i < POINTS; i++) {
        points[i].x = 20.0F * (Float)i;
        points[i].y = (Float)i;
    }
    model.points = points;
    model.nbPoint = POINTS;
    waves_object.model = &model;
    waves_object.pos[1] = -5.0F;
    waves_object.evalflags = 0xff;
    player_work[0] = &hero;
    character = CHARACTER_SONIC;
    life_gauge_health = 4.0F;
    allowed = 100;
    lends = returned = blocks = domes = waters = calms = shakes = falls =
        silences = splashes = adds = 0;
    frame_step = 0;
    frame_redrawing = FALSE;
    chaos4_numa_texlist.nbTexture = 3;
}

static void create(void)
{
    begin();
    swamp_create();
    children[0].task.force = &force;
}

static void step(int child, int count)
{
    while (count-- > 0) {
        STEP_CHILD(child);
    }
}

/* ---- the waves ---------------------------------------------------------- */

TEST(waves_and_water_share_a_model_of_their_own)
{
    create();
    CHECK_INT(made, 2);
    CHECK_INT(adds, 2);
    CHECK_INT(added_flags[0], WAVES_FLAGS);
    CHECK_INT(added_flags[1], WATER_FLAGS);
    CHECK(lent[0].model != &model);
    CHECK_PTR(lent[1].model, lent[0].model);
    CHECK(lent[0].model->points != points);
    CHECK_FLOAT(lent[0].model->points[3].x, 60.0F);
    CHECK_NEAR(lent[1].pos[1], -4.9F, 1e-5F);
    CHECK_INT((int)lent[0].evalflags,
              0xff & ~(int)(NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG));
    CHECK((CHILD(0)->flags & WORLD_TESTED) != 0);
    CHECK_FLOAT(SWAMP->rests[2], 2.0F);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(returned, 2);
    CHECK_PTR(swamp_current, NULL);
    CHECK_PTR(swamp_ripples, NULL);
    CHECK_INT(blocks, 1); /* the record's own, which the task frees */
}

TEST(without_room_for_its_points_it_ends)
{
    int i;

    for (i = 1; i <= 3; i++) {
        begin();
        allowed = i;
        swamp_create();
        CHECK_INT(killed, 1);
        CHECK_INT(blocks, 1);
        CHECK_INT(adds, 0);
        CHECK_PTR(swamp_current, NULL);
    }
    begin();
    no_tasks = TRUE;
    swamp_create();
    CHECK_INT(made, 0);
}

TEST(a_ripple_lifts_what_is_off_its_ring)
{
    NJS_POINT3 pos = {0.0F, 77.0F, 0.0F};

    create();
    swamp_ripple_add(&pos);
    step(0, 1);
    /* the push grows by .0005 for each unit off the ring, up to 50 */
    CHECK_NEAR(lent[0].model->points[0].y, 0.0F, 1e-6F);
    CHECK_NEAR(lent[0].model->points[1].y, 1.0F + (0.01F * 0.99F), 1e-5F);
    CHECK_NEAR(lent[0].model->points[2].y, 2.0F + (0.02F * 0.99F), 1e-5F);
    CHECK_FLOAT(lent[0].model->points[3].y, 3.0F);
    CHECK_NEAR(SWAMP->ripples[0].radius, 0.9F, 1e-5F);
    CHECK_NEAR(SWAMP->ripples[0].strength, 0.995F, 1e-5F);
    step(0, 1);
    CHECK_NEAR(SWAMP->speeds[1],
               ((0.0099F + (19.1F * 0.995F * 0.0005F)) * 0.99F) -
                   (0.0099F * 0.005F),
               1e-6F);
    CHECK_NEAR(SWAMP->speeds[0], 0.9F * 0.995F * 0.0005F * 0.99F, 1e-6F);
    CHECK_FLOAT(SWAMP->speeds[3], 0.0F);
}

TEST(a_wave_springs_back)
{
    int i;

    create();
    SWAMP->offsets[2] = 10.0F;
    step(0, 1);
    CHECK_NEAR(SWAMP->speeds[2], -0.05F, 1e-6F);
    CHECK_NEAR(lent[0].model->points[2].y, 11.95F, 1e-5F);
    for (i = 0; i < 2000; i++) {
        step(0, 1);
    }
    CHECK_NEAR(lent[0].model->points[2].y, 2.0F, 1e-2F);
}

TEST(waves_wait_for_a_frame_and_not_for_knuckles)
{
    create();
    SWAMP->offsets[2] = 10.0F;
    frame_step = 1;
    step(0, 1);
    CHECK_FLOAT(SWAMP->offsets[2], 10.0F);
    CHECK_INT(domes, 0);
    frame_step = 0;
    character = CHARACTER_KNUCKLES;
    step(0, 1);
    CHECK_FLOAT(SWAMP->offsets[2], 10.0F);
    CHECK_INT(domes, 1);
    CHECK_INT(splashes, 2);
}

TEST(sixteen_ripples_spread_at_once)
{
    NJS_POINT3 pos = {0};
    int i;

    create();
    for (i = 0; i < 17; i++) {
        pos.x = (Float)i;
        swamp_ripple_add(&pos);
    }
    CHECK_FLOAT(SWAMP->ripples[15].pos.x, 15.0F);
    CHECK_FLOAT(SWAMP->ripples[0].pos.x, 0.0F);
    step(0, 199);
    CHECK(SWAMP->ripples[4].strength > 0.0F);
    step(0, 2);
    CHECK(!(SWAMP->ripples[4].strength > 0.0F));
    swamp_ripple_add(&pos);
    CHECK_FLOAT(SWAMP->ripples[0].pos.x, 16.0F);
    CHECK_FLOAT(SWAMP->ripples[0].radius, 0.0F);
    swamp_ripples = NULL;
    swamp_ripple_add(&pos);
}

TEST(they_sink_under_a_player_on_a_pad)
{
    create();
    record.ground_task = &ground;
    hero.pos.y = 11.1F;
    step(0, 5);
    CHECK_NEAR(lent[0].pos[1], -5.2F, 1e-5F);
    CHECK_NEAR(force.speed.y, -0.04F, 1e-5F);
    CHECK_INT(shakes, 0);
    hero.pos.y = 11.0F;
    step(0, 1);
    CHECK_INT(shakes, 1);
    life_gauge_health = 0.0F;
    step(0, 1);
    CHECK_FLOAT(lent[0].pos[1], -5.0F);
    CHECK_NEAR(force.speed.y, 0.24F, 1e-5F);
    life_gauge_health = 1.0F;
    record.ground_task = NULL;
    step(0, 1);
    CHECK_FLOAT(lent[0].pos[1], -5.0F);
    CHECK_FLOAT(force.speed.y, 0.0F);
}

TEST(a_splash_lands_each_step)
{
    create();
    step(0, 1);
    CHECK_AT(splash_at, -107.0F, 20.0F, -285.0F);
    roll = 0;
    rolls[0] = 0.0F;
    rolls[1] = 0.75F;
    step(0, 1);
    CHECK_AT(splash_at, -124.5F, 20.0F, -276.25F);
}

TEST(the_water_draws_once_it_shows)
{
    create();
    step(0, 1);
    CHECK_INT(domes, 1);
    CHECK_INT(waters, 0);
    waves_alpha = -0.5F;
    step(0, 1);
    CHECK_INT(waters, 1);
    CHECK_FLOAT(color.a, -0.5F);
    CHECK_FLOAT(water_y, 0.0F);
    /* a second picture shows a wave half a step on, and puts it back */
    SWAMP->offsets[0] = 3.0F;
    SWAMP->speeds[0] = 1.0F;
    SWAMP->offsets[1] = 9.0F; /* still, it isn't touched */
    frame_redrawing = TRUE;
    children[0].task.draw(&children[0].task);
    CHECK_FLOAT(water_y, 3.5F);
    CHECK_FLOAT(lent[0].model->points[0].y, 3.0F);
    CHECK_FLOAT(lent[0].model->points[1].y, 1.0F);
}

/* ---- the calm surface and the fade -------------------------------------- */

TEST(the_calm_surface_cycles_its_textures)
{
    int i;

    create();
    CHECK_PTR(calm_texlist.textures, chaos4_numa_textures);
    for (i = 0; i < 7; i++) {
        step(CALM, 1);
        CHECK_PTR(calm_texlist.textures, &chaos4_numa_textures[i % 3]);
        CHECK_INT(calms, i + 1);
    }
    frame_step = 1;
    step(CALM, 1);
    CHECK_INT(calms, 7);
    CHECK_PTR(calm_texlist.textures, &chaos4_numa_textures[0]);
    frame_step = 0;
    calm_alpha = -1.0F;
    step(CALM, 1);
    CHECK_INT(calms, 7);
}

static void check_fade(Bool to_waves)
{
    Float *from = to_waves ? &calm_alpha : &waves_alpha;
    Float *to = to_waves ? &waves_alpha : &calm_alpha;

    begin();
    swamp_fade(to_waves);
    calm_alpha = waves_alpha = -0.3F;
    step(0, 1);
    CHECK_FLOAT(*from, 0.0F);
    CHECK_FLOAT(*to, -1.0F);
    step(0, 8);
    CHECK_NEAR(*from, -0.16F, 1e-4F);
    CHECK_NEAR(*to, -1.0F + (8.0F * 0.7F / 15.0F), 1e-4F);
    step(0, 8);
    CHECK_NEAR(*from, -0.32F, 1e-4F);
    step(0, 8);
    CHECK_NEAR(*from, -0.32F - (8.0F * 0.7F / 15.0F), 1e-4F);
    CHECK_NEAR(*to, -1.0F + (16.0F * 0.7F / 15.0F) + 0.16F, 1e-4F);
    step(0, 8);
    CHECK_INT(killed, 0);
    CHECK(*from < -1.0F); /* it runs a step over */
    step(0, 1);
    CHECK_INT(killed, 1);
    CHECK_FLOAT(*from, -1.0F);
    CHECK_FLOAT(*to, 0.0F);
}

TEST(one_fades_into_the_other)
{
    check_fade(TRUE);
    check_fade(FALSE);
    begin();
    no_tasks = TRUE;
    swamp_fade(1);
    CHECK_INT(made, 0);
}

/* ---- the bottom --------------------------------------------------------- */

TEST(below_the_bottom_the_player_falls_out)
{
    begin();
    swamp_bottom_object.evalflags = 0xff;
    swamp_bottom_create();
    CHECK_INT(adds, 1);
    CHECK_INT(added_flags[0], BOTTOM_FLAGS);
    CHECK_INT((int)lent[0].evalflags,
              0xff & ~(int)(NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG));
    step(0, 1);
    CHECK_INT(falls, 0);
    hero.pos.y = -0.1F;
    step(0, 1);
    CHECK_INT(falls, 1);
    CHECK_INT(silences, 1);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(returned, 1);
    CHECK_PTR(children[0].task.extra, NULL);
}
