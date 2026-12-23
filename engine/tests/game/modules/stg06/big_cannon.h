/* the fakes and cases of Sky Deck's two big cannons, cannon_h and cannon_h2,
 * which stands and hangs. a test includes its game's file, and defines the
 * names and numbers its cannon has:
 * CANNON_WORK, cannon_step, cannon_debris: its own
 * UP: 1 for the one that stands, -1 for the one that hangs
 * PITCH_STEP, YAW_STEP: how far its barrel turns a step
 * PICK, FIRE, RELOAD, BROKEN: its modes
 * WRECK_SPEED, WRECK_FLOOR: how its pieces fly, and the floor they land on
 * act_step: the step of the task that ends the act
 * NEAR_BARREL: how near the barrel a rocket loses its rider, or 0 */
#ifndef TESTS_GAME_STG06_BIG_CANNON_H
#define TESTS_GAME_STG06_BIG_CANNON_H

#include "modules/b_chaos0/children.h"

#include <math.h>

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define GUN ((struct CANNON_WORK *)CHILD(0))
#define NODES 6
#define FRAMES 10

static NJS_MATRIX stack[16];
static NJS_OBJECT nodes[NODES];
static NJS_MODEL models[4];
static Float node_pos[3];
static struct task_work heroes[2];
static struct rocket_work rocket_bodies[2];
static Bool leaves, editing, viewed;
static int nearest_slot;
static int shots, wrecks, blasts, puffs, turn_sounds, turn_volume;
static int fire_sounds, break_sounds;
static NJS_POINT3 fired_from, fired_at;
static NJS_VECTOR fired_speed;
static int motions, model_count, tree_count;
static Float motion_frame;
static NJS_POINT3 model_at[4], model_top[4], tree_at[3], tree_top[3];

struct rocket_work *rockets[ROCKET_COUNT];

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

int player_nearest(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &GUN->pos);
    return nearest_slot;
}

void explosion_create(struct task_work *work, Float scale)
{
    CHECK_PTR(work, CHILD(0));
    CHECK_FLOAT(scale, 40.0F);
    blasts++;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK(pos == &rocket_bodies[0].pos || pos == &rocket_bodies[1].pos);
    CHECK_FLOAT(scale, 2.0F);
    puffs++;
}

struct task *sky_deck_debris_create(NJS_POINT3 *pos, struct angles *ang,
                                    NJS_VECTOR *speed, NJS_VECTOR *accel,
                                    Float floor, struct debris_spec *spec)
{
    CHECK_PTR(pos, &GUN->pos);
    CHECK_PTR(ang, &GUN->ang);
    CHECK_FLOAT(speed->x, 0.0F);
    CHECK_FLOAT(speed->y, WRECK_SPEED);
    CHECK_FLOAT(speed->z, 0.0F);
    CHECK_FLOAT(accel->x, 0.0F);
    CHECK_FLOAT(accel->y, -0.12F);
    CHECK_FLOAT(accel->z, 0.0F);
    CHECK_FLOAT(floor, WRECK_FLOOR);
    CHECK_PTR(spec, &cannon_debris);
    wrecks++;
    return NULL;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 96);
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y);
    CHECK_FLOAT(z, GUN->pos.z);
    if (se == SE_CANNON_FIRE) {
        fire_sounds++;
    } else {
        CHECK_INT(se, SE_CANNON_BREAK);
        break_sounds++;
    }
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(se, 167);
    CHECK_INT(id, (int)(size_t)&children[0].task);
    CHECK_INT(priority, 1);
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y);
    CHECK_FLOAT(z, GUN->pos.z);
    CHECK_INT(updates, 2);
    turn_volume = volume;
    turn_sounds++;
    return 0;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y);
    CHECK_FLOAT(z, GUN->pos.z);
    CHECK_FLOAT(radius, CANNON_VIEW);
    return viewed;
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    CHECK_PTR(object, &cannon_h_object);
    CHECK_PTR(motion, &cannon_h_motion);
    motion_frame = frame;
    motions++;
}

void draw_model(NJS_MODEL *model)
{
    int i = model_count++ % 4;

    CHECK_PTR(model, &models[i]);
    model_at[i] = placed(0.0F, 0.0F, 0.0F);
    model_top[i] = placed(0.0F, 1.0F, 0.0F);
}

/* the barrel, the rest of its node and the rest of the cannon */
void draw_tree(NJS_OBJECT *object)
{
    int i = tree_count++ % 3;

    CHECK_PTR(object, &nodes[3 + i]);
    tree_at[i] = placed(0.0F, 0.0F, 0.0F);
    tree_top[i] = placed(0.0F, 1.0F, 0.0F);
}

static void grow(void)
{
    int i;

    memset(nodes, 0, sizeof nodes);
    for (i = 0; i < 3; i++) {
        nodes[i].model = &models[i + 1];
    }
    node_pos[0] = node_pos[2] = 0.0F;
    node_pos[1] = 7.0F;
    memcpy(nodes[1].pos, node_pos, sizeof node_pos);
    cannon_h_object.model = &models[0];
    cannon_h_object.child = &nodes[0];
    nodes[0].sibling = &nodes[1];
    nodes[1].sibling = &nodes[2];
    nodes[2].child = &nodes[3];
    nodes[3].sibling = &nodes[4];
    nodes[2].sibling = &nodes[5];
}

/* a cannon at the origin before its first step, and player 0 near it */
static void raise_cannon(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.0F);
    grow();
    memset(heroes, 0, sizeof heroes);
    memset(rocket_bodies, 0, sizeof rocket_bodies);
    memset(rockets, 0, sizeof rockets);
    cannon_h_motion.nbFrame = FRAMES;
    player_work[0] = &heroes[0];
    player_work[1] = &heroes[1];
    leaves = editing = viewed = FALSE;
    nearest_slot = 0;
    shots = wrecks = blasts = puffs = turn_sounds = turn_volume = 0;
    fire_sounds = break_sounds = 0;
    motions = model_count = tree_count = 0;
    task_create(TASK_WORK, 2, cannon_step);
    /* collision_init sets task_work's, which lies elsewhere in a build whose
     * pointers are wider than the game's */
    GUN->collision = &children[0].collision;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

static void enter(int mode)
{
    GUN->mode = (Sint8)mode;
    GUN->timer = 0;
}

/* the steps it stays in its mode */
static int until_change(void)
{
    int mode = GUN->mode, count = 0;

    while (GUN->mode == mode) {
        STEP_CHILD(0);
        CHECK(++count < 500);
    }
    CHECK_INT(GUN->timer, 0);
    return count;
}

/* the shell it fired comes to where it was fired at, 10 across a step and
 * 0.1 a step faster down */
static void check_arc(void)
{
    Float x = fired_at.x - fired_from.x, z = fired_at.z - fired_from.z;
    Float steps = sqrtf((x * x) + (z * z)) / 10.0F;

    CHECK_NEAR(fired_speed.x * steps, x, 0.05F);
    CHECK_NEAR(fired_speed.z * steps, z, 0.05F);
    CHECK_NEAR((fired_speed.y * steps) - (0.05F * steps * steps),
               fired_at.y - fired_from.y, 0.05F);
}

/* the steps it takes to turn by so much */
static int steps_to_turn(int left, int step)
{
    return ((left < 0 ? -left : left) + step - 1) / step;
}

/* ---- its life ------------------------------------------------------------ */

TEST(it_does_nothing_in_the_editor_or_as_it_leaves)
{
    raise_cannon();
    leaves = TRUE;
    run(1);
    CHECK(children[0].task.step == cannon_step);
    leaves = FALSE;
    viewed = editing = TRUE;
    run(1);
    CHECK(children[0].task.step != cannon_step);
    CHECK_INT(children[0].collision.count, 0);
    run(1);
    CHECK_INT(motions, 1); /* but draw */
    CHECK_INT(registered, 0);
    CHECK_INT(GUN->timer, 0);
    editing = FALSE;
    leaves = TRUE;
    run(1);
    children[0].task.draw(&children[0].task);
    CHECK_INT(motions, 1);
    CHECK_INT(registered, 0);
}

TEST(it_starts_closed_and_level)
{
    raise_cannon();
    heroes[0].pos.x = 2000.0F;
    GUN->ang.x = GUN->ang.y = GUN->ang.z = 5;
    run(1);
    CHECK_INT(GUN->mode, 0);
    CHECK_INT(GUN->ang.x, 0);
    CHECK_INT(GUN->ang.y, 5);
    CHECK_INT(GUN->ang.z, 0);
    CHECK_INT(children[0].collision.count, 1);
    CHECK_FLOAT(GUN->collision->radius, 129600.0F);
    run(3);
    CHECK_INT(GUN->mode, 0);
    CHECK_INT(registered, 3);
    children[0].task.destructor(&children[0].task);
}

TEST(it_opens_and_aims_ahead)
{
    raise_cannon();
    GUN->ang.y = 0x1234;
    run(1);
    enter(1);
    GUN->aim[0] = 77;
    CHECK_INT(until_change(), FRAMES);
    CHECK_INT(GUN->mode, PICK);
    CHECK_INT(GUN->aim[0], 0);
    CHECK_INT(GUN->aim[1], 0x1234);
    CHECK_INT(turn_sounds, FRAMES);
    CHECK_INT(turn_volume, 96);
}

TEST(it_picks_again_past_its_reload)
{
    raise_cannon();
    run(1);
    enter(RELOAD);
    CHECK_INT(until_change(), RELOAD_STEPS + 1);
    CHECK_INT(GUN->mode, PICK);
}

TEST(the_barrel_springs_home_faster_from_behind)
{
    raise_cannon();
    heroes[0].pos.x = 2000.0F;
    run(1);
    GUN->recoil = 10.0F;
    GUN->recoil_speed = 1.0F;
    run(1);
    CHECK_NEAR(GUN->recoil_speed, 0.46F, 1e-5F);
    CHECK_NEAR(GUN->recoil, 10.46F, 1e-5F);
    GUN->recoil = -10.0F;
    GUN->recoil_speed = -1.0F;
    run(1);
    CHECK_NEAR(GUN->recoil_speed, 0.0F, 1e-6F);
    GUN->recoil = -10.0F;
    GUN->recoil_speed = 0.0F;
    run(1);
    CHECK_NEAR(GUN->recoil, -9.08F, 1e-5F);
}

/* ---- the rockets --------------------------------------------------------- */

/* a flying rocket at x, y up its height and z, in slot */
static void launch(int i, int slot, Float x, Float y, Float z)
{
    rockets[slot] = &rocket_bodies[i];
    rocket_bodies[i].state = ROCKET_FLYING;
    rocket_bodies[i].pos.x = GUN->pos.x + x;
    rocket_bodies[i].pos.y = GUN->pos.y + (y * UP);
    rocket_bodies[i].pos.z = GUN->pos.z + z;
}

/* an open cannon at 1000, 2000, 3000, its barrel level along z */
static void open_cannon(void)
{
    raise_cannon();
    GUN->pos.x = 1000.0F;
    GUN->pos.y = 2000.0F;
    GUN->pos.z = 3000.0F;
    run(1);
    enter(RELOAD);
}

TEST(a_rocket_into_the_barrel_breaks_it)
{
    open_cannon();
    viewed = TRUE;
    launch(0, ROCKET_COUNT - 1, ROCKET_IN_BARREL - 1.0F, 193.0F, 312.0F);
    run(1);
    CHECK_INT(GUN->mode, BROKEN);
    CHECK_INT(GUN->timer, 0);
    CHECK_INT(blasts, 1);
    CHECK_INT(wrecks, 1);
    CHECK_INT(break_sounds, 1);
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == act_step);
    CHECK_INT(puffs, 0);
    CHECK_INT(rocket_bodies[0].state, ROCKET_FLYING);
    CHECK_INT(model_count, 4);
    run(2);
    children[0].task.draw(&children[0].task);
    CHECK_INT(blasts, 1);
    CHECK_INT(registered, 1);
    CHECK_INT(model_count, 4);
}

TEST(a_rocket_elsewhere_flies_on_or_loses_its_rider)
{
    static const struct {
        Float x, y, z;
        Bool off;
    } cases[] = {
        {0.0F, 0.0F, 299.0F, TRUE}, /* near the cannon itself */
        {0.0F, 0.0F, 301.0F, FALSE},
        {0.0F, 180.0F, 100.0F, TRUE}, /* in the barrel's root, but near */
        {ROCKET_IN_BARREL + 1.0F, 193.0F, 312.0F, NEAR_BARREL != 0},
        {NEAR_BARREL - 1.0F, 193.0F, 312.0F, NEAR_BARREL != 0},
        {NEAR_BARREL + ROCKET_IN_BARREL + 1.0F, 193.0F, 312.0F, FALSE},
        {0.0F, 195.0F, 365.0F, FALSE}, /* before its mouth */
        {0.0F, 175.0F, -310.0F, FALSE}, /* behind it */
    };
    int i;

    for (i = 0; i < 8; i++) {
        if (NEAR_BARREL == 0 && i == 4) {
            continue;
        }
        open_cannon();
        launch(0, 0, cases[i].x, cases[i].y, cases[i].z);
        run(1);
        CHECK_INT(GUN->mode, RELOAD);
        CHECK_INT(puffs, cases[i].off);
        CHECK_INT(rocket_bodies[0].state,
                  ROCKET_FLYING | (cases[i].off ? ROCKET_RELEASE : 0));
    }
}

TEST(a_rocket_yet_to_fly_is_nothing)
{
    open_cannon();
    launch(0, 3, 0.0F, 0.0F, 0.0F);
    rocket_bodies[0].state = (Uint8)~ROCKET_FLYING;
    run(1);
    CHECK_INT(puffs, 0);
}

TEST(rockets_after_the_one_that_breaks_it_fly_on)
{
    open_cannon();
    launch(0, 1, 0.0F, 0.0F, 0.0F);
    launch(1, 2, 20.0F, 193.0F, 312.0F);
    run(1);
    CHECK_INT(puffs, 1);
    CHECK_INT(blasts, 1);
    open_cannon();
    launch(1, 1, 20.0F, 193.0F, 312.0F);
    launch(0, 2, 0.0F, 0.0F, 0.0F);
    run(1);
    CHECK_INT(puffs, 0);
    CHECK_INT(blasts, 1);
}

TEST(the_barrel_takes_rockets_where_it_points)
{
    open_cannon();
    GUN->ang.y = 0x1000; /* its own turn is nothing to the barrel */
    GUN->aim[1] = 0x4000;
    launch(0, 0, 312.0F, 193.0F, 20.0F);
    run(1);
    CHECK_INT(blasts, 1);
    open_cannon();
    GUN->aim[1] = 0x4000;
    launch(0, 0, 20.0F, 193.0F, 312.0F);
    run(1);
    CHECK_INT(blasts, 0);
    open_cannon(); /* tipped, along which 0, 195, 360 is 0, -360, 195 */
    GUN->aim[0] = 0x4000;
    launch(0, 0, 20.0F, -340.0F, 194.0F);
    run(1);
    CHECK_INT(blasts, 1);
}

/* ---- its drawing --------------------------------------------------------- */

TEST(closed_or_opening_it_draws_its_motion)
{
    static const struct {
        int mode, timer;
        Float frame;
    } cases[] = {{0, 7, 0.0F}, {1, 0, 0.0F}, {1, 9, 9.0F}, {1, 10, 9.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        raise_cannon();
        run(1);
        viewed = TRUE;
        GUN->mode = (Sint8)cases[i].mode;
        GUN->timer = (Uint16)cases[i].timer;
        children[0].task.draw(&children[0].task);
        CHECK_INT(motions, 1);
        CHECK_INT(model_count, 0);
        CHECK_FLOAT(motion_frame, cases[i].frame);
        viewed = FALSE;
        children[0].task.draw(&children[0].task);
        CHECK_INT(motions, 1);
    }
}

TEST(open_it_draws_its_nodes)
{
    raise_cannon();
    run(1);
    viewed = TRUE;
    GUN->mode = RELOAD;
    GUN->pos.x = 100.0F;
    GUN->ang.y = 0x2000;
    GUN->aim[0] = 0x4000;
    GUN->aim[1] = 0x4000;
    GUN->recoil = 2.0F;
    children[0].task.draw(&children[0].task);
    CHECK_INT(motions, 0);
    CHECK_INT(model_count, 4);
    CHECK_INT(tree_count, 3);
    CHECK_AT(model_at[0], 100.0F, 0.0F, 0.0F);
    CHECK_AT(model_top[0], 100.0F, UP * 1.0F, 0.0F);
    CHECK_AT(model_at[1], 100.0F, 0.0F, 0.0F);
    CHECK_AT(model_at[2], 100.0F, UP * 7.0F, 0.0F);
    CHECK_AT(model_at[3], 100.0F, 0.0F, 0.0F);
    CHECK_AT(tree_at[0], 100.0F, UP * -2.0F, 0.0F);
    CHECK_AT(tree_top[0], 101.0F, UP * -2.0F, 0.0F); /* along its yaw */
    CHECK_AT(tree_at[1], 100.0F, UP * -2.0F, 0.0F);
    CHECK_AT(tree_at[2], 100.0F, 0.0F, 0.0F);
    CHECK_AT(tree_top[2], 100.0F, UP * 1.0F, 0.0F);
}

#endif
