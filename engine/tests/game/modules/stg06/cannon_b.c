/* modules/stg06/cannon_b.c: the launcher's modes, its aim and recoil, and
 * the scripts that command it */
#include "check.h"

#include <ninja.h>

#include "stg06/cannon_b.c"

#define CHILD_HEAP_ALLOC
#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"
#include "modules/b_chaos0/reckon.h"

#include "modules/b_chaos0/placed.h"

#define GUN ((struct cannon_b_work *)CHILD(0))
#define NODES 9

static NJS_MATRIX stack[16];
static NJS_OBJECT nodes[NODES];
static NJS_MODEL models[NODES];
static struct sky_deck_target own, platform, stood;
static struct task_work platform_work;
static Bool leaves, editing, viewed, has_stood, slot_free, reached;
static int added, removed, freed, aims, turrets, shots, hits, knocks;
static int motions, model_count;
static struct cannon_b_command *queued;
static Float motion_frame;
static NJS_POINT3 fired_from, fired_at, node_at[NODES], node_side[NODES];
static NJS_VECTOR fired_speed;

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

void present_read(struct task *task, void *block, Uint32 bytes)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(block, GUN->barrel);
    CHECK_INT((int)bytes, 8);
}

void heap_free(void *block)
{
    CHECK_PTR(block, GUN->barrel);
    freed++;
}

struct sky_deck_target *sky_deck_target_add(struct task_work *work)
{
    memset(&own, 0, sizeof own);
    own.work = work;
    added++;
    return &own;
}

Bool sky_deck_target_remove(struct sky_deck_target *target)
{
    CHECK_PTR(target, &own);
    removed++;
    return TRUE;
}

struct sky_deck_target *sky_deck_target_find_stood_on(Sint8 unused)
{
    CHECK_INT(unused, GUN->id);
    return has_stood ? &stood : NULL;
}

struct sky_deck_target *sky_deck_target_find_masked(Sint8 group,
                                                    NJS_POINT3 *pos,
                                                    Float radius, Float height,
                                                    Sint8 state, Sint8 mask)
{
    CHECK_INT(group, TARGET_PLATFORM);
    CHECK_PTR(pos, &GUN->scl);
    CHECK_FLOAT(radius, 8.0F);
    CHECK_FLOAT(height, 16.0F);
    CHECK_INT(state, 0);
    CHECK_INT(mask, -2);
    return reached ? &platform : NULL;
}

struct sky_deck_target *sky_deck_target_find_id_masked(Sint8 group, Sint8 state,
                                                       Sint8 mask, Sint8 id)
{
    CHECK_INT(state, 0);
    CHECK_INT(mask, -2);
    if (group == TARGET_LAUNCHER) {
        return id == own.id ? &own : NULL;
    }
    CHECK_INT(group, TARGET_PLATFORM);
    return id == platform.id ? &platform : NULL;
}

Bool sky_deck_sequence_add(Bool (*step)(void *script, int index, Bool *keep),
                           void *script)
{
    CHECK(step == cannon_b_script_step);
    if (slot_free) {
        queued = script;
    }
    return slot_free;
}

struct task *sky_deck_shell_fire_at(NJS_POINT3 *pos, NJS_POINT3 *target,
                                    NJS_VECTOR *speed,
                                    struct sky_deck_target *entry,
                                    struct shell_spec *spec)
{
    CHECK_PTR(entry, &platform);
    CHECK_PTR(spec, &cannon_b_shell);
    fired_from = *pos;
    fired_at = *target;
    fired_speed = *speed;
    shots++;
    return NULL;
}

void sky_deck_knock_back(struct task_work *work)
{
    CHECK_PTR(work, &platform_work);
    knocks++;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(se, SE_CANNON_B_AIM);
    CHECK_INT(id + priority, 0);
    CHECK_INT(volume, 96);
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y);
    CHECK_FLOAT(z, GUN->pos.z);
    aims++;
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    (void)id;
    (void)x;
    (void)y;
    (void)z;
    CHECK_INT(se, SE_TURRET);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 2);
    turrets++;
    return 0;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    (void)x;
    (void)y;
    (void)z;
    CHECK_FLOAT(radius, 210.0F);
    return viewed;
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    CHECK_PTR(object, &cannon_b_object);
    CHECK_PTR(motion, &cannon_b_motion);
    motion_frame = frame;
    motions++;
}

void draw_model(NJS_MODEL *model)
{
    int i = model_count++ % NODES;

    CHECK_PTR(model, &models[i]);
    node_at[i] = placed(0.0F, 0.0F, 0.0F);
    node_side[i] = placed(0.0F, 1.0F, 0.0F);
}

/* the object's tree: the body, the base, the yaw node, then two sides and
 * the mount, which holds a barrel, its top and the other barrel */
static void grow(void)
{
    int i;

    memset(nodes, 0, sizeof nodes);
    for (i = 0; i < NODES; i++) {
        nodes[i].model = &models[i];
    }
    cannon_b_object.model = &models[0];
    cannon_b_object.child = &nodes[1];
    nodes[1].child = &nodes[2];
    nodes[2].child = &nodes[3];
    nodes[3].sibling = &nodes[4];
    nodes[4].sibling = &nodes[5];
    nodes[5].child = &nodes[6];
    nodes[6].sibling = &nodes[7];
    nodes[7].sibling = &nodes[8];
}

static void begin(int id)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    grow();
    memset(&platform, 0, sizeof platform);
    memset(&platform_work, 0, sizeof platform_work);
    memset(&stood, 0, sizeof stood);
    platform.work = &platform_work;
    platform.id = 2;
    platform_work.pos.x = 40.0F;
    platform_work.pos.y = 58.0F;
    stood.group = TARGET_PLATFORM;
    cannon_b_motion.nbFrame = 10;
    leaves = editing = viewed = has_stood = FALSE;
    slot_free = reached = TRUE;
    frame_step = 0;
    added = removed = freed = aims = turrets = shots = hits = knocks = 0;
    motions = model_count = 0;
    queued = NULL;
    task_create(TASK_WORK, 2, cannon_b_step);
    CHILD(0)->pos.y = 200.0F; /* it aims from 58 */
    CHILD(0)->scl.x = (Float)id;
    STEP_CHILD(0);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static int until_mode(int mode)
{
    int count = 0;

    while (GUN->mode != mode) {
        STEP_CHILD(0);
        CHECK(++count < 500);
    }
    return count;
}

/* ---- its life ------------------------------------------------------------ */

TEST(it_starts_closed_with_its_target)
{
    begin(3);
    CHECK_INT(GUN->mode, CANNON_B_CLOSED);
    CHECK_INT(children[0].collision.count, 2);
    CHECK_INT(added, 1);
    CHECK_INT(own.id, 3);
    CHECK_INT(own.group, TARGET_LAUNCHER);
    CHECK_PTR(own.work, CHILD(0));
    CHECK_FLOAT(GUN->barrel->recoil, 0.0F);
    CHECK_FLOAT(GUN->barrel->recoil_speed, 0.0F);
    CHECK_INT(GUN->barrel->pitch.whole, 0);
    run(3);
    CHECK_INT(registered, 3);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    begin(0);
    CHECK_INT(added, 0);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(removed, 0);
    CHECK_INT(freed, 1);
}

TEST(it_does_nothing_in_the_editor_or_as_it_leaves)
{
    begin(1);
    editing = TRUE;
    run(1);
    CHECK_INT(registered, 0);
    CHECK_INT(GUN->timer, 0);
    editing = FALSE;
    leaves = TRUE;
    run(1);
    CHECK_INT(registered, 0);
    leaves = FALSE;
    run(1);
    CHECK_INT(GUN->timer, 1);
    children_begin();
    leaves = TRUE;
    task_create(TASK_WORK, 2, cannon_b_step);
    run(1);
    CHECK(children[0].task.step == cannon_b_step);
}

/* ---- the scripts --------------------------------------------------------- */

TEST(four_launchers_queue_their_scripts)
{
    static const struct {
        int launcher, stood;
        struct cannon_b_command *script;
    } cases[] = {{1, 1, NULL},
                 {1, 2, cannon_b_script_1},
                 {1, 11, cannon_b_script_1},
                 {1, 12, NULL},
                 {6, 12, NULL},
                 {6, 13, cannon_b_script_6},
                 {7, 15, NULL},
                 {7, 16, cannon_b_script_7},
                 {8, 18, NULL},
                 {8, 19, cannon_b_script_8},
                 {2, 5, NULL},
                 {5, 11, NULL},
                 {0, 5, NULL}};
    size_t i;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        begin(cases[i].launcher);
        run(1);
        CHECK_PTR(queued, NULL);
        has_stood = TRUE;
        stood.id = (Sint8)cases[i].stood;
        stood.group = TARGET_CYLINDER;
        run(1);
        CHECK_PTR(queued, NULL);
        stood.group = TARGET_TALAP_1;
        slot_free = FALSE;
        run(1);
        CHECK_INT(own.queued, 0);
        slot_free = TRUE;
        run(1);
        CHECK_PTR(queued, cases[i].script);
        if (cases[i].script != NULL) {
            CHECK_INT(own.queued, 1);
            queued = NULL;
            run(5); /* once alone */
            CHECK_PTR(queued, NULL);
        }
    }
}

TEST(a_script_waits_on_its_launcher)
{
    static struct cannon_b_command script[] = {
        {COMMAND_OPEN, 6, 0},  {COMMAND_FIRE, 6, 2}, {COMMAND_FIRE, 6, 9},
        {COMMAND_CLOSE, 6, 0}, {COMMAND_OPEN, 4, 0}, {COMMAND_END, 0, 0}};
    Bool keep = TRUE;

    begin(6);
    CHECK_INT(cannon_b_script_step(script, 3, &keep), FALSE);
    CHECK_INT(cannon_b_script_step(script, 0, &keep), TRUE);
    CHECK_INT(GUN->mode, CANNON_B_OPENING);
    CHECK_INT(cannon_b_script_step(script, 0, &keep), FALSE);
    CHECK_INT(cannon_b_script_step(script, 1, &keep), FALSE);
    CHECK_INT(until_mode(CANNON_B_OPEN), 10);
    CHECK_INT(turrets, 10);
    CHECK_INT(cannon_b_script_step(script, 2, &keep), TRUE); /* no such one */
    CHECK_INT(GUN->mode, CANNON_B_OPEN);
    CHECK_INT(cannon_b_script_step(script, 1, &keep), TRUE);
    CHECK_INT(GUN->mode, CANNON_B_AIMING);
    CHECK_INT(aims, 1);
    CHECK_FLOAT(GUN->scl.x, 40.0F);
    CHECK_INT(cannon_b_script_step(script, 3, &keep), FALSE);
    CHECK_INT(cannon_b_script_step(script, 4, &keep), TRUE); /* nor this */
    CHECK_INT(keep, TRUE);
    CHECK_INT(cannon_b_script_step(script, 5, &keep), FALSE);
    CHECK_INT(keep, FALSE);
}

/* ---- the shot ------------------------------------------------------------ */

static void begin_open(void)
{
    begin(6);
    cannon_b_open(GUN);
    until_mode(CANNON_B_OPEN);
}

TEST(an_arc_carries_a_shell_to_its_end)
{
    static const struct {
        NJS_POINT3 end;
        Float x, y, z;
        int yaw;
        Float rise, run; /* the way the pitch points */
    } arcs[] = {
        {{40.0F, 0.0F, 0.0F}, 4.0F, 0.5F, 0.0F, 0x4000, 1.25F, 20.0F},
        {{0.0F, 30.0F, 80.0F}, 0.0F, 2.5F, 4.0F, 0, 31.25F, 100.0F},
        {{0.0F, 0.0F, -40.0F}, 0.0F, 0.5F, -4.0F, 0x8000, 1.25F, 20.0F},
        /* falling from the start */
        {{40.0F, -25.0F, 0.0F}, 4.0F, -2.0F, 0.0F, 0x4000, -2.0F, 4.0F}};
    NJS_POINT3 start = {0.0F, 0.0F, 0.0F};
    int i;

    for (i = 0; i < 4; i++) {
        NJS_POINT3 end = arcs[i].end;
        NJS_VECTOR speed;
        Angle pitch, yaw;

        CHECK_INT(cannon_b_aim(&start, &end, &speed, &pitch, &yaw), 1);
        CHECK_AT(speed, arcs[i].x, arcs[i].y, arcs[i].z);
        CHECK(angle_distance(yaw, arcs[i].yaw) <= 1);
        CHECK(angle_distance(pitch, -(int)(atan2f(arcs[i].rise, arcs[i].run) *
                                           32768.0F / 3.14159265F)) <= 1);
    }
}

TEST(its_muzzle_turns_with_the_barrel)
{
    Angle pitch = BARREL_TILT, yaw = 0;
    NJS_POINT3 muzzle;

    begin(6);
    GUN->pos.x = 5.0F;
    cannon_b_find_muzzle(&pitch, &yaw, &muzzle, GUN);
    CHECK_AT(muzzle, 5.0F, 200.0F - 212.0F, -6.03F);
    yaw = 0x4000;
    pitch = BARREL_TILT - 0x4000; /* level, ahead */
    cannon_b_find_muzzle(&pitch, &yaw, &muzzle, GUN);
    CHECK_AT(muzzle, 5.0F - 6.03F + 40.0F, 28.0F, 0.0F);
}

TEST(it_turns_to_its_platform_and_fires)
{
    int count = 0;

    begin_open();
    CHECK(cannon_b_fire(&platform_work.pos, GUN));
    CHECK(!cannon_b_fire(&platform_work.pos, GUN));
    run(1);
    CHECK_INT(GUN->barrel->yaw.half[0], 0x222);
    CHECK_INT(GUN->barrel->pitch.half[0], -0x222);
    run(1);
    CHECK_INT(GUN->barrel->yaw.half[0], 0x444);
    CHECK_NEAR((Float)GUN->barrel->pitch.half[0], -651.0F, 1.0F);
    count = until_mode(CANNON_B_OPEN);
    CHECK_INT(count, 30);
    CHECK_INT(shots, 1);
    CHECK_FLOAT(fired_at.x, 40.0F);
    CHECK_NEAR(fired_from.x, 33.68F, 0.05F);
    CHECK_NEAR(fired_from.y, 23.17F, 0.05F);
    CHECK_NEAR(fired_from.z, 0.0F, 0.05F);
    /* it aims again from the muzzle, 6.32 short of the end */
    CHECK_NEAR(fired_speed.x, 4.0F, 1e-3F);
    CHECK_NEAR(fired_speed.y, 22.1F, 0.3F);
    CHECK_NEAR(GUN->barrel->recoil, 10.725F, 1e-3F);
}

TEST(it_holds_its_fire_without_a_platform)
{
    begin_open();
    cannon_b_fire(&platform_work.pos, GUN);
    reached = FALSE;
    until_mode(CANNON_B_OPEN);
    CHECK_INT(shots, 0);
    CHECK_FLOAT(GUN->barrel->recoil, 0.0F);
    reached = TRUE;
    platform.id = 0;
    cannon_b_fire(&platform_work.pos, GUN);
    until_mode(CANNON_B_OPEN);
    CHECK_INT(shots, 0);
}

TEST(its_recoil_settles_before_the_next_shot)
{
    int count = 0;

    begin_open();
    cannon_b_fire(&platform_work.pos, GUN);
    until_mode(CANNON_B_OPEN);
    while (!cannon_b_fire(&platform_work.pos, GUN)) {
        CHECK(GUN->barrel->recoil >= 0.0F && GUN->barrel->recoil < 15.0F);
        run(1);
        CHECK(++count < 200);
    }
    CHECK(count > 5);
    CHECK_FLOAT(GUN->barrel->recoil, 0.0F);
    CHECK_INT(GUN->mode, CANNON_B_AIMING);
}

TEST(it_turns_home_and_closes)
{
    static const struct {
        int yaw, pitch, steps;
    } turns[] = {{0x4000, -651, 31}, {-0x4000, 0x1000, 31}, {0, 0, 0}};
    int i;

    for (i = 0; i < 3; i++) {
        begin_open();
        GUN->barrel->yaw.whole = turns[i].yaw;
        GUN->barrel->pitch.whole = turns[i].pitch;
        CHECK(cannon_b_close(GUN));
        CHECK(!cannon_b_close(GUN));
        /* the motion plays back once it is home */
        CHECK_INT(until_mode(CANNON_B_CLOSED), turns[i].steps + 10);
        CHECK_INT(GUN->barrel->yaw.half[0], 0);
        CHECK_INT(GUN->barrel->pitch.half[0], 0);
    }
}

static Bool take(NJS_POINT3 *pos, NJS_VECTOR *speed, struct task_work *work)
{
    CHECK_PTR(pos, &fired_at);
    CHECK_PTR(speed, &fired_speed);
    CHECK_PTR(work, &platform_work);
    hits++;
    return TRUE;
}

TEST(a_shell_that_arrives_hits_its_platform)
{
    begin(6);
    cannon_b_arrive(NULL, &fired_at, &fired_speed);
    cannon_b_arrive(&platform, &fired_at, &fired_speed);
    CHECK_INT(hits, 0);
    platform.hit = take;
    cannon_b_arrive(&platform, &fired_at, &fired_speed);
    CHECK_INT(hits, 1);
    CHECK_INT(knocks, 0);
    platform.state = TARGET_STOOD_ON;
    cannon_b_arrive(&platform, &fired_at, &fired_speed);
    CHECK_INT(knocks, 1);
    platform.work = NULL;
    cannon_b_arrive(&platform, &fired_at, &fired_speed);
    CHECK_INT(hits, 2);
}

/* ---- the drawing --------------------------------------------------------- */

static void show(void)
{
    children[0].task.draw(&children[0].task);
}

TEST(it_plays_its_motion_as_it_opens_and_closes)
{
    begin(6);
    show();
    CHECK_INT(motions, 0); /* out of view */
    viewed = TRUE;
    show();
    CHECK_FLOAT(motion_frame, 0.0F);
    GUN->mode = CANNON_B_OPENING;
    GUN->timer = 4;
    show();
    CHECK_FLOAT(motion_frame, 4.0F);
    GUN->timer = 10;
    show();
    CHECK_FLOAT(motion_frame, 9.0F);
    GUN->mode = CANNON_B_CLOSING;
    GUN->timer = 4;
    show();
    CHECK_FLOAT(motion_frame, 5.0F);
    GUN->timer = 10;
    show();
    CHECK_FLOAT(motion_frame, 0.0F);
    CHECK_INT(motions, 5);
    CHECK_INT(model_count, 0);
    GUN->barrel->pitch.whole = 1;
    show();
    CHECK_INT(model_count, NODES);
    leaves = TRUE;
    show();
    CHECK_INT(model_count, 2 * NODES);
    frame_step = 1;
    show();
    CHECK_INT(model_count, 2 * NODES);
}

TEST(open_it_draws_turned_to_its_barrel)
{
    begin(6);
    viewed = TRUE;
    GUN->mode = CANNON_B_OPEN;
    GUN->barrel->yaw.whole = 0x4000;
    GUN->barrel->pitch.whole = BARREL_TILT - 0x4000;
    show();
    CHECK_INT(model_count, NODES);
    CHECK_AT(node_at[0], 0.0F, 200.0F, 0.0F);
    CHECK_AT(node_at[2], 0.0F, 160.0F, 0.0F);
    CHECK_AT(node_at[3], 0.0F, 40.0F, 0.0F);
    CHECK_AT(node_side[3], 0.0F, 39.0F, 0.0F);
    CHECK_AT(node_side[4], 0.0F, 39.0F, 0.0F);
    CHECK_AT(node_at[5], 0.0F, 130.0F, 0.0F);
    CHECK_AT(node_at[6], 0.0F, 28.0F, 0.0F);
    CHECK_AT(node_side[6], -1.0F, 28.0F, 0.0F);
    CHECK_AT(node_at[7], 0.0F, 160.0F, 0.0F);
    CHECK_AT(node_at[8], -6.03F, 28.0F, 0.0F);
}
