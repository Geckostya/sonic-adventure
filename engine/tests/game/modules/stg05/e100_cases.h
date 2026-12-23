/* the cases E-103 and E-104 share: two E-100 series robots with the same
 * modes, but for the heights they fly at, the missiles they keep in flight
 * and E-104's second launcher. the test's file maps the names below to its
 * game's file before it includes this:
 *
 * ROBOT its struct, NAME(x) one of its functions, SPEED, WAIT, LAUNCHERS,
 * LAUNCH_DIRS, SMOKE_AT, TILT_SPEED and ACTIONS its members and table, START
 * its first step, FIRE, SHOT_SIDE and DOWN its modes, MISSILES its count of
 * missiles and MISSILE_LIMIT the most it keeps, CRUISE the height it flies
 * at, FLOOR a floor it stands on, HIGH_FLOOR one it takes off from as it
 * hangs at REST, SWEEP the camera's angle, ANIMAL what it frees, DOWN_SOUND,
 * TARGETS, SHAPES, JET, HEAD, TITLE and CAMERA_POINTS */
#ifndef TESTS_GAME_STG05_E100_CASES_H
#define TESTS_GAME_STG05_E100_CASES_H

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/playing.h"

#define ROBO (&children[0].task)
#define BODY CHILD(0)
#define RECORD ((struct ROBOT *)children[0].record.room)
#define REST (FLOOR + 14.0F)

enum {
    FLYING = 0x1,
    AIMING = 0x2,
    FALLS = 0x4,
    GUARDED = 0x8,
    SMOKES = 0x10,
    SPARKS = 0x20,
    GONE = 0x40,
    LANDED = 0x80
};

enum { INTRO, STAND, JUMP, RISE, FLY, LAND, HURT };

static NJS_MATRIX stack[16];
static NJS_MOTION motion_of_11 = {.nbFrame = 11};
static NJS_MOTION motion_of_41 = {.nbFrame = 41};
static NJS_MATERIAL flame_material;
static NJS_MODEL flame_model = {.mats = &flame_material};
static struct lockon_target target;
static struct task shot, hero_task;
static struct task_work shot_body;
static struct task_motion shot_motion;
static struct explosion_params blast;
static Bool shot_down, walled, editing, leaves;
static Float floor_y;
static NJS_VECTOR wall_push, missile_way;
static NJS_POINT3 hit_at, missile_from, animal_at, spark_at, smoke_from[2];
static int puffs, sparks, hovers, released, flames, shadows, robots, jets;
static NJS_POINT3 jet_at;
static void (*pose_node)(NJS_OBJECT *object);

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    (void)id;
    (void)priority;
    (void)volume;
    CHECK_FLOAT(x, BODY->pos.x);
    CHECK_FLOAT(y, BODY->pos.y);
    CHECK_FLOAT(z, BODY->pos.z);
    say("sound %x;", se);
    return 0;
}

struct task *player_get_task(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_task;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, ROBO);
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, ROBO);
    return leaves;
}

Bool e100_push_from_walls(NJS_POINT3 *pos, Float margin, Float *floor,
                          NJS_VECTOR *push)
{
    CHECK_PTR(pos, &BODY->pos);
    CHECK_FLOAT(margin, 5.0F);
    *floor = floor_y;
    *push = wall_push;
    return walled;
}

void e100_hover_dust(struct task_work *work, Float floor)
{
    CHECK_PTR(work, BODY);
    CHECK_NEAR(floor, floor_y, 1e-3F);
    hovers++;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(work, task->work);
    task->motion = &target.motion;
    return &target;
}

struct task *lockon_get_shot(struct task *lockon)
{
    CHECK_PTR(lockon, target.lockon);
    return shot_down ? &shot : NULL;
}

void lockon_release(struct task *task)
{
    CHECK_PTR(task, ROBO);
    say("release;");
}

void lockon_release_hit(struct task *task)
{
    CHECK_PTR(task, ROBO);
    released++;
}

void e102_hit_create(NJS_POINT3 *pos, Float depth)
{
    CHECK_FLOAT(depth, -15.0F);
    hit_at = *pos;
    say("hit;");
}

void lightning_create(NJS_POINT3 *pos, Float size)
{
    CHECK_FLOAT(size, 1.0F);
    spark_at = *pos;
    sparks++;
}

void dust_create_from(struct dust_params *params)
{
    smoke_from[puffs & 1] = params->pos;
    puffs++;
}

static void take_missile(NJS_POINT3 *pos, NJS_VECTOR *dir,
                         struct collision_work *source)
{
    CHECK_PTR(source, &children[0].collision);
    missile_from = *pos;
    missile_way = *dir;
    MISSILES++;
    say("missile %d;", (int)(pos - RECORD->LAUNCHERS));
}

void e100_explosion_create(struct explosion_params *params)
{
    blast = *params;
    say("blast;");
}

void camera_sweep_start(NJS_POINT3 *at, Angle ang, int steps)
{
    CHECK_PTR(at, &BODY->pos);
    CHECK_INT(ang, SWEEP);
    CHECK_INT(steps, 480);
    say("sweep;");
}

void camera_set_e103(struct task_work *work, NJS_POINT3 *points)
{
    CHECK_PTR(work, BODY);
    CHECK_PTR(points, CAMERA_POINTS);
    say("camera points;");
}

void camera_override_mode(Sint16 mode, Uint8 adjust)
{
    CHECK_INT(adjust, CAMERA_ADJUST_NONE);
    CHECK(mode == CAMERA_MODE_E103 || mode == CAMERA_MODE_CHAOS_STINIT);
    say(mode == CAMERA_MODE_E103 ? "camera;" : "camera swings;");
}

void camera_start_swing(struct task_work *work, Float height, Float distance,
                        int swing_steps)
{
    CHECK_PTR(work, BODY);
    CHECK_FLOAT(height, 0.0F);
    CHECK_FLOAT(distance, 30.0F);
    CHECK_INT(swing_steps, 240);
    say("swing;");
}

void boss_name_create(const char *text, int x, int y, int delay)
{
    CHECK_PTR(text, TITLE);
    CHECK_INT(x, -1);
    say("name %d %d;", y, delay);
}

void life_gauge_create(int x, int y, int units)
{
    CHECK_INT(x, 0);
    CHECK_INT(y, 0);
    say("gauge %d;", units);
}

void stream_request_music(int music)
{
    CHECK_INT(music, MUSIC_BOSSTRGT);
    say("music;");
}

struct task_work *animal_create_staying(Float x, Float y, Float z,
                                        void (*start)(struct task *task))
{
    CHECK_PTR(start, ANIMAL);
    animal_at.x = x;
    animal_at.y = y;
    animal_at.z = z;
    say("animal;");
    return NULL;
}

void time_stop(void)
{
    say("time off;");
}

void time_start(void)
{
    say("time on;");
}

void pad_enable(void)
{
    say("pads on;");
}

void pad_disable(void)
{
    say("pads off;");
}

/* each node lies its number up y */
static Bool node_matrix(Uint32 node, NJS_MATRIX *out)
{
    njUnitMatrix(out);
    (*out)[13] = (Float)node;
    return TRUE;
}

Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, &_unit_matrix_);
    CHECK_PTR(action, RECORD->motion.state == MOTION_BLENDING
                          ? &blending
                          : ACTIONS[RECORD->motion.current].action);
    CHECK_FLOAT(frame, RECORD->motion.frame);
    CHECK_INT(node, 45);
    return node_matrix(node, out);
}

Bool pose_get_matrix(Uint32 node, NJS_MATRIX *out)
{
    return node_matrix(node, out);
}

Float shadow_draw(struct task_work *work, Float size)
{
    CHECK_PTR(work, BODY);
    CHECK_FLOAT(size, 2.0F);
    shadows++;
    return 0.0F;
}

void njSetMotionCallback(void (*func)(NJS_OBJECT *object))
{
    pose_node = func;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    NJS_MATRIX before, after;
    NJS_OBJECT other;

    CHECK(action != NULL);
    CHECK_FLOAT(frame, RECORD->motion.frame);
    CHECK(pose_node != NULL);
    robots++;
    /* only the head turns, by the robot's aim about y */
    njPushMatrix(NULL);
    njGetMatrix(&before);
    pose_node(&other);
    njGetMatrix(&after);
    CHECK_MEM(&after, &before, sizeof after);
    pose_node(&HEAD);
    njGetMatrix(&after);
    njSetMatrix(NULL, &before);
    njRotateY(NULL, RECORD->aim);
    njGetMatrix(&before);
    CHECK_MEM(&after, &before, sizeof after);
    njPopMatrix(1);
}

void draw_tree(NJS_OBJECT *object)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    CHECK_PTR(object, &JET);
    njCalcPoint(NULL, &origin, &jet_at);
    jets++;
}

void njSimpleDrawObject(NJS_OBJECT *object)
{
    CHECK_INT(object->model->mats->attr_texId, 8 + ((RECORD->ticks >> 1) & 3));
    flames++;
}

/* ---- the fight ----------------------------------------------------------- */

static void step_robo(void)
{
    ROBO->step(ROBO);
    BODY->flags &= ~COLLISION_DAMAGED;
}

static int until_mode(int mode)
{
    int steps = 0;

    while (BODY->mode != mode) {
        step_robo();
        CHECK(++steps < 3000);
    }
    return steps;
}

static int until(int submode)
{
    int steps = 0;

    while (BODY->submode != submode) {
        step_robo();
        CHECK(++steps < 3000);
    }
    return steps;
}

static void begin_new(void)
{
    int i;

    fight_begin();
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(&target, 0, sizeof target);
    memset(&shot_body, 0, sizeof shot_body);
    memset(&shot_motion, 0, sizeof shot_motion);
    shot.work = &shot_body;
    shot.motion = &shot_motion;
    hero_task.work = &hero;
    for (i = 0; i < 9; i++) {
        ACTIONS[i].action->motion =
            i == 5 || i == 6 || i == 7 ? &motion_of_41 : &motion_of_11;
    }
    e102_flame->model = &flame_model;
    frame_step = 0;
    floor_y = FLOOR;
    walled = shot_down = editing = leaves = FALSE;
    memset(&wall_push, 0, sizeof wall_push);
    puffs = sparks = hovers = released = flames = shadows = robots = jets = 0;
    freed_motions = 0;
    camera_swing_done = 0;
    MISSILES = 9; /* left from the fight before */
    task_create(TASK_WORK, 1, START);
    BODY->pos.y = REST;
    hero.pos.x = -200.0F; /* ahead of it, as it faces at first */
    hero.pos.y = REST;
    hero.flags = PLAYER_ON_GROUND;
}

static void begin(void)
{
    begin_new();
    ROBO->step(ROBO);
    CHECK(ROBO->step != START);
}

/* on the floor, and mode's first step not yet run */
static void begin_in(int mode)
{
    begin();
    BODY->mode = RECORD->next_mode = mode;
    BODY->submode = 0;
    RECORD->flags = FALLS | LANDED;
    RECORD->height = 0.0F;
    RECORD->ground = REST;
    RECORD->WAIT = 60;
    MISSILES = 0;
    fight_log[0] = 0;
}

static void hit(void)
{
    BODY->flags |= COLLISION_DAMAGED;
}

static int guard(void)
{
    return children[0].shapes[0].levels & SHAPE_GUARD;
}

/* ---- its start and its intro -----------------------------------------------
 */

TEST(it_starts_with_its_health_and_camera)
{
    begin_new();
    BODY->ang.x = 5;
    BODY->ang.y = 6;
    BODY->ang.z = 7;
    ROBO->step(ROBO);
    CHECK_LOG("camera points;");
    CHECK_FLOAT(life_gauge_health, 5.0F);
    CHECK_FLOAT(RECORD->health, 5.0F);
    CHECK_INT(BODY->ang.x, 0);
    CHECK_INT(BODY->ang.y, 6);
    CHECK_INT(BODY->ang.z, 0);
    CHECK_INT(RECORD->target, 1);
    CHECK_INT(children[0].collision.count, 2);
    CHECK_INT(children[0].collision.kind, COLLISION_ENEMY);
    CHECK_INT(registered, 0);
}

TEST(the_set_editor_makes_it_once_and_draws_it)
{
    begin_new();
    editing = TRUE;
    ROBO->step(ROBO);
    CHECK_PTR(ROBO->step, START);
    CHECK_INT(records, 1);
    CHECK_INT(robots, 1);
    ROBO->step(ROBO);
    CHECK_INT(records, 1);
    CHECK_INT(robots, 2);
    CHECK_LOG("");
}

TEST(its_intro_waits_for_a_player_who_stands_near)
{
    int i;

    begin();
    fight_log[0] = 0;
    step_robo();
    CHECK_INT(MISSILES, 0);
    CHECK_INT(guard(), GUARD(3));
    for (i = 0; i < 5; i++) {
        hit(); /* it can't be hurt yet */
        step_robo();
    }
    hero.pos.x = -149.9F;
    hero.flags = 0; /* in the air */
    step_robo();
    hero.pos.x = -150.0F;
    hero.flags = PLAYER_ON_GROUND;
    step_robo();
    CHECK_INT(BODY->submode, 1);
    CHECK_INT(released, 8);
    CHECK_FLOAT(RECORD->health, 5.0F);
    fight_log[0] = 0;
    hero.pos.x = -149.9F;
    step_robo();
    CHECK_LOG("time off;pads off;swing;camera swings;name 240 120;music;");
    for (i = 0; i < 50; i++) {
        step_robo();
    }
    CHECK_LOG("");
    camera_swing_done = 1;
    step_robo();
    CHECK_LOG("time on;pads on;gauge 5;camera;");
    CHECK_INT(BODY->mode, FIRE);
    CHECK_INT(BODY->submode, 0);
    CHECK_INT(guard(), GUARD(2));
    CHECK(RECORD->flags & FALLS);
}

TEST(out_of_range_in_its_intro_it_ends)
{
    begin();
    step_robo();
    step_robo();
    leaves = TRUE;
    step_robo();
    CHECK_INT(killed, 1);
    begin_in(STAND);
    leaves = TRUE; /* in the fight it stays */
    step_robo();
    CHECK_INT(killed, 0);
}

/* ---- how it moves
 * ------------------------------------------------------------ */

TEST(it_falls_to_the_floor_and_lands_once)
{
    begin_in(STAND);
    BODY->pos.y = REST + 1.0F;
    RECORD->flags = FALLS;
    step_robo();
    CHECK_NEAR(RECORD->SPEED.y, -0.05F, 1e-5F);
    CHECK_NEAR(BODY->pos.y, REST + 0.95F, 1e-3F);
    CHECK_LOG("camera;");
    while (!(RECORD->flags & LANDED)) {
        step_robo();
    }
    CHECK_FLOAT(BODY->pos.y, REST);
    CHECK_FLOAT(RECORD->SPEED.y, 0.0F);
    CHECK_LOG("sound 311;");
    step_robo();
    step_robo();
    CHECK_LOG("");
    CHECK(RECORD->flags & LANDED);
}

TEST(a_wall_pushes_it_out_and_turns_it_back)
{
    begin_in(STAND);
    walled = TRUE;
    wall_push.x = 3.0F;
    wall_push.y = 2.0F;
    wall_push.z = -4.0F;
    RECORD->SPEED.x = -2.0F;
    RECORD->SPEED.z = 1.0F;
    step_robo();
    CHECK_NEAR(BODY->pos.x, 5.0F, 1e-4F);
    CHECK_NEAR(BODY->pos.y, REST + 1.95F, 1e-3F);
    CHECK_NEAR(BODY->pos.z, -5.0F, 1e-4F);
    CHECK_NEAR(RECORD->SPEED.x, 1.9F, 1e-4F);
    CHECK_NEAR(RECORD->SPEED.z, -0.95F, 1e-4F);
    CHECK_NEAR(RECORD->height, 2.0F, 1e-3F);
}

TEST(it_slows_across_and_stops)
{
    begin_in(STAND);
    RECORD->SPEED.x = 0.053F; /* 0.05035 left */
    RECORD->SPEED.z = -0.052F; /* 0.0494 left */
    step_robo();
    CHECK_NEAR(RECORD->SPEED.x, 0.05035F, 1e-5F);
    CHECK_FLOAT(RECORD->SPEED.z, 0.0F);
    step_robo();
    CHECK_FLOAT(RECORD->SPEED.x, 0.0F);
}

TEST(its_head_turns_toward_player_0_and_back)
{
    int i;

    begin_in(STAND);
    hero.pos.x = 0.0F;
    hero.pos.z = -200.0F;
    step_robo(); /* it aims from here */
    CHECK_INT(RECORD->aim, 0);
    step_robo();
    CHECK_INT(abs(RECORD->aim), NJM_DEG_ANG(2.5));
    for (i = 0; i < 60; i++) {
        RECORD->WAIT = 60;
        MISSILES = MISSILE_LIMIT;
        step_robo();
    }
    CHECK_NEAR((Uint16)RECORD->aim, 0xc000, 2);
    BODY->ang.y = 0x1000; /* its body's turn is the head's too */
    for (i = 0; i < 60; i++) {
        RECORD->WAIT = 60;
        step_robo();
    }
    CHECK_NEAR((Uint16)RECORD->aim, 0xb000, 2);
    RECORD->flags &= ~AIMING;
    for (i = 0; i < 60; i++) {
        RECORD->WAIT = 60;
        step_robo();
    }
    CHECK_INT((Uint16)RECORD->aim, 0);
}

TEST(its_tilt_springs_back_to_level)
{
    int i;

    begin_in(STAND);
    BODY->ang.x = 0x1000;
    step_robo();
    CHECK_INT(RECORD->TILT_SPEED, -NJM_DEG_ANG(1));
    CHECK_INT(BODY->ang.x, 0x1000 - NJM_DEG_ANG(1));
    step_robo();
    CHECK_NEAR((Float)RECORD->TILT_SPEED, -NJM_DEG_ANG(1) * 1.8F, 1.0F);
    for (i = 0; i < 200; i++) {
        RECORD->WAIT = 60;
        step_robo();
    }
    CHECK_INT(BODY->ang.x, 0);
    CHECK_INT(RECORD->TILT_SPEED, 0);
    BODY->ang.x = -80; /* near enough, it stops at once */
    step_robo();
    CHECK_INT(BODY->ang.x, 0);
}

/* ---- it stands
 * ------------------------------------------------------------------ */

TEST(standing_it_fires_soon_while_no_missile_flies)
{
    begin_in(STAND);
    step_robo();
    CHECK_LOG("camera;");
    CHECK(RECORD->flags & AIMING);
    step_robo();
    CHECK_INT(RECORD->WAIT, 10);
    CHECK_INT(until_mode(FIRE), 11);
    CHECK_INT(RECORD->WAIT, 60);
}

TEST(standing_it_waits_on_its_missiles)
{
    begin_in(STAND);
    MISSILES = MISSILE_LIMIT - 1;
    CHECK_INT(until_mode(FIRE), 1 + 61);
    begin_in(STAND);
    MISSILES = MISSILE_LIMIT;
    CHECK_INT(until_mode(JUMP), 1 + 61);
    CHECK_INT(RECORD->WAIT, 60);
}

TEST(standing_it_jumps_from_a_player_near)
{
    begin_in(STAND);
    hero.pos.x = -60.0F;
    step_robo();
    step_robo();
    CHECK_INT(BODY->mode, STAND);
    hero.pos.x = -59.9F;
    step_robo();
    CHECK_INT(BODY->mode, JUMP);
}

TEST(standing_with_no_floor_it_lands)
{
    begin_in(STAND);
    step_robo();
    BODY->pos.y = REST + 9.9F;
    step_robo();
    CHECK_INT(BODY->mode, STAND);
    BODY->pos.y = REST + 10.2F;
    RECORD->SPEED.y = 0.0F;
    step_robo();
    CHECK_INT(BODY->mode, LAND);
}

TEST(over_a_far_floor_it_takes_off)
{
    begin_in(STAND);
    step_robo();
    floor_y = HIGH_FLOOR + 0.5F;
    step_robo();
    CHECK(BODY->mode != RISE);
    begin_in(STAND);
    step_robo();
    floor_y = HIGH_FLOOR;
    step_robo();
    CHECK_INT(BODY->mode, RISE);
    CHECK(RECORD->target == 2); /* the next, at an even roll */
    CHECK_INT(RECORD->WAIT, 60);
}

/* ---- it jumps, rises, flies and lands
 * ----------------------------------------- */

TEST(its_next_target_is_never_the_one_it_is_at)
{
    static const int cases[][3] = {{0, 0, 1}, {0, 1, 2}, {1, 0, 2},
                                   {1, 1, 0}, {2, 0, 0}, {2, 1, 1}};
    int i;

    begin();
    for (i = 0; i < 6; i++) {
        RECORD->target = cases[i][0];
        roll_all(cases[i][1] ? 1.0F / 32768.0F : 0.0F);
        CHECK_INT(NAME(next_target)(ROBO), cases[i][2]);
        CHECK_INT(RECORD->target, cases[i][2]);
    }
}

TEST(a_jump_leaps_and_flies_at_its_top)
{
    int steps;

    begin_in(JUMP);
    RECORD->flags |= AIMING;
    BODY->ang.x = 0x800;
    step_robo();
    CHECK(!(RECORD->flags & AIMING));
    until(2);
    CHECK_INT(BODY->ang.x, 0);
    CHECK_LOG("");
    step_robo();
    CHECK_LOG("sound 30f;");
    CHECK_FLOAT(RECORD->SPEED.y, 2.0F);
    CHECK_INT(RECORD->target, 2);
    steps = until_mode(FLY);
    CHECK(steps >= 40);
    CHECK(steps <= 41);
    CHECK(BODY->pos.y > REST + 38.0F);
}

TEST(it_climbs_guarded_to_the_height_it_flies_at)
{
    begin_in(RISE);
    BODY->ang.y = 0;
    step_robo();
    CHECK(RECORD->flags & FLYING);
    CHECK(RECORD->flags & GUARDED);
    CHECK_INT(guard(), GUARD(3));
    CHECK_INT(flames, 1);
    step_robo();
    CHECK_INT(abs((Sint16)BODY->ang.y), NJM_DEG_ANG(5));
    CHECK_NEAR(RECORD->SPEED.y, 0.1F, 1e-5F);
    until_mode(FLY);
    CHECK(BODY->pos.y >= CRUISE);
    CHECK(BODY->pos.y < CRUISE + 1.0F);
    CHECK(RECORD->SPEED.y < 0.86F);
    CHECK(whirls > 10);
    CHECK_INT(hovers, whirls + 1);
    CHECK_INT(guard(), GUARD(2));
    CHECK(!(RECORD->flags & (FLYING | GUARDED)));
}

/* in the air at the height it flies at, 200 short of its target along x */
static void begin_flight(void)
{
    begin_in(FLY);
    RECORD->target = 0;
    BODY->pos = TARGETS[0];
    BODY->pos.x += 200.0F;
    BODY->pos.y = CRUISE + 30.0F;
    RECORD->flags = 0;
    step_robo();
}

TEST(it_flies_tilted_to_its_target_and_lands)
{
    int steps;

    begin_flight();
    CHECK(RECORD->flags & FLYING);
    CHECK_INT(guard(), GUARD(3));
    RECORD->SPEED.y = 1.0F;
    step_robo();
    CHECK_INT(BODY->ang.x, NJM_DEG_ANG(3));
    CHECK_NEAR(RECORD->SPEED.x, -0.15F, 1e-4F);
    CHECK_NEAR(RECORD->SPEED.y, 0.95F, 1e-4F);
    RECORD->SPEED.y = -1.0F;
    step_robo();
    CHECK_FLOAT(RECORD->SPEED.y, 0.0F); /* it never sinks as it flies */
    for (steps = 0; steps < 60; steps++) {
        step_robo();
        CHECK(BODY->ang.x <= NJM_DEG_ANG(43));
    }
    CHECK(BODY->ang.x > NJM_DEG_ANG(36));
    CHECK(BODY->mode == FLY);
    until_mode(LAND);
    CHECK(BODY->pos.x - TARGETS[0].x <= 30.0F);
    CHECK(BODY->pos.x - TARGETS[0].x > 24.0F);
    CHECK(!(RECORD->flags & (FLYING | GUARDED)));
}

TEST(flying_low_it_lands)
{
    begin_flight();
    floor_y = BODY->pos.y - 14.0F - 10.5F;
    step_robo();
    CHECK_INT(BODY->mode, FLY);
    RECORD->SPEED.x = -10.0F;
    floor_y = BODY->pos.y - 14.0F - 9.5F;
    step_robo();
    CHECK_INT(BODY->mode, LAND);
    /* its drag, its thrust, then the landing's */
    CHECK_NEAR(RECORD->SPEED.x, (-9.5F - 0.15F) * 0.6F, 1e-3F);
}

TEST(flying_below_its_height_over_a_far_floor_it_climbs)
{
    begin_flight();
    floor_y = HIGH_FLOOR;
    BODY->pos.y = CRUISE;
    RECORD->SPEED.y = 0.0F;
    step_robo();
    CHECK_INT(BODY->mode, FLY);
    BODY->pos.y = CRUISE - 0.5F;
    step_robo();
    CHECK_INT(BODY->mode, RISE);
}

TEST(landing_it_turns_to_player_0_and_fires)
{
    begin_in(LAND);
    BODY->pos.y = REST + 20.0F;
    RECORD->flags = FALLS;
    hero.pos.x = 0.0F;
    hero.pos.z = -200.0F;
    step_robo();
    CHECK_INT(BODY->ang.y, 0);
    step_robo();
    CHECK_INT(abs((Sint16)BODY->ang.y), NJM_DEG_ANG(6.5));
    until(2);
    CHECK_FLOAT(BODY->pos.y, REST);
    CHECK_NEAR((Uint16)BODY->ang.y, 0xc000, 2);
    CHECK_LOG("sound 311;");
    until_mode(FIRE);
    CHECK_INT(RECORD->motion.current, 0);
    CHECK_INT(whirls, 0);
    CHECK(hovers > 20);
}

/* ---- its shots
 * -------------------------------------------------------------------- */

TEST(it_stops_turns_and_fires_a_missile)
{
    begin_in(FIRE);
    RECORD->SPEED.x = 3.0F;
    hero.pos.x = BODY->pos.x + 0.0F;
    hero.pos.z = -200.0F;
    step_robo();
    CHECK_FLOAT(RECORD->SPEED.x, 0.0F);
    until(2);
    CHECK_INT(BODY->ang.y, 0);
    step_robo();
    CHECK_INT(abs((Sint16)BODY->ang.y), NJM_DEG_ANG(4));
    CHECK_LOG("");
    until(3);
    CHECK_LOG("missile 1;sound 99;");
    CHECK(RECORD->motion.frame >= 35.0F);
    CHECK_NEAR(missile_way.x, 0.0F, 0.02F); /* the way it faces */
    CHECK_NEAR(missile_way.z, -1.0F, 0.02F);
    CHECK_NEAR(missile_from.y, BODY->pos.y + 36.0F, 0.01F);
    CHECK_NEAR(missile_from.z, 3.0F, 0.1F);
    RECORD->WAIT = 5;
    until_mode(SHOT_SIDE);
    CHECK_INT(RECORD->WAIT, 60);
}

TEST(with_its_missiles_flying_it_stands_instead)
{
    begin_in(FIRE);
    MISSILES = MISSILE_LIMIT;
    step_robo();
    CHECK_INT(BODY->mode, STAND);
    CHECK_LOG("");
}

TEST(a_shot_done_it_jumps_from_a_player_near_or_by_chance)
{
    static const struct {
        Float x, chance;
        Bool jumps;
    } cases[] = {{-119.0F, 0.9F, TRUE},
                 {-120.0F, 0.9F, FALSE},
                 {-200.0F, ODDS - 0.01F, TRUE},
                 {-200.0F, ODDS + 0.01F, FALSE}};
    int i;

    for (i = 0; i < 4; i++) {
        begin_in(FIRE);
        BODY->pos.x = 0.0F;
        hero.pos.x = cases[i].x;
        roll_all(cases[i].chance);
        while (BODY->mode == FIRE) {
            step_robo();
        }
        CHECK_INT(BODY->mode, cases[i].jumps ? JUMP : SHOT_SIDE);
    }
}

/* ---- its hits
 * ---------------------------------------------------------------------- */

TEST(a_shot_hurts_it_and_knocks_it_back)
{
    begin_in(STAND);
    step_robo();
    fight_log[0] = 0;
    shot_down = TRUE;
    shot_body.pos.x = -5.0F;
    shot_motion.speed.x = 10.0F;
    shot_motion.speed.y = 5.0F;
    shot_motion.speed.z = -20.0F;
    hit();
    step_robo();
    CHECK_LOG("sound 9b;hit;release;");
    CHECK_FLOAT(hit_at.x, -5.0F);
    CHECK_FLOAT(RECORD->health, 4.0F);
    CHECK_FLOAT(life_gauge_health, 4.0F);
    CHECK_INT(BODY->mode, HURT);
    CHECK_NEAR(RECORD->SPEED.x, 2.85F, 1e-4F); /* it has moved once */
    CHECK_NEAR(RECORD->SPEED.y, 1.45F, 1e-4F);
    CHECK_NEAR(RECORD->SPEED.z, -5.7F, 1e-4F);
    CHECK(RECORD->flags & GUARDED);
    released = 0;
    hit();
    step_robo(); /* guarded, it lets the lock-on go */
    CHECK_FLOAT(RECORD->health, 4.0F);
    CHECK_INT(released, 1);
    CHECK_INT(guard(), GUARD(3));
    CHECK(!(RECORD->flags & (SMOKES | SPARKS)));
    /* a hit with no shot is at its own place, and doesn't move it */
    begin_in(STAND);
    BODY->pos.x = 7.0F;
    RECORD->SPEED.x = 3.0F;
    hit();
    step_robo();
    CHECK_FLOAT(hit_at.x, BODY->pos.x);
    CHECK_FLOAT(RECORD->SPEED.x, 0.0F);
}

TEST(a_hurt_done_it_stands_or_fires)
{
    begin_in(HURT);
    hero.pos.x = -119.0F;
    until_mode(STAND);
    CHECK_INT(guard(), GUARD(2));
    CHECK(!(RECORD->flags & GUARDED));
    begin_in(HURT);
    hero.pos.x = -120.0F;
    until_mode(FIRE);
}

TEST(hurt_over_a_far_floor_it_takes_off_midway)
{
    begin_in(HURT);
    until(2);
    RECORD->flags = GUARDED; /* it doesn't fall */
    floor_y = HIGH_FLOOR;
    while (BODY->mode == HURT) {
        CHECK(RECORD->motion.frame < 25.5F);
        step_robo();
    }
    CHECK_INT(BODY->mode, RISE);
    CHECK(RECORD->motion.frame >= 25.0F);
}

TEST(worn_down_it_smokes_then_sparks)
{
    static const struct {
        Float health;
        Uint32 flags;
    } cases[] = {{3.0F, 0}, {2.0F, SMOKES}, {1.0F, SMOKES | SPARKS}};
    int i;

    for (i = 0; i < 3; i++) {
        begin_in(HURT);
        RECORD->health = cases[i].health;
        step_robo();
        CHECK_INT(RECORD->flags & (SMOKES | SPARKS), cases[i].flags);
        puffs = 0;
        step_robo();
        CHECK_INT(puffs, cases[i].flags & SMOKES ? 2 : 0);
    }
    /* from its two smoke nodes */
    CHECK_NEAR(smoke_from[0].y, BODY->pos.y + 40.0F, 0.1F);
    CHECK_NEAR(smoke_from[1].y, BODY->pos.y + 31.0F, 0.1F);
}

TEST(its_sparks_start_by_chance_every_90_steps)
{
    int i;

    begin_in(STAND);
    RECORD->flags |= SPARKS;
    RECORD->ticks = 88;
    MISSILES = MISSILE_LIMIT;
    roll_all(0.49F);
    step_robo();
    CHECK_INT(made, 1);
    step_robo();
    CHECK_INT(made, 2);
    CHECK_LOG("camera;sound 9c;");
    RECORD->ticks = 89;
    roll_all(0.5F);
    step_robo();
    CHECK_INT(made, 2);
    no_tasks = TRUE;
    RECORD->ticks = 89;
    roll_all(0.0F);
    step_robo();
    CHECK_LOG("");
    /* the spark flashes about the core for 59 steps, by chance */
    roll_all(0.0F);
    STEP_CHILD(1);
    CHECK_INT(sparks, 1);
    CHECK_NEAR(spark_at.x, RECORD->core.x - 5.0F, 1e-3F);
    CHECK_NEAR(spark_at.y, RECORD->core.y - 5.0F, 1e-3F);
    frame_step = 1;
    STEP_CHILD(1);
    CHECK_INT(sparks, 1);
    frame_step = 0;
    roll_all(0.5F);
    STEP_CHILD(1);
    CHECK_INT(sparks, 1);
    roll_all(0.0F);
    for (i = 3; i < 59; i++) {
        STEP_CHILD(1);
    }
    CHECK_INT(sparks, 57);
    CHECK_INT(killed, 0);
    STEP_CHILD(1);
    CHECK_INT(killed, 1);
    CHECK_INT(sparks, 57);
}

/* ---- its end
 * ------------------------------------------------------------------------- */

TEST(its_last_hit_brings_it_down_and_clears_the_stage)
{
    begin_in(STAND);
    step_robo();
    RECORD->health = 1.0F;
    fight_log[0] = 0;
    roll_all(0.9F);
    hit();
    step_robo();
    CHECK_INT(BODY->mode, DOWN);
    CHECK_LOG("sound 9b;hit;release;");
    CHECK_FLOAT(life_gauge_health, 0.0F);
    step_robo();
    CHECK_INT(MISSILES, -1); /* they burst */
    CHECK_LOG("time off;pads off;");
    CHECK_INT(RECORD->flags & (SMOKES | SPARKS | AIMING), SMOKES | SPARKS);
    until(2);
    step_robo();
    RECORD->flags &= ~LANDED;
    BODY->pos.y += 5.0F; /* off the floor it waits */
    step_robo();
    CHECK_INT(RECORD->ticks, 0);
    CHECK(until(3) >= 120);
    CHECK(!(RECORD->flags & (SMOKES | SPARKS)));
    until(4);
    fight_log[0] = 0;
    step_robo();
    CHECK_LOG("sweep;blast;");
    CHECK_PTR(blast.pos, &RECORD->core);
    CHECK_INT(blast.flags, 0);
    CHECK_INT(blast.ray_start, 0);
    CHECK_INT(blast.ray_end, 480);
    CHECK_FLOAT(blast.ray_length, 100.0F);
    CHECK_INT(blast.ray_turn, 91);
    CHECK_INT(blast.grow_start, 100);
    CHECK_INT(blast.grow_end, 200);
    CHECK_INT(blast.fade_start, 480);
    CHECK_INT(blast.fade_end, 510);
    CHECK_FLOAT(blast.radius, 60.0F);
    CHECK_INT(until(6), 480);
    CHECK_LOG("animal;");
    CHECK_FLOAT(animal_at.y, RECORD->core.y);
    CHECK(RECORD->flags & GONE);
    robots = shadows = 0;
    CHECK_INT(until(7), 200);
    CHECK_INT(robots, 0);
    CHECK_INT(shadows, 0);
    step_robo();
    CHECK_LOG(DOWN_SOUND "clear;pads on;");
}

TEST(its_task_destroyed_it_ends_its_mode)
{
    begin_in(RISE);
    step_robo();
    CHECK(RECORD->flags & FLYING);
    ROBO->destructor(ROBO);
    CHECK(!(RECORD->flags & FLYING));
    CHECK_INT(freed_motions, 1);
    CHECK_INT(BODY->submode, -1);
}

/* ---- its picture
 * ---------------------------------------------------------------------- */

TEST(it_draws_on_a_frames_first_step_with_its_bobbing_jets)
{
    begin_in(STAND);
    step_robo();
    CHECK_INT(robots, 1);
    CHECK_INT(shadows, 1);
    CHECK_INT(jets, 1);
    CHECK_INT(flames, 0);
    CHECK_INT(RECORD->bob_phase, 0x6aa);
    CHECK_NEAR(RECORD->bob, njSin(0x6aa), 1e-5F);
    /* half round about z from the core, 30 up */
    CHECK_NEAR(jet_at.x, BODY->pos.x - 5.0F, 1e-2F);
    CHECK_NEAR(jet_at.y, BODY->pos.y + 25.0F - RECORD->bob, 1e-2F);
    frame_step = 1;
    step_robo();
    CHECK_INT(robots, 1);
    CHECK_INT(shadows, 2);
    frame_step = 0;
    BODY->pos.x = 100.0F;
    BODY->ang.y = 0;
    ROBO->draw(ROBO);
    CHECK_INT(robots, 2);
    CHECK_NEAR(RECORD->LAUNCHERS[0].x, 103.0F, 1e-3F);
    CHECK_NEAR(RECORD->LAUNCHERS[0].y, BODY->pos.y + 45.0F, 1e-3F);
    CHECK_NEAR(RECORD->LAUNCHERS[1].y, BODY->pos.y + 36.0F, 1e-3F);
    CHECK_NEAR(RECORD->LAUNCH_DIRS[0].x, -1.0F, 1e-5F);
    CHECK_NEAR(RECORD->LAUNCH_DIRS[1].x, -1.0F, 1e-5F);
    CHECK_NEAR(RECORD->core.y, BODY->pos.y + 30.0F, 1e-3F);
}

TEST(a_picture_drawn_again_moves_none_of_its_points)
{
    struct ROBOT before;

    begin_in(STAND);
    step_robo();
    before = *RECORD;
    BODY->pos.x += 50.0F;
    frame_redrawing = TRUE;
    ROBO->draw(ROBO);
    frame_redrawing = FALSE;
    CHECK_MEM(RECORD, &before, sizeof before);
}

TEST(a_whole_fight_visits_every_mode_and_ends)
{
    unsigned seen = 0;
    int steps;

    begin();
    hero.pos.x = -140.0F;
    camera_swing_done = 1;
    for (steps = 0; BODY->mode != DOWN; steps++) {
        CHECK(steps < 20000);
        roll_all((Float)(steps * 7 % 10) / 10.0F);
        if (MISSILES > 0 && steps % 100 == 0) {
            MISSILES--;
        }
        hero.pos.x = BODY->pos.x - 140.0F;
        hero.pos.z = BODY->pos.z;
        if (steps % 700 == 699) {
            hit();
        }
        step_robo();
        seen |= 1U << BODY->mode;
        CHECK(RECORD->health >= 0.0F);
    }
    CHECK(seen & (1U << FIRE));
    CHECK(seen & (1U << JUMP));
    CHECK(seen & (1U << HURT));
    CHECK(seen & (1U << LAND));
}

#endif
