/* src/object/rocket.c: a launcher's rockets, and the player who rides one.
 * the players' hands come from data that this build reads as 0, so the
 * tests set the tables, which the define below makes writable */
#include <stdlib.h>

/* rand gives what the test sets */
static int next_random;

static int test_rand(void)
{
    return next_random;
}

#include "check.h"

#include "camera/camera.h"
#include "collision/collision.h"
#include "collision/world.h"
#include "debug/editor.h"
#include "draw/draw.h"
#include "draw/model.h"
#include "draw/pose.h"
#include "effect/dust.h"
#include "effect/particle.h"
#include "effect/pools.h"
#include "object/helpers.h"
#include "object/models.h"
#include "object/placement.h"
#include "object/rocket.h"
#include "object/switch.h"
#include "player/player.h"
#include "sound/sound.h"
#include "stage/stage.h"
#include "system/frame.h"
#include "system/pad.h"
#include "system/port.h"
#include "system/task.h"
#include "system/texlists.h"
#include "system/texture.h"
#include "system/util.h"

#define const
#define rand test_rand
#include "object/rocket.c"
#undef rand
#undef const

#include "fakes/xmtrx.h"
#include "src/object/just_before.h"

#define FRAMES 5 /* of the launcher's action, and of the rockets' */

static NJS_MATRIX stack[8];
static struct task launcher_task, rocket_task, rider_tasks[2];
static struct launcher_work launcher;
static struct launcher_extra extra;
static struct rocket_work rocket;
static struct rocket_motion motion;
static struct rocket_origin origin;
static struct rocket_jet jet;
static struct task_work riders[2];
static NJS_MOTION frames;
static NJS_OBJECT world_object;
static PDS_PERIPHERAL pad;
static Bool editing, leaving, no_task, world_full, switch_on, paused, in_view;
static int rockets_made, kills, sounds, last_sound, draws, registers;
static int shapes_on, shapes_off, restores, overrides, switch_offs;
static int modes[2], character;
static NJS_POINT3 grip_at;

Bool placement_editing(struct task *task)
{
    return editing;
}

Bool placement_try_leave(struct task *task)
{
    return leaving;
}

/* the set editor's notes, in order */
static struct {
    Int at;
    const char *text;
} notes[8];
static int note_count;

void njPrintC(Int at, const char *text)
{
    notes[note_count & 7].at = at;
    notes[note_count++ & 7].text = text;
}

static void check_note(int i, int row, const char *text)
{
    CHECK_INT(notes[i].at, NJM_LOCATION(17, row));
    CHECK_STR(notes[i].text, text);
}

void object_step_draw(struct task *task)
{
    draws++;
}

NJS_OBJECT *object_add_world_model(struct task *task, NJS_MODEL *model)
{
    CHECK_PTR(task, &launcher_task);
    return world_full ? NULL : &world_object;
}

static int follows;

void object_world_follow(struct task_work *work, NJS_OBJECT *object)
{
    CHECK_PTR(object, &world_object);
    CHECK_PTR(launcher.world, &world_object);
    follows++;
}

static Angle climb;
static Float aimed_up;

void vector_aim_x(NJS_VECTOR *vector, Angle *ang_y, Angle *ang_z)
{
    CHECK_PTR(vector, &scratch_vector);
    aimed_up = vector->y;
    *ang_y = (Angle)(atan2f(-vector->z, vector->x) * ANGLE_PER_RADIAN);
    *ang_z = climb;
}

/* the switch 5 */
Bool switch_is_on(Uint32 id)
{
    CHECK_INT(id, 5);
    return switch_on;
}

void switch_set(Uint32 id, Bool on)
{
    CHECK_INT(id, 5);
    CHECK_INT(on, FALSE);
    switch_offs++;
}

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    CHECK_INT(flags, TASK_MOTION | TASK_WORK | TASK_FORCE | TASK_EXTRA);
    CHECK_INT(level, 3);
    if (no_task) {
        return NULL;
    }
    memset(&rocket_task, 0, sizeof rocket_task);
    memset(&rocket, 0, sizeof rocket);
    memset(&motion, 0, sizeof motion);
    memset(&origin, 0, sizeof origin);
    memset(&jet, 0, sizeof jet);
    rocket_task.work = (struct task_work *)&rocket;
    rocket_task.motion = (struct task_motion *)&motion;
    rocket_task.force = &origin;
    rocket_task.extra = &jet;
    rocket_task.step = step;
    rockets_made++;
    return &rocket_task;
}

void task_kill(struct task *task)
{
    CHECK_PTR(task, &rocket_task);
    kills++;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    last_sound = se;
    sounds++;
    return 0;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    last_sound = se;
    sounds++;
    return 0;
}

/* the grip at grip_at from the rocket, and a frame moves it 1 along x */
Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    CHECK_PTR(base, NULL);
    CHECK_INT(node, 3);
    CHECK_PTR(action,
              rocket.state & ROCKET_UP ? &rocket_v_action : &rocket_h_action);
    njPushMatrix(NULL);
    njTranslate(NULL, grip_at.x + frame, grip_at.y, grip_at.z);
    njGetMatrix(out);
    njPopMatrix(1);
    return TRUE;
}

void collision_init(struct task *task, const struct collision_shape *shapes,
                    Uint8 kind, int unused, Uint8 count)
{
    CHECK_PTR(shapes, &rocket_shape);
    CHECK_INT(kind, COLLISION_OBJECT);
    CHECK_INT(unused, 1);
    CHECK_INT(count, 1);
}

void collision_register(struct task_work *work)
{
    registers++;
}

void collision_shapes_on(struct task_work *work)
{
    shapes_on++;
}

void collision_shapes_off(struct task_work *work)
{
    shapes_off++;
}

struct task *player_get_task(Uint8 player)
{
    return rider_tasks[player].work == NULL ? NULL : &rider_tasks[player];
}

/* the riders face along x, turned by nothing */
void player_turn_to_world(struct task_work *work, NJS_VECTOR *vector)
{
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    modes[player] = mode;
}

static NJS_VECTOR faced;

void player_face_along(Uint8 player, Float x, Float y, Float z)
{
    faced.x = x;
    faced.y = y;
    faced.z = z;
}

void player_set_position(Uint8 player, Float x, Float y, Float z)
{
    riders[player].pos.x = x;
    riders[player].pos.y = y;
    riders[player].pos.z = z;
}

int get_character(void)
{
    return character;
}

void camera_restore(void)
{
    restores++;
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK_PTR(step, camera_step_view_target);
    CHECK_INT(adjust, 0);
    CHECK_INT(type, CAMERA_LOOK_AT);
    overrides++;
}

Bool stage_paused(void)
{
    return paused;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(radius, 30.0F);
    return in_view;
}

static NJS_ACTION *drawn_action;
static Float drawn_frame;
static NJS_POINT3 drawn_at;
static NJS_VECTOR drawn_x;
static NJS_POINT3 jets[4];
static int jet_count, jet_frame;

static void note_place(NJS_POINT3 *at)
{
    NJS_POINT3 zero = {0.0F, 0.0F, 0.0F};

    njCalcPoint(NULL, &zero, at);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    NJS_VECTOR x = {1.0F, 0.0F, 0.0F};

    drawn_action = action;
    drawn_frame = frame;
    note_place(&drawn_at);
    njCalcVector(NULL, &x, &drawn_x);
}

void njDrawSprite3D(NJS_SPRITE *sprite, Int n, Uint32 attr)
{
    CHECK_PTR(sprite, &rocket_jet_sprite);
    CHECK_INT(attr, NJD_SPRITE_ALPHA | NJD_SPRITE_SCALE);
    CHECK(jet_count < 4);
    note_place(&jets[jet_count++]);
    jet_frame = n;
}

static struct particle puff;
static struct particle_pool puff_pool;
static int puffs;
static Bool pool_full;

struct particle *particle_alloc(struct particle_pool *pool,
                                void (*step)(struct particle *particle,
                                             struct particle_pool *pool))
{
    CHECK_PTR(pool, &puff_pool);
    CHECK_PTR(step, dust_step);
    if (pool_full) {
        return NULL;
    }
    puffs++;
    return &puff;
}

void vector_add(const NJS_VECTOR *first, const NJS_VECTOR *second,
                NJS_VECTOR *out)
{
    out->x = first->x + second->x;
    out->y = first->y + second->y;
    out->z = first->z + second->z;
}

static int world_removes, world_frees;

void world_remove(struct task *owner, NJS_OBJECT *object)
{
    CHECK_PTR(object, &world_object);
    world_removes++;
}

void world_object_free(NJS_OBJECT *object)
{
    world_frees++;
}

static void check_point(const NJS_POINT3 *point, Float x, Float y, Float z)
{
    CHECK_NEAR(point->x, x, 0.01F);
    CHECK_NEAR(point->y, y, 0.01F);
    CHECK_NEAR(point->z, z, 0.01F);
}

static const NJS_POINT3 no_grip = {0.0F, 0.0F, 0.0F};

/* a launcher at 100, 20, 10 with its target 50 along x and 20 up, and both
 * players far off */
static void setup(void)
{
    int i;

    memset(&launcher_task, 0, sizeof launcher_task);
    memset(&launcher, 0, sizeof launcher);
    memset(&extra, 0, sizeof extra);
    memset(riders, 0, sizeof riders);
    memset(&pad, 0, sizeof pad);
    memset(rocket_grip_hands, 0, sizeof rocket_grip_hands);
    memset(rocket_along_hands, 0, sizeof rocket_along_hands);
    memset(rocket_up_hands, 0, sizeof rocket_up_hands);
    launcher_task.work = (struct task_work *)&launcher;
    launcher_task.extra = &extra;
    launcher.pos.x = 100.0F;
    launcher.pos.y = 20.0F;
    launcher.pos.z = 10.0F;
    launcher.target.x = 150.0F;
    launcher.target.y = 40.0F;
    launcher.target.z = 10.0F;
    launcher.ang.x = 0x35;
    for (i = 0; i < 2; i++) {
        rider_tasks[i].work = &riders[i];
        riders[i].pos.x = -9999.0F;
        riders[i].flags = PLAYER_ON_LAND;
        PLAYER_VARS(&riders[i])->player = (Uint8)i;
        PLAYER_VARS(&riders[i])->character = 2;
        modes[i] = -1;
    }
    per_info[0] = &pad;
    pad_jump_buttons = 0x10;
    pad_action_buttons = 0x20;
    frames.nbFrame = FRAMES;
    rocket_launcher_action.motion = &frames;
    rocket_h_action.motion = &frames;
    rocket_v_action.motion = &frames;
    rocket_thrust_pool.pool = &puff_pool;
    grip_at = no_grip;
    editing = leaving = no_task = world_full = switch_on = paused = FALSE;
    in_view = TRUE;
    rockets_made = kills = sounds = draws = registers = shapes_on = 0;
    shapes_off = restores = overrides = switch_offs = follows = puffs = 0;
    jet_count = world_removes = world_frees = character = frame_step = 0;
    pool_full = FALSE;
    note_count = 0;
    climb = 0;
    frame_redrawing = 0;
    njInitMatrix(stack, 8, 0);
    rocket_reset();
}

static void steps(void (*step)(struct task *task), int count)
{
    while (count-- > 0) {
        step(&launcher_task);
    }
}

static void rocket_steps(int count)
{
    while (count-- > 0) {
        rocket_task.step(&rocket_task);
    }
}

/* the four kinds of launcher */
static const struct {
    void (*step)(struct task *task);
    Bool up, switched;
} kinds[4] = {{rocket_h_step, FALSE, FALSE},
              {rocket_hs_step, FALSE, TRUE},
              {rocket_v_step, TRUE, FALSE},
              {rocket_vs_step, TRUE, TRUE}};

TEST(a_launcher_opens_and_closes)
{
    int i, j;

    for (i = 0; i < 4; i++) {
        setup();
        steps(kinds[i].step, 1);
        CHECK_INT(launcher.id, 5);
        CHECK_INT(launcher.ang.x, 0);
        CHECK_PTR(launcher.action, &rocket_launcher_action);
        CHECK_PTR(launcher.world, &world_object);
        CHECK_INT(follows, 1);
        CHECK_PTR(launcher_task.draw, rocket_launcher_draw);
        CHECK_INT(launcher.ang.y, 0);
        if (kinds[i].switched) {
            CHECK_INT(launcher.mode, LAUNCHER_READY);
            launcher.state = LAUNCHER_FIRED; /* only the switch opens it */
            steps(kinds[i].step, 3);
            CHECK_INT(launcher.mode, LAUNCHER_READY);
            switch_on = TRUE;
            steps(kinds[i].step, 1);
        }
        CHECK_INT(launcher.mode, LAUNCHER_OPEN);
        CHECK_INT(launcher.state, 0);
        CHECK_INT(rockets_made, 1);
        CHECK_INT(sounds, 1);
        CHECK_INT(last_sound, 705);
        /* 4 frames at a twentieth a step */
        for (j = 0; launcher.mode == LAUNCHER_OPEN; j++) {
            steps(kinds[i].step, 1);
        }
        CHECK(j >= 80 && j <= 81);
        CHECK_INT(launcher.mode, LAUNCHER_WAIT);
        CHECK_FLOAT(launcher.frame, 4.0F);
        steps(kinds[i].step, 5);
        CHECK_INT(launcher.mode, LAUNCHER_WAIT);
        launcher.state |= LAUNCHER_FIRED;
        steps(kinds[i].step, 1);
        CHECK_INT(launcher.mode, LAUNCHER_CLOSE);
        CHECK_FLOAT(launcher.frame, 4.0F);
        CHECK_INT(launcher.state, 0);
        for (j = 0; launcher.mode == LAUNCHER_CLOSE; j++) {
            steps(kinds[i].step, 1);
        }
        CHECK(j >= 80 && j <= 82);
        CHECK_FLOAT(launcher.frame, 0.0F);
        CHECK_INT(launcher.mode,
                  kinds[i].switched ? LAUNCHER_READY : LAUNCHER_OPEN);
        CHECK_INT(rockets_made, kinds[i].switched ? 1 : 2);
        CHECK_INT(switch_offs, kinds[i].switched);
        launcher.mode = LAUNCHER_READY;
        launcher.state = 0;
        switch_on = FALSE;
        steps(kinds[i].step, 1);
        CHECK_INT(launcher.mode, LAUNCHER_READY);
        switch_on = TRUE;
        launcher.state = LAUNCHER_FIRED;
        steps(kinds[i].step, 1);
        CHECK_INT(launcher.mode, LAUNCHER_OPEN);
        CHECK_INT(launcher.state, 0);
    }
}

/* just at the last frame it has opened, and just at the first it closes a
 * step more */
TEST(a_launcher_at_its_ends)
{
    int i;

    for (i = 0; i < 4; i++) {
        setup();
        steps(kinds[i].step, 1);
        launcher.mode = LAUNCHER_OPEN;
        launcher.frame = just_before(FRAMES - 1.0F, LAUNCHER_PACE);
        steps(kinds[i].step, 1);
        CHECK_INT(launcher.mode, LAUNCHER_WAIT);
        launcher.mode = LAUNCHER_CLOSE;
        launcher.frame = LAUNCHER_PACE;
        steps(kinds[i].step, 1);
        CHECK_INT(launcher.mode, LAUNCHER_CLOSE);
        CHECK_FLOAT(launcher.frame, 0.0F);
    }
}

TEST(a_launcher_that_leaves)
{
    int i;

    for (i = 0; i < 4; i++) {
        setup();
        leaving = TRUE;
        steps(kinds[i].step, 1);
        CHECK_INT(launcher.state, LAUNCHER_GONE);
        CHECK_INT(launcher.mode, LAUNCHER_INIT);
        CHECK_INT(draws, 0);
    }
}

TEST(a_launcher_in_the_set_editor_opens_empty)
{
    int i;

    for (i = 0; i < 4; i++) {
        setup();
        editing = switch_on = TRUE;
        steps(kinds[i].step, 2);
        CHECK_INT(launcher.mode, LAUNCHER_OPEN);
        CHECK_INT(rockets_made, 0);
        CHECK_INT(note_count, kinds[i].switched ? 4 : 2);
        if (kinds[i].switched) {
            check_note(0, 16, "<- ID Number");
        }
        check_note(kinds[i].switched, 19, "Target Position");
        CHECK_INT(draws, 2);
    }
    /* nor does one without a task to spare make a rocket */
    for (i = 0; i < 4; i += 2) {
        setup();
        no_task = TRUE;
        steps(kinds[i].step, 1);
        CHECK_INT(launcher.mode, LAUNCHER_OPEN);
        CHECK_INT(sounds, 0);
    }
}

TEST(a_launcher_aims_at_its_target)
{
    setup();
    launcher.target.x = 100.0F;
    launcher.target.z = -30.0F;
    climb = 0x777;
    world_full = TRUE;
    steps(rocket_h_step, 1);
    CHECK_FLOAT(extra.reach, 1600.0F);
    CHECK_FLOAT(aimed_up, 20.0F);
    CHECK_INT(launcher.ang.y, 0x4000);
    CHECK_INT(follows, 0);
    CHECK_PTR(launcher.world, NULL);
    CHECK_INT(rocket.ang.y, 0x4000);
    CHECK_INT(rocket.ang.z, 0x777);
    CHECK_FLOAT(motion.reach, 1600.0F);
    setup();
    launcher.target.x = 103.0F;
    launcher.target.z = 14.0F;
    steps(rocket_h_step, 1);
    CHECK_FLOAT(extra.reach, 25.0F);
}

TEST(a_launcher_draws_in_view_and_leaves_the_world)
{
    setup();
    steps(rocket_v_step, 1);
    launcher.ang.y = 0x4000;
    launcher.frame = 1.5F;
    launcher_task.draw(&launcher_task);
    CHECK_PTR(drawn_action, &rocket_launcher_action);
    CHECK_FLOAT(drawn_frame, 1.5F);
    check_point(&drawn_at, 100.0F, 20.0F, 10.0F);
    check_point(&drawn_x, 0.0F, 0.0F, -1.0F);
    in_view = FALSE;
    drawn_action = NULL;
    launcher_task.draw(&launcher_task);
    CHECK_PTR(drawn_action, NULL);
    CHECK_INT(_stack_size_, 1);
    launcher_task.destructor(&launcher_task);
    CHECK_INT(world_removes, 1);
    CHECK_INT(world_frees, 1);
}

TEST(a_new_rocket)
{
    setup();
    grip_at.y = -2.0F;
    steps(rocket_h_step, 1);
    CHECK_PTR(rocket_task.parent, &launcher_task);
    CHECK_PTR(rocket.action, &rocket_h_action);
    CHECK_FLOAT(rocket.frame, 0.0F);
    check_point(&rocket.pos, 100.0F, 20.0F, 10.0F);
    check_point(&rocket.target, 150.0F, 40.0F, 10.0F);
    CHECK_PTR(motion.launcher, &launcher);
    CHECK_FLOAT(motion.count, 100.0F);
    CHECK_FLOAT(motion.speed.y, 0.1F); /* 10 up in a hundred steps */
    CHECK_PTR(rockets[0], &rocket);
    CHECK_INT(rocket.state, 0);
    /* one that flies up */
    setup();
    launcher.ang.y = 0x4000;
    grip_at.x = 1.0F; /* up, on its tail, with its 2 frames */
    steps(rocket_v_step, 1);
    CHECK_PTR(rocket_task.parent, &launcher_task);
    CHECK_PTR(rocket.action, &rocket_v_action);
    CHECK_FLOAT(rocket.frame, 2.0F);
    check_point(&rocket.pos, 100.0F, 20.0F, 6.0F);
    check_point(&rocket.target, 150.0F, 40.0F, 10.0F);
    CHECK_INT(rocket.ang.y, 0xc000);
    CHECK_INT(rocket.ang.z, 0x4000);
    CHECK_INT(rocket.state, ROCKET_UP);
    CHECK_PTR(motion.launcher, &launcher);
    CHECK_FLOAT(motion.count, 100.0F);
    CHECK_NEAR(motion.speed.y, 0.05F, 0.0001F);
    CHECK_PTR(rockets[0], NULL);
    setup();
    steps(rocket_v_step, 1);
    check_point(&rocket.pos, 104.0F, 20.0F, 10.0F);
}

TEST(rockets_take_the_first_free_slot)
{
    static struct rocket_work many[ROCKET_COUNT + 1];
    int i;

    setup();
    for (i = 0; i < ROCKET_COUNT; i++) {
        CHECK_INT(rocket_enter(&many[i]), TRUE);
        CHECK_INT(many[i].slot, i);
        CHECK_PTR(rockets[i], &many[i]);
    }
    many[10].slot = 7;
    CHECK_INT(rocket_enter(&many[10]), FALSE);
    CHECK_INT(many[10].slot, 7);
    rockets[4] = NULL;
    CHECK_INT(rocket_enter(&many[10]), TRUE);
    CHECK_INT(many[10].slot, 4);
    /* one that ends empties its slot */
    rocket_task.work = (struct task_work *)&many[10];
    rocket_task.parent = &launcher_task;
    rocket_destroy(&rocket_task);
    CHECK_PTR(rockets[4], NULL);
    CHECK_PTR(rockets[0], &many[0]);
    CHECK_PTR(rocket_task.parent, NULL);
    rocket_reset();
    CHECK_PTR(rockets[0], NULL);
    CHECK_PTR(rockets[9], NULL);
}

/* the player's hands 1 along, 2 up and 3 across from its feet, and those
 * off the grip */
static void stand(int player, Float x, Float y, Float z)
{
    rocket_grip_hands[2].x = 1.0F;
    rocket_grip_hands[2].y = 2.0F;
    rocket_grip_hands[2].z = 3.0F;
    riders[player].pos.x = motion.grip.x + x - 1.0F;
    riders[player].pos.y = motion.grip.y + y - 2.0F;
    riders[player].pos.z = motion.grip.z + z - 3.0F;
}

static void place_grip(Float x, Float y, Float z)
{
    grip_at.x = x;
    grip_at.y = y;
    grip_at.z = z;
}

/* a rocket risen and waiting, its grip 3 along and 1 up from it */
static void setup_waiting(Bool up)
{
    setup();
    grip_at.x = 3.0F;
    grip_at.y = 1.0F;
    steps(up ? rocket_v_step : rocket_h_step, 1);
    rocket.ang.z = up ? 0x4000 : 0;
    rocket_steps(101);
    CHECK_INT(rocket.mode, ROCKET_WAIT);
}

TEST(a_rocket_rises)
{
    setup();
    grip_at.x = 3.0F;
    steps(rocket_h_step, 1);
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_RISE);
    check_point(&origin.pos, 100.0F, 20.0F, 10.0F);
    CHECK_PTR(rocket_task.draw, rocket_draw);
    CHECK_PTR(rocket_task.destructor, rocket_destroy);
    CHECK_FLOAT(rocket.pos.y, 20.0F);
    rocket_steps(1);
    CHECK_FLOAT(rocket.pos.y, 20.08F);
    rocket_steps(98);
    CHECK_INT(rocket.mode, ROCKET_RISE);
    CHECK_NEAR(rocket.pos.y, 27.92F, 0.001F);
    rocket.ang.z = 0;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_WAIT);
    CHECK_NEAR(rocket.pos.y, 27.92F, 0.001F);
    check_point(&motion.grip, 103.0F, 27.92F, 10.0F);
    CHECK_INT(registers, 101);
    CHECK_INT(draws, 1 + 101);
    rocket_steps(10);
    CHECK_INT(rocket.mode, ROCKET_WAIT);
    CHECK_INT(kills, 0);
}

/* the grip off the rocket every way, as it waits and as it takes off */
TEST(a_grip_off_every_way)
{
    setup();
    place_grip(3.0F, 1.0F, 2.0F);
    steps(rocket_h_step, 1);
    rocket_steps(101);
    CHECK_INT(rocket.mode, ROCKET_WAIT);
    check_point(&motion.grip, rocket.pos.x + 3.0F, rocket.pos.y + 1.0F, 12.0F);
    stand(0, 0.0F, 0.0F, 0.0F);
    rocket_steps(8);
    CHECK_INT(rocket.mode, ROCKET_TAKE_OFF);
    CHECK_NEAR(rocket.pos.z, motion.grip.z - 2.0F, 0.001F);
    rocket.frame = just_before(FRAMES - 1.0F, 0.2F);
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_FLY);
}

/* the rocket's speed stops at its top, and it flies along its heading */
TEST(a_rocket_moves)
{
    setup();
    steps(rocket_h_step, 1);
    rocket.ang.y = 0x4000;
    rocket.ang.z = 0;
    motion.grip.x = FLY_SPEED;
    rocket_move(&rocket_task);
    CHECK_FLOAT(motion.grip.x, FLY_SPEED);
    check_point(&rocket.pos, 100.0F, 20.0F, 10.0F - FLY_SPEED);
}

TEST(a_rocket_ends_with_its_launcher)
{
    setup_waiting(FALSE);
    launcher.state = LAUNCHER_GONE;
    rocket_steps(1);
    CHECK_INT(kills, 1);
    launcher.state = 0;
    motion.launcher = NULL; /* another task in its launcher's place */
    rocket_steps(1);
    CHECK_INT(kills, 2);
}

TEST(a_rocket_takes_a_rider_near_its_grip)
{
    static const struct {
        Float x, y, z;
        Bool taken;
    } places[] = {{0.0F, 0.0F, 0.0F, TRUE},   {5.4F, 0.0F, 0.0F, TRUE},
                  {5.6F, 0.0F, 0.0F, FALSE},  {0.0F, 1.9F, 0.0F, TRUE},
                  {0.0F, 2.1F, 0.0F, FALSE},  {0.0F, -1.9F, 0.0F, TRUE},
                  {0.0F, -2.1F, 0.0F, FALSE}, {0.0F, 0.0F, -5.4F, TRUE},
                  {0.0F, 0.0F, -5.6F, FALSE}, {5.3F, 1.9F, 0.0F, FALSE},
                  {4.0F, 0.0F, 4.0F, FALSE}};
    int i, j;

    for (i = 0; i < 11; i++) {
        for (j = 0; j < 2; j++) {
            setup_waiting(FALSE);
            stand(j, places[i].x, places[i].y, places[i].z);
            rocket_steps(1);
            CHECK_INT(rocket.mode, places[i].taken ? ROCKET_PULL : ROCKET_WAIT);
            CHECK_INT(modes[j], places[i].taken ? PLAYER_MODE_ROCKET : -1);
            CHECK_INT(modes[1 - j], -1);
            if (places[i].taken) {
                CHECK_PTR(rocket.rider, &rider_tasks[j]);
            }
        }
    }
    /* the ranges' ends are in reach */
    for (i = 0; i < 2; i++) {
        setup_waiting(FALSE);
        motion.grip.x = 100.0F;
        motion.grip.y = 30.0F;
        motion.grip.z = 10.0F;
        stand(0, i == 0 ? TAKE_RANGE : 0.0F, i == 0 ? 0.0F : TAKE_HEIGHT, 0.0F);
        rocket_steps(1);
        CHECK_INT(rocket.mode, ROCKET_PULL);
    }
    setup_waiting(FALSE);
    stand(0, 0.0F, 0.0F, 0.0F);
    riders[0].flags = 0; /* in the air */
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_WAIT);
    riders[0].flags = PLAYER_ON_TASK;
    rider_tasks[0].work = NULL; /* no player */
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_WAIT);
    rider_tasks[0].work = &riders[0];
    rocket.state |= ROCKET_RELEASE;
    rocket_steps(1);
#ifdef SA_US
    CHECK_INT(rocket.mode, ROCKET_WAIT);
#else
    CHECK_INT(rocket.mode, ROCKET_PULL);
#endif
}

TEST(a_rider_faces_along_the_rocket)
{
    setup_waiting(FALSE);
    rocket.ang.y = 0x4000;
    stand(0, 0.0F, 0.0F, 0.0F);
    rocket_steps(1);
    check_point(&faced, 0.0F, 0.0F, -1.0F);
    setup_waiting(TRUE);
    rocket.ang.y = 0; /* its y points back */
    stand(0, 0.0F, 0.0F, 0.0F);
    rocket_steps(1);
    check_point(&faced, -1.0F, 0.0F, 0.0F);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_rider_is_pulled_onto_the_grip)
{
    Float y, launched_from;

    setup_waiting(FALSE);
    stand(0, 4.0F, 1.6F, -2.0F);
    y = rocket.pos.y;
    draws = 0;
    rocket_steps(1);
    CHECK_FLOAT(motion.steps, 6.0F);
    rocket_steps(5);
    /* the rider closed 5 eighths across, and the rocket 5 of its height */
    CHECK_INT(rocket.mode, ROCKET_PULL);
    CHECK_NEAR(riders[0].pos.x, motion.grip.x + 4.0F - 2.5F - 1.0F, 0.001F);
    CHECK_NEAR(riders[0].pos.y, motion.grip.y + 1.6F - 2.0F, 0.001F);
    CHECK_NEAR(riders[0].pos.z, motion.grip.z - 2.0F + 1.25F - 3.0F, 0.001F);
    CHECK_NEAR(rocket.pos.y, y + 1.0F, 0.001F);
    CHECK_INT(shapes_off, 0);
    y = motion.grip.y;
    launched_from = rocket.pos.y;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_TAKE_OFF);
    CHECK_NEAR(rocket.pos.y, launched_from + 1.6F, 0.001F);
    CHECK_NEAR(motion.grip.y, y + 1.6F, 0.001F);
    CHECK_NEAR(riders[0].pos.x, motion.grip.x - 1.0F, 0.001F);
    CHECK_NEAR(riders[0].pos.y, motion.grip.y - 2.0F, 0.001F);
    CHECK_NEAR(riders[0].pos.z, motion.grip.z - 3.0F, 0.001F);
    CHECK_INT(shapes_off, 1);
    CHECK_FLOAT(motion.count, 4.0F);
    CHECK_INT(draws, 7);
}

/* player's rocket as its take-off starts */
static void setup_taking_off(Bool up, int player)
{
    setup_waiting(up);
    stand(player, 0.0F, 0.0F, 0.0F);
    rocket_steps(7);
    CHECK_INT(rocket.mode, ROCKET_TAKE_OFF);
}

static void setup_flying(Bool up, int player)
{
    int i;

    setup_taking_off(up, player);
    for (i = 0; i < 30 && rocket.mode == ROCKET_TAKE_OFF; i++) {
        rocket_steps(1);
    }
    CHECK_INT(rocket.mode, ROCKET_FLY);
    CHECK_INT(modes[player],
              up ? PLAYER_MODE_ROCKET_UP : PLAYER_MODE_ROCKET_ALONG);
}

TEST(a_rocket_takes_off_round_its_grip)
{
    NJS_POINT3 grip;

    setup_taking_off(FALSE, 0);
    grip = motion.grip;
    rocket_steps(1);
    /* the action moved the grip a fifth of a frame along */
    check_point(&rocket.pos, grip.x - 3.2F, grip.y - 1.0F, grip.z);
    CHECK_INT(launcher.state, 0);
    sounds = 0;
    rocket_steps(18);
    CHECK_INT(rocket.mode, ROCKET_TAKE_OFF);
    rocket_steps(rocket.frame < 3.9F ? 1 : 2);
    CHECK_INT(rocket.mode, ROCKET_FLY);
    CHECK_FLOAT(rocket.frame, 4.0F);
    CHECK_INT(launcher.state, LAUNCHER_FIRED);
    CHECK_INT(rocket.state, ROCKET_FLYING);
    CHECK_INT(jet.lit, 1);
    CHECK_INT(sounds, 1);
    CHECK_INT(last_sound, 706);
    CHECK_FLOAT(motion.grip.x, 0.0F);
    CHECK_INT(rocket.timer, 0);
    /* another launcher in the place of its own isn't told */
    setup_taking_off(FALSE, 0);
    motion.launcher = NULL;
    rocket.frame = 3.9F;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_FLY);
    CHECK_INT(launcher.state, 0);
}

TEST(a_rocket_flies_with_its_rider)
{
    NJS_POINT3 from;
    Float speed = 0.0F, x = 0.0F;
    int i;

    setup_flying(FALSE, 0);
    motion.reach = 1.0e9F;
    from = rocket.pos;
    rocket_along_hands[2].x = 0.5F;
    rocket_along_hands[2].y = 5.0F;
    rocket_along_hands[2].z = 0.25F;
    for (i = 0; i < 20; i++) {
        rocket_steps(1);
        speed += speed < 12.0F ? 0.9F : 0.0F;
        x += speed;
        CHECK_NEAR(rocket.pos.x, from.x + x, 0.01F);
    }
    CHECK_NEAR(speed, 12.6F, 0.001F);
    CHECK_FLOAT(rocket.pos.y, from.y);
    CHECK_FLOAT(rocket.pos.z, from.z);
    /* the grip at frame 4 is 7 along and 1 up */
    check_point(&riders[0].pos, rocket.pos.x + 6.5F, rocket.pos.y - 4.0F,
                rocket.pos.z - 0.25F);
    CHECK_INT(puffs, 20);
    riders[0].submode = PLAYER_MODE_RESET; /* a rider reset is let be */
    from = riders[0].pos;
    rocket_steps(1);
    CHECK_FLOAT(riders[0].pos.x, from.x);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_rocket_flies_up_with_its_rider)
{
    NJS_POINT3 from;

    setup_flying(TRUE, 0);
    from = rocket.pos;
    rocket_up_hands[2].x = 0.5F;
    rocket_up_hands[2].y = 5.0F;
    rocket_up_hands[2].z = 0.25F;
    rocket_steps(2);
    check_point(&rocket.pos, from.x, from.y + 2.7F, from.z);
    /* the grip 7 up its x, and 1 along its y, turned half round */
    check_point(&riders[0].pos, rocket.pos.x + 1.0F - 0.5F,
                rocket.pos.y + 7.0F - 5.0F, rocket.pos.z - 0.25F);
}

TEST(a_rider_lets_go_along)
{
    setup_flying(FALSE, 1);
    motion.reach = 1.0e9F;
    pad.press = 0x20;
    rocket_steps(9);
    CHECK_INT(rocket.mode, ROCKET_FLY); /* too soon */
    CHECK_INT(rocket.state & ROCKET_LET_GO, 0);
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_VANISH);
    CHECK_INT(modes[1], PLAYER_MODE_RESET);
    CHECK_INT(shapes_on, 1);
    CHECK_INT(rocket.timer, 0);
    setup_flying(FALSE, 0);
    motion.reach = 1.0e9F;
    rocket_steps(20);
    pad.press = 0x40;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_FLY);
    pad.press = 0x10;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_VANISH);
    /* past its reach on its own, over x and z */
    setup_flying(FALSE, 0);
    motion.reach = 25.0F;
    rocket.pos.x = origin.pos.x + 3.0F;
    rocket.pos.z = origin.pos.z + 4.0F;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_FLY);
    rocket.pos.x = origin.pos.x + 3.0F;
    rocket.pos.z = origin.pos.z - 4.1F;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_VANISH);
}

TEST(a_rider_lets_go_up)
{
    setup_flying(TRUE, 0);
    character = 1;
    pad.press = 0x10;
    rocket_steps(14);
    CHECK_INT(rocket.mode, ROCKET_FLY);
    CHECK_INT(overrides, 0);
    rocket_steps(1);
    CHECK_INT(overrides, 1);
    CHECK_FLOAT(camera_override_view.target.x, 150.0F);
    CHECK_FLOAT(camera_override_view.target.y, 40.0F);
    CHECK_FLOAT(camera_override_view.target.z, 10.0F);
    CHECK_INT(rocket.mode, ROCKET_VANISH);
    CHECK_INT(modes[0], PLAYER_MODE_RESET);
    CHECK_INT(shapes_on, 1);
    CHECK_INT(restores, 1);
    CHECK_INT(rocket.timer, 0);
    /* 300 over the target, on its own */
    setup_flying(TRUE, 1);
    rocket.pos.y = 340.0F;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_FLY);
    rocket.pos.y = 340.5F;
    character = 1;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_VANISH);
    CHECK_INT(restores, 0); /* player 1 has no camera */
}

TEST(sonic_gets_the_camera_back_as_he_lands)
{
    int i;

    for (i = 0; i < 2; i++) {
        setup_flying(TRUE, 0);
        rocket_steps(20);
        riders[0].pos.y = i == 0 ? 40.0F : 39.0F;
        pad.press = 0x10;
        rocket_steps(1);
        CHECK_INT(rocket.mode, ROCKET_VANISH);
        CHECK_INT(restores, i); /* at once when he's below the target */
    }
}

TEST(a_rocket_along_blinks_out)
{
    int i;

    setup_flying(FALSE, 0);
    motion.reach = 0.0F;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_VANISH);
    for (i = 1; i <= 60; i++) {
        Float x = rocket.pos.x;
        Bool blink = i > 30 && i % 4 == 0;

        draws = 0;
        CHECK_INT(rocket.mode, ROCKET_VANISH);
        rocket_steps(1);
        CHECK_INT(draws, !blink);
        CHECK_INT(rocket.pos.x > x, !blink);
    }
    CHECK_INT(rocket.mode, ROCKET_END);
    CHECK_INT(kills, 0);
    rocket_steps(1);
    CHECK_INT(kills, 1);
}

TEST(a_rocket_up_waits_for_its_rider_to_land)
{
    int i, j;

    for (j = 0; j < 4; j++) {
        setup_flying(TRUE, j == 3);
        rocket.pos.y = riders[j == 3].pos.y = 341.0F;
        riders[j == 3].flags = 0;
        rocket_steps(1);
        riders[j == 3].pos.y = 341.0F;
        for (i = 1; i <= 30; i++) {
            draws = 0;
            rocket_steps(1);
            CHECK_INT(draws, i % 4 != 0);
        }
        CHECK_INT(rocket.mode, ROCKET_END);
        riders[j == 3].pos.y = 40.0F; /* just at the target isn't below */
        rocket_steps(5);
        CHECK_INT(kills, 0);
        if (j == 0) {
            riders[0].flags = PLAYER_ON_LAND;
        } else if (j == 1) {
            riders[0].flags = PLAYER_ON_TASK;
        } else {
            riders[j == 3].pos.y = 39.9F;
        }
        rocket_steps(1);
        CHECK_INT(kills, 1);
        CHECK_INT(restores, j != 3);
    }
    rocket.state = 0; /* one that isn't up waits for nothing */
    rocket_steps(1);
    CHECK_INT(kills, 1);
}

TEST(a_release_drops_the_rider)
{
    setup_flying(FALSE, 1);
    rocket.state |= ROCKET_RELEASE;
    draws = 0;
    rocket_steps(1);
    CHECK_INT(rocket.mode, ROCKET_DROPPED);
    CHECK_INT(modes[1], PLAYER_MODE_RESET);
    CHECK_INT(shapes_on, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(kills, 0);
    rocket_steps(1);
    CHECK_INT(kills, 1);
}

TEST(a_flying_rocket_smokes)
{
    setup_flying(FALSE, 0);
    rocket.ang.y = 0x4000;
    motion.grip.x = 6.0F;
    next_random = (int)(0.5F / RAND_SCALE);
    rocket_thrust_emit(&rocket_task);
    CHECK_INT(puffs, 1);
    check_point(&puff.pos, rocket.pos.x, rocket.pos.y, rocket.pos.z + 9.0F);
    check_point(&puff.speed, 0.0F, 0.0F, -6.0F);
    CHECK_NEAR(puff.scale, 0.12F, 0.0001F);
    CHECK_NEAR(puff.time, 3.0F, 0.01F);
    CHECK_NEAR((Float)puff.ang, 32768.0F, 8.0F);
    CHECK_FLOAT(puff.color.a, 1.0F);
    CHECK_FLOAT(puff.color.r, 1.0F);
    CHECK_FLOAT(puff.color.g, 1.0F);
    CHECK_FLOAT(puff.color.b, 1.0F);
    CHECK_PTR(DUST(&puff)->params, &rocket_thrust_params);
    pool_full = TRUE;
    puff.pos.x = 1234.0F;
    rocket_thrust_emit(&rocket_task);
    CHECK_FLOAT(puff.pos.x, 1234.0F);
    pool_full = FALSE;
    frame_step = 1;
    rocket_thrust_emit(&rocket_task);
    frame_step = 0;
    jet.lit = 0;
    rocket_thrust_emit(&rocket_task);
    CHECK_INT(puffs, 1);
    CHECK_INT(_stack_size_, 1);
}

TEST(a_rocket_draws_with_its_jet)
{
    setup_flying(FALSE, 0);
    rocket.ang.y = 0x4000;
    rocket.pos.x = rocket.pos.y = rocket.pos.z = 0.0F;
    jet.frame = 0.0F;
    rocket_task.draw(&rocket_task);
    CHECK_PTR(drawn_action, &rocket_h_action);
    CHECK_FLOAT(drawn_frame, 4.0F);
    check_point(&drawn_x, 0.0F, 0.0F, -1.0F);
    CHECK_INT(jet_count, 4);
    check_point(&jets[0], -2.4F, 2.4F, 8.0F);
    check_point(&jets[1], 2.4F, 2.4F, 8.0F);
    check_point(&jets[2], 2.4F, -2.4F, 8.0F);
    check_point(&jets[3], -2.4F, -2.4F, 8.0F);
    CHECK_INT(jet_frame, 1);
    jet_count = 0;
    rocket_task.draw(&rocket_task);
    CHECK_INT(jet_frame, 2);
    frame_step = 1;
    jet_count = 0;
    rocket_task.draw(&rocket_task);
    CHECK_INT(jet_count, 0);
    CHECK_FLOAT(jet.frame, 0.0F); /* which still steps */
    frame_step = 0;
    paused = TRUE;
    rocket_task.draw(&rocket_task);
#ifdef SA_US
    CHECK_FLOAT(jet.frame, 0.0F);
#else
    CHECK_FLOAT(jet.frame, 1.0F);
#endif
    in_view = FALSE;
    paused = FALSE;
    jet_count = 0;
    rocket_task.draw(&rocket_task);
    CHECK_INT(jet_count, 0);
    CHECK_INT(_stack_size_, 1);
}
