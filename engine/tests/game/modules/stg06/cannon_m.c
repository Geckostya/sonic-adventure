/* modules/stg06/cannon_m.c: the cannon whose mark closes on the player's
 * floor */
#include "check.h"

#include <ninja.h>

#include "stg06/cannon_m.c"

#include "modules/b_chaos0/children.h"

#include <math.h>

#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define GUN ((struct cannon_m_work *)CHILD(0))
#define NODES 5
#define FRAMES 10
#define PITCH ((Sint16)GUN->aim.pitch)
#define YAW ((Sint16)GUN->aim.yaw)

static NJS_MATRIX stack[16];
static NJS_OBJECT nodes[NODES];
static NJS_MODEL models[NODES + 1];
static Float left_pos[3], right_pos[3];
static struct player players[2];
static struct task_work heroes[2];
static Bool leaves, editing, viewed, collapsed;
static int nearest_slot, looks, shots, hops, wrecks, blasts, gone;
static int turn_sounds, fire_sounds, break_sounds, spots;
static NJS_POINT3 fired_from, fired_at;
static NJS_VECTOR fired_speed;
static int motions, model_count;
static Float motion_frame;
static NJS_POINT3 model_at[NODES + 1], model_top[NODES + 1];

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

void placement_kill(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    gone++;
}

int player_nearest(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &GUN->pos);
    looks++;
    return nearest_slot;
}

struct player *player_get(Uint8 number)
{
    CHECK(number < 2);
    return &players[number];
}

Bool collapse_reached(Float x, Float y, Float z)
{
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y);
    CHECK_FLOAT(z, GUN->pos.z);
    return collapsed;
}

struct task *sky_deck_shell_fire(NJS_POINT3 *pos, NJS_POINT3 *target,
                                 NJS_VECTOR *speed, struct shell_spec *spec)
{
    CHECK_PTR(target, &GUN->mark);
    CHECK_PTR(spec, &cannon_m_shell);
    CHECK_FLOAT(spec->gravity, -0.27F);
    fired_from = *pos;
    fired_at = *target;
    fired_speed = *speed;
    shots++;
    return NULL;
}

void sky_deck_spot_draw(NJS_POINT3 *pos, Float sx, Float sy, Float sz)
{
    CHECK_PTR(pos, &GUN->mark);
    CHECK_FLOAT(sx, 1.0F);
    CHECK_FLOAT(sy, 1.0F);
    CHECK_FLOAT(sz, 1.0F);
    spots++;
}

struct task *sky_deck_debris_create(NJS_POINT3 *pos, struct angles *ang,
                                    NJS_VECTOR *speed, NJS_VECTOR *accel,
                                    Float floor, struct debris_spec *spec)
{
    CHECK_PTR(pos, &GUN->pos);
    CHECK_PTR(ang, &GUN->ang);
    CHECK_FLOAT(speed->x, 0.0F);
    CHECK_FLOAT(speed->y, 1.0F);
    CHECK_FLOAT(speed->z, 0.0F);
    CHECK_FLOAT(accel->x, 0.0F);
    CHECK_FLOAT(accel->y, -0.1F);
    CHECK_FLOAT(accel->z, 0.0F);
    CHECK_FLOAT(floor, GUN->pos.y);
    CHECK_PTR(spec, &cannon_m_debris);
    wrecks++;
    return NULL;
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y + 15.0F);
    CHECK_FLOAT(z, GUN->pos.z);
    CHECK_FLOAT(scale, 18.0F);
    blasts++;
}

void sky_deck_hop(struct task_work *work)
{
    CHECK_PTR(work, CHILD(0));
    hops++;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y);
    CHECK_FLOAT(z, GUN->pos.z);
    if (se == SE_CANNON_FIRE) {
        CHECK_INT(volume, 64);
        fire_sounds++;
    } else {
        CHECK_INT(se, SE_CANNON_BREAK);
        CHECK_INT(volume, 32);
        break_sounds++;
    }
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(se, SE_TURRET);
    CHECK_INT(id, (int)(size_t)&children[0].task);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y);
    CHECK_FLOAT(z, GUN->pos.z);
    CHECK_INT(updates, 2);
    turn_sounds++;
    return 0;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y);
    CHECK_FLOAT(z, GUN->pos.z);
    CHECK_FLOAT(radius, 70.0F);
    return viewed;
}

void draw_motion(NJS_OBJECT *object, NJS_MOTION *motion, Float frame)
{
    CHECK_PTR(object, &cannon_m_object);
    CHECK_PTR(motion, &cannon_m_motion);
    motion_frame = frame;
    motions++;
}

void draw_model(NJS_MODEL *model)
{
    int i = model_count++ % (NODES + 1);

    CHECK_PTR(model, &models[i]);
    model_at[i] = placed(0.0F, 0.0F, 0.0F);
    model_top[i] = placed(0.0F, 1.0F, 0.0F);
}

/* three nodes down to the barrel, which has two siblings */
static void grow(void)
{
    int i;

    memset(nodes, 0, sizeof nodes);
    for (i = 0; i < NODES; i++) {
        nodes[i].model = &models[i + 1];
    }
    left_pos[0] = 3.0F;
    right_pos[0] = -3.0F;
    memcpy(nodes[3].pos, left_pos, sizeof left_pos);
    memcpy(nodes[4].pos, right_pos, sizeof right_pos);
    cannon_m_object.model = &models[0];
    cannon_m_object.child = &nodes[0];
    nodes[0].child = &nodes[1];
    nodes[1].child = &nodes[2];
    nodes[2].sibling = &nodes[3];
    nodes[3].sibling = &nodes[4];
}

/* a cannon at the origin after its first step, and player 0 200 ahead on a
 * level floor */
static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    grow();
    memset(players, 0, sizeof players);
    memset(heroes, 0, sizeof heroes);
    cannon_m_motion.nbFrame = FRAMES;
    player_work[0] = &heroes[0];
    player_work[1] = &heroes[1];
    heroes[0].pos.z = 200.0F;
    leaves = editing = viewed = collapsed = FALSE;
    nearest_slot = looks = shots = hops = wrecks = blasts = gone = 0;
    turn_sounds = fire_sounds = break_sounds = spots = 0;
    motions = model_count = 0;
    cannon_m_shell.gravity = -0.1F;
    task_create(TASK_WORK, 2, cannon_m_step);
    CHILD(0)->ang.x = CHILD(0)->ang.z = 0;
    STEP_CHILD(0);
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

/* ---- its life ------------------------------------------------------------ */

TEST(it_starts_closed)
{
    begin();
    CHECK_INT(GUN->mode, CANNON_WAIT);
    CHECK_INT(children[0].collision.count, 1);
    run(3);
    CHECK_INT(registered, 3);
    CHECK_INT(looks, 0);
    children[0].task.destructor(&children[0].task);
}

TEST(it_does_nothing_in_the_editor_or_as_it_leaves)
{
    begin();
    viewed = editing = TRUE;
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
    children_begin();
    task_create(TASK_WORK, 2, cannon_m_step);
    run(1);
    CHECK(children[0].task.step == cannon_m_step);
    leaves = FALSE;
    editing = TRUE;
    run(1);
    CHECK(children[0].task.step != cannon_m_step);
    CHECK_INT(children[0].collision.count, 0);
}

/* ---- the first mark ------------------------------------------------------ */

TEST(it_opens_for_a_floor_within_280)
{
    static const struct {
        Float z, up, floor;
        Bool opens;
    } cases[] = {{279.9F, 0.0F, 0.0F, TRUE},
                 {280.0F, 0.0F, 0.0F, FALSE},
                 {200.0F, 900.0F, 0.0F, TRUE}, /* his own height is nothing */
                 {200.0F, 0.0F, -190.0F, TRUE},
                 {200.0F, 0.0F, -200.0F, FALSE}};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        nearest_slot = 1; /* player 0 is near still */
        heroes[1].pos.z = cases[i].z;
        heroes[1].pos.y = cases[i].up;
        players[1].shadow.below = cases[i].floor;
        run(4);
        CHECK_INT(looks, 1);
        CHECK_INT(GUN->mode, cases[i].opens ? CANNON_OPEN : CANNON_WAIT);
        CHECK_INT(GUN->timer, cases[i].opens ? 0 : 4);
    }
}

TEST(its_first_mark_is_a_fall_from_rest_ahead)
{
    static const struct {
        Float floor, ahead;
    } cases[] = {{0.0F, 61.893F},
                 {-20.0F, 78.0F},
                 {34.0F, 0.0F},
                 {84.0F, -75.056F}}; /* behind, for a floor above its aim */
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        GUN->pos.x = 100.0F;
        GUN->pos.y = 200.0F;
        GUN->pos.z = 300.0F;
        GUN->ang.y = 0x4000;
        heroes[0].pos.x = 100.0F;
        heroes[0].pos.z = 200.0F;
        players[0].shadow.below = 200.0F + cases[i].floor;
        run(4);
        CHECK_INT(GUN->mode, CANNON_OPEN);
        CHECK_AT(GUN->mark, 100.0F + cases[i].ahead, 200.0F, 300.0F);
    }
}

TEST(opened_it_aims_at_the_first_mark)
{
    begin();
    players[0].shadow.below = -20.0F;
    GUN->ang.y = 0x4000;
    run(4);
    CHECK_INT(until_change(), 2 * FRAMES);
    CHECK_INT(turn_sounds, 2 * FRAMES);
    CHECK_INT(GUN->mode, CANNON_HOLD);
    CHECK_NEAR(PITCH, 14143, 2.0F); /* 77.69 degrees: 7.31 over level */
    CHECK_NEAR(YAW, 0x4000, 1.0F);
    CHECK_INT(until_change(), HOLD_STEPS + 1);
    CHECK_INT(GUN->mode, CANNON_AIM);
}

TEST(it_turns_back_from_a_hold_when_the_floor_gets_away)
{
    begin();
    enter(CANNON_HOLD);
    heroes[0].pos.z = 335.0F;
    run(5);
    CHECK_INT(GUN->mode, CANNON_HOLD);
    heroes[0].pos.z = 337.0F;
    run(1);
    CHECK_INT(GUN->mode, CANNON_RETURN);
    CHECK_INT(GUN->timer, 0);
}

/* ---- the aim ------------------------------------------------------------- */

TEST(the_mark_closes_on_the_floor)
{
    begin();
    enter(CANNON_AIM);
    GUN->mark.z = 100.0F;
    run(1);
    CHECK_AT(GUN->mark, 0.0F, 0.0F, 102.6F);
    GUN->mark.x = 3.0F;
    GUN->mark.y = 1.0F;
    GUN->mark.z = 196.0F;
    run(1); /* 0.4 of the way, which is under 2.6 */
    CHECK_AT(GUN->mark, 1.8F, 0.6F, 197.6F);
    GUN->mark.x = 30.0F;
    GUN->mark.y = 0.0F;
    GUN->mark.z = 160.0F;
    run(1); /* along 3 and 4 */
    CHECK_AT(GUN->mark, 28.44F, 0.0F, 162.08F);
}

TEST(it_fires_at_the_mark_after_100_steps)
{
    Float steps;

    begin();
    enter(CANNON_AIM);
    GUN->mark.z = 60.0F;
    CHECK_INT(until_change(), AIM_STEPS + 1);
    CHECK_INT(GUN->mode, CANNON_FIRE);
    CHECK_INT(fire_sounds, 1);
    CHECK_INT(shots, 0);
    CHECK_NEAR(GUN->recoil_speed, -7.28F, 1e-5F);
    CHECK_NEAR(GUN->recoil, -7.28F, 1e-5F);
    until_change();
    CHECK_INT(GUN->mode, CANNON_RETURN);
    CHECK_INT(shots, 1);
    CHECK_AT(fired_at, 0.0F, 0.0F, 200.0F);
    /* it leaves the muzzle, 33 along the barrel from 50 up, and 0.27 over */
    CHECK_NEAR(fired_from.y, 50.27F + (33.0F * cosf((Float)PITCH / 10430.378F)),
               1e-2F);
    CHECK_NEAR(fired_from.z, 33.0F * sinf((Float)PITCH / 10430.378F), 1e-2F);
    CHECK_NEAR(fired_speed.z, 3.9F, 1e-4F);
    steps = (200.0F - fired_from.z) / 3.9F;
    CHECK_NEAR((fired_speed.y * steps) - (0.135F * steps * steps),
               -fired_from.y, 1e-2F);
}

TEST(it_fires_early_when_the_floor_gets_away)
{
    static const struct {
        Float z, floor;
        Bool fires;
    } cases[] = {{335.0F, 0.0F, FALSE},   {337.0F, 0.0F, TRUE},
                 {200.0F, 29.9F, FALSE},  {200.0F, 30.1F, TRUE},
                 {200.0F, -29.9F, FALSE}, {200.0F, -30.1F, TRUE}};
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        enter(CANNON_AIM);
        GUN->mark.z = 100.0F;
        heroes[0].pos.z = cases[i].z;
        players[0].shadow.below = cases[i].floor;
        run(1);
        CHECK_INT(GUN->mode, cases[i].fires ? CANNON_FIRE : CANNON_AIM);
        CHECK_INT(fire_sounds, cases[i].fires);
        if (cases[i].fires) {
            CHECK_FLOAT(GUN->mark.z, 100.0F);
        }
    }
}

TEST(it_cant_fire_at_its_own_foot)
{
    begin();
    enter(CANNON_AIM);
    heroes[0].pos.z = 20.0F;
    GUN->mark.z = 20.0F;
    run(300);
    CHECK_INT(GUN->mode, CANNON_AIM);
    CHECK_INT(PITCH, PITCH_LOWEST);
    heroes[0].pos.z = 400.0F; /* it kicks, but no shell leaves */
    run(1);
    CHECK_INT(GUN->mode, CANNON_FIRE);
    until_change();
    CHECK_INT(GUN->mode, CANNON_RETURN);
    CHECK_INT(shots, 0);
}

TEST(it_aims_round_itself)
{
    static const struct {
        Float x, z;
        int yaw;
    } cases[] = {{200.0F, 0.0F, 0x4000},
                 {-200.0F, 0.0F, -0x4000},
                 {-141.42F, -141.42F, -0x6000}};
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        GUN->ang.y = 0x1000; /* its own turn is nothing to the aim */
        enter(CANNON_AIM);
        heroes[0].pos.x = GUN->mark.x = cases[i].x;
        heroes[0].pos.z = GUN->mark.z = cases[i].z;
        run(1);
        CHECK_NEAR(YAW, cases[i].yaw, 1.0F);
        /* it rises at 6.26 for 23.2 steps: 72.5 up in 90.4 */
        CHECK_NEAR(PITCH, (85.0F - 38.75F) * 182.044F, 60.0F);
    }
}

/* ---- the way back -------------------------------------------------------- */

TEST(it_turns_back_once_the_barrel_settles)
{
    int side;

    for (side = -1; side <= 1; side += 2) {
        begin();
        enter(CANNON_RETURN);
        GUN->ang.y = 0x7f00; /* the yaw goes over the half turn */
        GUN->aim.pitch = (Uint16)(PITCH_LEVEL + (side * 1000));
        GUN->aim.yaw = (Uint16)(0x7f00 + (side * 2000));
        GUN->recoil_speed = 1.0F;
        GUN->recoil = 0.0F;
        run(1);
        CHECK_INT(PITCH, PITCH_LEVEL + (side * 1000));
        GUN->recoil_speed = 0.0F;
        GUN->recoil = 0.0F;
        run(1);
        CHECK_INT(PITCH, PITCH_LEVEL + (side * (1000 - RETURN_SPEED)));
        CHECK_INT(GUN->aim.yaw,
                  (Uint16)(0x7f00 + (side * (2000 - RETURN_SPEED))));
        CHECK_INT(until_change(), 3);
        CHECK_INT(PITCH, PITCH_LEVEL + (side * (1000 - RETURN_SPEED)));
        CHECK_INT(GUN->aim.yaw,
                  (Uint16)(0x7f00 + (side * (2000 - (3 * RETURN_SPEED)))));
        CHECK_INT(GUN->mode, CANNON_CLOSE);
        CHECK_INT(until_change(), 2 * FRAMES);
        CHECK_INT(GUN->mode, CANNON_WAIT);
    }
}

TEST(the_barrel_springs_home_faster_from_behind)
{
    begin();
    GUN->recoil = 10.0F;
    run(1);
    CHECK_NEAR(GUN->recoil_speed, -2.73F, 1e-5F);
    CHECK_NEAR(GUN->recoil, 7.27F, 1e-5F);
    GUN->recoil = -10.0F;
    GUN->recoil_speed = 0.0F;
    run(1);
    CHECK_NEAR(GUN->recoil_speed, 6.37F, 1e-5F);
    CHECK_NEAR(GUN->recoil, -3.63F, 1e-5F);
}

/* ---- its end ------------------------------------------------------------- */

TEST(a_hit_or_the_collapse_breaks_it)
{
    int how; /* a hit, the collapse, both */

    for (how = 1; how <= 3; how++) {
        begin();
        viewed = TRUE;
        GUN->pos.x = 3.0F;
        GUN->pos.y = 4.0F;
        GUN->pos.z = 5.0F;
        GUN->flags = (how & 1) ? COLLISION_DAMAGED : 0;
        collapsed = how >= 2;
        run(1);
        CHECK_INT(GUN->mode, CANNON_BROKEN);
        CHECK_INT(wrecks, 1);
        CHECK_INT(blasts, 1);
        CHECK_INT(gone, 1);
        CHECK_INT(hops, how & 1);
        CHECK_INT(break_sounds, 1);
        CHECK_INT(registered, 0);
        run(2);
        children[0].task.draw(&children[0].task);
        CHECK_INT(wrecks, 1);
        CHECK_INT(motions, 1);
        CHECK_INT(GUN->timer, 0);
    }
}

/* ---- its drawing --------------------------------------------------------- */

TEST(closed_opening_or_closing_it_draws_its_motion)
{
    static const struct {
        int mode, timer;
        Float frame;
    } cases[] = {{CANNON_WAIT, 7, 0.0F},   {CANNON_OPEN, 1, 0.5F},
                 {CANNON_OPEN, 18, 9.0F},  {CANNON_OPEN, 19, 9.0F},
                 {CANNON_CLOSE, 0, 9.0F},  {CANNON_CLOSE, 1, 8.5F},
                 {CANNON_CLOSE, 18, 0.0F}, {CANNON_CLOSE, 19, 0.0F}};
    int i;

    for (i = 0; i < 8; i++) {
        begin();
        viewed = TRUE;
        GUN->mode = (Sint8)cases[i].mode;
        GUN->timer = (Uint16)cases[i].timer;
        children[0].task.draw(&children[0].task);
        CHECK_INT(motions, 1);
        CHECK_INT(model_count + spots, 0);
        CHECK_FLOAT(motion_frame, cases[i].frame);
        viewed = FALSE;
        children[0].task.draw(&children[0].task);
        CHECK_INT(motions, 1);
    }
}

TEST(open_it_draws_its_nodes)
{
    int i;

    begin();
    viewed = TRUE;
    GUN->mode = CANNON_AIM;
    GUN->pos.x = 100.0F;
    GUN->ang.y = 0x2000;
    GUN->aim.yaw = 0x4000;
    GUN->aim.pitch = 0x4000;
    GUN->recoil = 2.0F;
    children[0].task.draw(&children[0].task);
    CHECK_INT(spots, 1);
    CHECK_INT(model_count, NODES + 1);
    for (i = 0; i < 3; i++) {
        CHECK_AT(model_at[i], 100.0F, 0.0F, 0.0F);
        CHECK_AT(model_top[i], 100.0F, 1.0F, 0.0F);
    }
    CHECK_AT(model_at[3], 102.0F, 50.0F, 0.0F);
    CHECK_AT(model_top[3], 103.0F, 50.0F, 0.0F);
    CHECK_AT(model_at[4], 100.0F, 0.0F, -3.0F);
    CHECK_AT(model_at[5], 100.0F, 0.0F, 3.0F);
    GUN->mode = CANNON_RETURN;
    children[0].task.draw(&children[0].task);
    CHECK_INT(spots, 1);
    CHECK_INT(model_count, 2 * (NODES + 1));
}
