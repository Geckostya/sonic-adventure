/* modules/b_chaos4/pads.c: the lily pads' wobble, sinking and throws, and
 * the stalks beside them */
#include "check.h"

#include <ninja.h>

#include "b_chaos4/pads.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define PAD_OF(i) ((struct pad *)children[i].task.extra)
/* pads_create makes each place's pad and then its stalk */
#define STALK 1

struct swamp *swamp_current;

static NJS_MATRIX stack[16];
static struct task_work hero;
static struct player record;
static struct collision_work touch;
static struct swamp swamp;
static NJS_OBJECT waves;
static NJS_MODEL waves_model;
static NJS_POINT3 wave_points[3];
static Float offsets[3], speeds[3];
static Bool redrawing;
static int columns, ripples, sinks, lands, cleared, shakes, throws, trees,
    actions;
static NJS_VECTOR thrown;
static NJS_POINT3 pad_at, pad_x, stalk_at;
static Float stalk_frame;

void column_create(NJS_POINT3 *pos, NJS_VECTOR *speed)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    CHECK_PTR(speed, NULL);
    columns++;
}

void swamp_ripple_add(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &CHILD(0)->pos);
    ripples++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    if (se == 0x172) {
        sinks++;
    } else {
        CHECK_INT(se, 0x173);
        lands++;
    }
    return 0;
}

void vibration_start(int pad, int power, int freq, int time)
{
    CHECK_INT(pad, 0);
    CHECK_INT(power, 11);
    CHECK_INT(freq, 30);
    CHECK_INT(time, 1);
    shakes++;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &record;
}

void player_clear_speed(struct task_motion *motion, struct player *player)
{
    CHECK_PTR(motion, NULL);
    CHECK_PTR(player, &record);
    cleared++;
}

/* he faces a quarter turn round */
void player_turn_to_world(struct task_work *work, NJS_VECTOR *vector)
{
    Float x = vector->x;

    CHECK_PTR(work, &hero);
    vector->x = vector->z;
    vector->z = -x;
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    thrown.x = x;
    thrown.y = y;
    thrown.z = z;
    throws++;
}

int present_drawing(const struct task *task)
{
    CHECK_PTR(task, &children[STALK].task);
    return redrawing;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &pad_object);
    pad_at = placed(0.0F, 0.0F, 0.0F);
    pad_x = placed(1.0F, 0.0F, 0.0F);
    trees++;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, stalk_action);
    stalk_at = placed(0.0F, 0.0F, 0.0F);
    stalk_frame = frame;
    actions++;
}

static void begin(void)
{
    int i;

    children_begin();
    roll_all(0.5F);
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&swamp, 0, sizeof swamp);
    player_work[0] = &hero;
    for (i = 0; i < PADS; i++) {
        pad_places[i].x = 200.0F * (Float)i;
        pad_places[i].y = 20.0F;
        pad_places[i].z = 0.0F;
    }
    stalk_motion.nbFrame = 60;
    stalk_action->motion = &stalk_motion;
    swamp_current = NULL;
    pad_throw.x = -1.2F;
    pad_throw.y = 1.2F;
    pad_throw.z = 0.0F;
    pad_stood_on = 99;
    frame_step = 0;
    redrawing = FALSE;
    columns = ripples = sinks = lands = cleared = shakes = throws = trees =
        actions = 0;
}

/* the pads are made, and the first floats */
static void begin_floating(void)
{
    begin();
    pads_create();
    STEP_CHILD(0);
}

/* what the pad touches in its next steps */
static void meet(int kind, Uint16 hit, Uint16 touched)
{
    touch.kind = (Uint16)kind;
    children[0].shapes[0].hit = &touch;
    children[0].collision.flags = hit;
    CHILD(0)->flags = touched;
}

static void leave(void)
{
    children[0].shapes[0].hit = NULL;
    children[0].collision.flags = 0;
    CHILD(0)->flags = 0;
}

static void step(int child, int count)
{
    while (count-- > 0) {
        STEP_CHILD(child);
    }
}

/* ---- pads --------------------------------------------------------------- */

TEST(each_place_gets_a_pad_and_one_stalk)
{
    int i;

    begin();
    roll_all(0.999F); /* a known bug: a high roll was to give two */
    pads_create();
    CHECK_INT(made, 2 * PADS);
    for (i = 0; i < PADS; i++) {
        CHECK_AT(CHILD(2 * i)->pos, 200.0F * (Float)i, 22.0F, 0.0F);
        CHECK_INT(PAD_OF(2 * i)->index, i);
        CHECK_FLOAT(children[2 * i].collision.radius, 40.0F);
    }
    begin();
    no_tasks = TRUE;
    pads_create();
    CHECK_INT(made, 0);
}

TEST(a_pad_floats_level)
{
    begin_floating();
    CHECK_INT(CHILD(0)->mode, PAD_FLOAT);
    CHECK_INT(CHILD(0)->ang.y, 0x8000);
    step(0, 10);
    CHECK_FLOAT(CHILD(0)->pos.y, 22.0F);
    CHECK_INT(lands, 0);
    CHECK_INT(trees, 11);
    CHECK_INT(registered, 11);
    CHECK_AT(pad_x, -1.0F, 22.0F, 0.0F);
    frame_step = 1;
    step(0, 1);
    CHECK_INT(trees, 11);
    children[0].task.destructor(&children[0].task);
}

TEST(a_landing_wobbles_it)
{
    int i, top = 0;

    begin_floating();
    PAD_OF(0)->index = 7;
    meet(COLLISION_PLAYER, 0, COLLISION_TOUCHED);
    step(0, 1);
    CHECK_INT(pad_stood_on, 7);
    CHECK_INT(PAD_OF(0)->rider, 0);
    CHECK_INT(cleared, 1);
    CHECK_INT(lands, 1);
    CHECK_NEAR(PAD_OF(0)->wobble.x, 182.0F * 0.95F, 1e-2F);
    CHECK_INT(CHILD(0)->ang.x, 172);
    CHECK_INT(CHILD(0)->ang.z, 172);
    for (i = 0; i < 178; i++) {
        step(0, 1);
        top = CHILD(0)->ang.x > top ? CHILD(0)->ang.x : top;
    }
    CHECK_INT(lands, 1); /* he still stands on it */
    CHECK(top > 700 && top < 1500);
    CHECK(PAD_OF(0)->wobble_time == 1);
    step(0, 1);
    CHECK_INT(CHILD(0)->ang.x, 0);
    CHECK_INT(CHILD(0)->ang.z, 0);
    CHECK_FLOAT(PAD_OF(0)->wobble.x, 0.0F);
    CHECK_INT(CHILD(0)->ang.y, 0x8000);
    leave();
    step(0, 1);
    CHECK_INT(PAD_OF(0)->rider, NO_RIDER);
    meet(COLLISION_ITEM, 0, COLLISION_TOUCHED);
    step(0, 1);
    CHECK_INT(PAD_OF(0)->rider, NO_RIDER);
    CHECK_INT(lands, 1);
}

TEST(a_strike_sinks_it_and_it_comes_back)
{
    int count = 0;

    begin_floating();
    meet(COLLISION_ENEMY, COLLISION_HIT, 0);
    step(0, 1);
    leave();
    CHECK_INT(columns, 1);
    CHECK_INT(ripples, 1);
    CHECK_INT(sinks, 1);
    CHECK_INT(throws, 0);
    CHECK_NEAR(PAD_OF(0)->wobble.z, 910.0F * 0.95F, 1e-2F);
    CHECK_INT(CHILD(0)->mode, PAD_SINK);
    step(0, 180);
    CHECK_INT(CHILD(0)->mode, PAD_RISE);
    CHECK_NEAR(CHILD(0)->pos.y, 22.0F - 99.0F, 1e-2F);
    while (CHILD(0)->mode == PAD_RISE) {
        step(0, 1);
        CHECK(++count < 400);
    }
    CHECK_NEAR((Float)count, 310.0F, 1.0F);
    CHECK_FLOAT(CHILD(0)->pos.y, 22.0F);
    CHECK_INT(lands, 1);
}

TEST(only_an_enemy_strikes_it_and_only_afloat_does_it_answer)
{
    begin_floating();
    meet(COLLISION_ATTACK, COLLISION_HIT, 0);
    step(0, 1);
    CHECK_INT(CHILD(0)->mode, PAD_FLOAT);
    CHILD(0)->mode = PAD_RISE;
    CHILD(0)->pos.y = 0.0F;
    meet(COLLISION_ENEMY, COLLISION_HIT, 0);
    step(0, 1);
    CHECK_INT(CHILD(0)->mode, PAD_SINK);
    CHECK_INT(columns, 0);
    CHECK_INT(sinks, 0);
    CHECK_INT(PAD_VARS(CHILD(0))->timer, 180);
}

TEST(a_strike_throws_its_rider)
{
    begin_floating();
    meet(COLLISION_PLAYER, 0, COLLISION_TOUCHED);
    step(0, 1);
    meet(COLLISION_ENEMY, COLLISION_HIT, 0);
    step(0, 1);
    CHECK_INT(throws, 1);
    CHECK_INT(shakes, 1);
    CHECK_AT(thrown, 0.0F, 1.2F, 1.2F);
    /* the next throw turns this one's speed again */
    CHILD(0)->mode = PAD_FLOAT;
    PAD_OF(0)->rider = 0;
    step(0, 1);
    CHECK_INT(throws, 2);
    CHECK_AT(thrown, 1.2F, 1.2F, 0.0F);
}

/* ---- stalks ------------------------------------------------------------- */

TEST(a_stalk_stands_clear_of_every_pad)
{
    begin();
    pads_create();
    /* half a turn round its pad, halfway out */
    CHECK_AT(CHILD(STALK)->pos, 0.0F, 20.0F, -45.8F);
    CHECK_AT(CHILD(3)->pos, 200.0F, 20.0F, -45.8F);
    CHECK_INT(CHILD(STALK)->ang.y, 0x8000);
    begin();
    pad_places[1].x = 0.0F;
    pad_places[1].z = -85.0F; /* the first place tried is by this one */
    rolls[3] = 0.25F;
    rolls[4] = 0.1F;
    pads_create();
    CHECK_AT(CHILD(STALK)->pos, 41.8F, 20.0F, 0.0F);
}

TEST(a_stalk_rides_the_nearest_wave)
{
    begin();
    wave_points[0].x = 5000.0F;
    wave_points[1].x = 10.0F;
    wave_points[1].z = -40.0F;
    wave_points[1].y = 700.0F; /* its height doesn't count */
    wave_points[2].x = 20.0F;
    wave_points[2].z = -40.0F;
    waves_model.points = wave_points;
    waves_model.nbPoint = 3;
    waves.model = &waves_model;
    swamp.waves = &waves;
    swamp.offsets = offsets;
    swamp.speeds = speeds;
    offsets[1] = 3.0F;
    speeds[1] = 1.0F;
    swamp_current = &swamp;
    pads_create();
    CHECK_INT(STALK_VARS(CHILD(STALK))->point, 1);
    CHECK_INT(STALK_VARS(CHILD(2 * PADS - 1))->point, 0); /* too far off */
    step(STALK, 1);
    CHECK_AT(stalk_at, 0.0F, 23.0F, -45.8F);
    redrawing = TRUE;
    children[STALK].task.draw(&children[STALK].task);
    CHECK_AT(stalk_at, 0.0F, 22.5F, -45.8F);
    frame_step = 1;
    step(STALK, 1);
    CHECK_INT(actions, 2);
}

TEST(a_stalks_motion_starts_over_before_its_last_frame)
{
    int i;

    begin();
    pads_create();
    CHECK_FLOAT(STALK_VARS(CHILD(STALK))->frame, 60.0F);
    for (i = 0; i < 118; i++) {
        step(STALK, 1);
        CHECK_FLOAT(stalk_frame, (Float)i * 0.5F);
    }
    step(STALK, 1);
    CHECK_FLOAT(stalk_frame, 0.0F);
    CHECK_FLOAT(CHILD(STALK)->pos.y, 20.0F); /* without waves it stays */
}
