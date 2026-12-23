/* the cases of Sky Deck's sweeping turrets, cannon_s1 and cannon_s2, which
 * share their modes. a test includes its game's file, and defines the names
 * and numbers its turret has:
 * TURRET_WORK, turret_step, turret_object, turret_motion, turret_debris: its
 *   own
 * TURNS, SWEEPS: the steps that turn the barrel out from the middle, and
 *   across
 * REST_MODE: the mode after it closes
 * MUZZLE_X, _Y, _Z: the left muzzle ahead of an unturned turret at the origin
 * MARK_LIFT: how far above the surface its shots land */
#ifndef TESTS_GAME_STG06_TURRET_CASES_H
#define TESTS_GAME_STG06_TURRET_CASES_H

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define GUN ((struct TURRET_WORK *)CHILD(0))
#define FRAMES 10

static NJS_MATRIX stack[16];
static NJS_OBJECT pivot, barrel, side_tree;
static NJS_MODEL models[3];
static Float pivot_pos[3], no_pos[3];
static struct player players[2];
static struct task_work heroes[2];
static Bool leaves, editing, viewed, collapsed;
static int nearest_slot, looks;
static int shots, hops, wrecks, blasts, gone;
static NJS_POINT3 shot_from[2], shot_to[2], asked;
static struct {
    Bool found;
    Float level;
} below, above;
static int sounds, last_sound, last_volume;
static int motions, model_count, tree_count;
static Float motion_frame;
static NJS_POINT3 model_at[3], model_side[3], tree_at;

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

Bool ground_find_sides(struct sides_query *result)
{
    asked = result->pos;
    result->sides[SIDE_BELOW].found = below.found;
    result->sides[SIDE_BELOW].level = below.level;
    result->sides[SIDE_ABOVE].found = above.found;
    result->sides[SIDE_ABOVE].level = above.level;
    return below.found || above.found;
}

int sky_deck_shot_fire(NJS_POINT3 *from, NJS_POINT3 *to, Float scale)
{
    CHECK_FLOAT(scale, 3.0F);
    shot_from[shots % 2] = *from;
    shot_to[shots % 2] = *to;
    shots++;
    return 1;
}

struct task *sky_deck_debris_create(NJS_POINT3 *pos, struct angles *ang,
                                    NJS_VECTOR *speed, NJS_VECTOR *accel,
                                    Float floor, struct debris_spec *spec)
{
    CHECK_PTR(pos, &GUN->pos);
    CHECK_PTR(ang, &GUN->ang);
    CHECK_FLOAT(speed->x, 0.0F);
    CHECK_FLOAT(speed->y, 0.0F);
    CHECK_FLOAT(speed->z, 0.0F);
    CHECK_FLOAT(accel->x, 0.0F);
    CHECK_FLOAT(accel->y, -0.1F);
    CHECK_FLOAT(accel->z, 0.0F);
    CHECK_FLOAT(floor, GUN->pos.y);
    CHECK_PTR(spec, &turret_debris);
    wrecks++;
    return NULL;
}

void explosion_create_at(Float x, Float y, Float z, Float scale)
{
    CHECK_FLOAT(x, GUN->pos.x);
    CHECK_FLOAT(y, GUN->pos.y + BREAK_UP);
    CHECK_FLOAT(z, GUN->pos.z);
    CHECK_FLOAT(scale, BREAK_BLAST);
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
    last_sound = se;
    last_volume = volume;
    sounds++;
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
    CHECK_PTR(object, &turret_object);
    CHECK_PTR(motion, &turret_motion);
    motion_frame = frame;
    motions++;
}

void draw_model(NJS_MODEL *model)
{
    int i = model_count++ % 3;

    CHECK_PTR(model, &models[i]);
    model_at[i] = placed(0.0F, 0.0F, 0.0F);
    model_side[i] = placed(1.0F, 0.0F, 0.0F);
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &side_tree);
    tree_at = placed(0.0F, 0.0F, 0.0F);
    tree_count++;
}

/* a turret at the origin, after its first step, and player 0 before it */
static void begin(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    memset(players, 0, sizeof players);
    memset(heroes, 0, sizeof heroes);
    memset(&pivot, 0, sizeof pivot);
    memset(&barrel, 0, sizeof barrel);
    turret_object.model = &models[0];
    turret_object.child = &pivot;
    pivot.model = &models[1];
    pivot.child = &barrel;
    pivot.sibling = &side_tree;
    barrel.model = &models[2];
    pivot_pos[0] = pivot_pos[2] = 0.0F;
    pivot_pos[1] = 20.0F;
    memcpy(pivot.pos, pivot_pos, sizeof pivot_pos);
    memcpy(barrel.pos, no_pos, sizeof no_pos);
    turret_motion.nbFrame = FRAMES;
    player_work[0] = &heroes[0];
    player_work[1] = &heroes[1];
    heroes[0].pos.z = 50.0F;
    leaves = editing = viewed = collapsed = FALSE;
    nearest_slot = looks = 0;
    shots = hops = wrecks = blasts = gone = 0;
    below.found = above.found = FALSE;
    below.level = above.level = 0.0F;
    sounds = last_sound = last_volume = 0;
    motions = model_count = tree_count = 0;
    task_create(TASK_WORK, 2, turret_step);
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
    CHECK(children[0].task.step != turret_step);
    run(3);
    CHECK_INT(registered, 3);
    CHECK_INT(GUN->timer, 3);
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
    task_create(TASK_WORK, 2, turret_step);
    run(1);
    CHECK(children[0].task.step == turret_step);
    leaves = FALSE;
    editing = TRUE;
    run(1);
    CHECK(children[0].task.step != turret_step);
    CHECK_INT(children[0].collision.count, 0);
}

/* ---- the wait ------------------------------------------------------------ */

TEST(it_opens_on_its_fourth_step)
{
    begin();
    CHECK_INT(until_change(), 4);
    CHECK_INT(GUN->mode, CANNON_OPEN);
    CHECK_INT(looks, 1);
    CHECK_INT(sounds, 1);
    CHECK_INT(last_sound, SE_TURRET);
    CHECK_INT(last_volume, 0);
}

TEST(it_opens_for_a_player_near_on_his_floor)
{
    static const struct {
        Float up, floor, off; /* off TURRET_NEAR, along z */
        Bool opens;
    } cases[] = {{0.0F, 0.0F, 0.0F, TRUE},
                 {0.0F, 0.0F, 0.1F, FALSE},
                 {500.0F, 0.0F, -1.0F, TRUE}, /* his own height is nothing */
                 {0.0F, 30.0F, -1.0F, FALSE},
                 {0.0F, -30.0F, -1.0F, FALSE}};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        nearest_slot = 1; /* player 0 is near still */
        heroes[1].pos.y = cases[i].up;
        heroes[1].pos.z = TURRET_NEAR + cases[i].off;
        players[1].shadow.below = cases[i].floor;
        run(4);
        CHECK_INT(GUN->mode, cases[i].opens ? CANNON_OPEN : CANNON_WAIT);
        CHECK_INT(GUN->timer, 0);
        run(4);
        CHECK_INT(looks, cases[i].opens ? 1 : 2);
    }
}

TEST(it_opens_for_a_player_within_45_degrees_of_its_front)
{
    static const struct {
        Float x, z;
        int yaw;
        Bool opens;
        int side;
    } cases[] = {{0.0F, 50.0F, 0, TRUE, -1},
                 {1.0F, 50.0F, 0, TRUE, 1},
                 {-1.0F, 50.0F, 0, TRUE, -1},
                 {49.0F, 50.0F, 0, TRUE, 1},
                 {-49.0F, 50.0F, 0, TRUE, -1},
                 {51.0F, 50.0F, 0, FALSE, 0},
                 {-51.0F, 50.0F, 0, FALSE, 0},
                 {0.0F, -50.0F, 0, FALSE, 0},
                 {50.0F, 1.0F, 0x4000, TRUE, -1},
                 {-1.0F, -50.0F, 0x8000, TRUE, 1}, /* round the back */
                 {1.0F, -50.0F, 0x8000, TRUE, -1},
                 {0.0F, 50.0F, 0x4000, FALSE, 0}};
    int i;

    for (i = 0; i < 12; i++) {
        begin();
        heroes[0].pos.x = cases[i].x;
        heroes[0].pos.z = cases[i].z;
        GUN->ang.y = cases[i].yaw;
        run(4);
        CHECK_INT(GUN->mode, cases[i].opens ? CANNON_OPEN : CANNON_WAIT);
        CHECK_INT(GUN->start_side, cases[i].side);
        CHECK_INT(GUN->timer, 0);
        CHECK_INT(sounds, cases[i].opens);
    }
}

/* ---- the sweep ----------------------------------------------------------- */

TEST(it_goes_round_its_modes)
{
    int side;

    for (side = -1; side <= 1; side += 2) {
        begin();
        enter(CANNON_OPEN);
        GUN->start_side = (Sint8)side;
        GUN->ang.z = 0x1234;
        CHECK_INT(until_change(), FRAMES);
        CHECK_INT(GUN->mode, CANNON_TURN);
        CHECK_INT(GUN->ang.z, 0);
        CHECK_INT(until_change(), TURNS + 1);
        CHECK_INT(GUN->mode, CANNON_SWEEP);
        CHECK_INT((Sint16)GUN->ang.z, side * TURNS * TURN_SPEED);
        CHECK_INT(until_change(), SWEEPS + 1);
        CHECK_INT(GUN->mode, CANNON_CENTER);
        CHECK_INT((Sint16)GUN->ang.z, side * (TURNS - SWEEPS) * TURN_SPEED);
        CHECK_INT(until_change(), TURNS + 1);
        CHECK_INT(GUN->mode, CANNON_CLOSE);
        CHECK_INT((Sint16)GUN->ang.z, 0);
        CHECK_INT(until_change(), FRAMES);
        CHECK_INT(GUN->mode, REST_MODE);
        CHECK_INT(shots, 0); /* over nothing */
        CHECK_INT(sounds, 0);
    }
}

TEST(a_turn_takes_two_steps_at_least)
{
    begin();
    enter(CANNON_TURN);
    GUN->start_side = 1;
    GUN->ang.z = TURRET_ARC;
    CHECK_INT(until_change(), 2);
    CHECK_INT(GUN->ang.z, TURRET_ARC);
}

/* no turn from the middle leaves such a gap */
TEST(a_gap_of_just_a_steps_turn_holds_it_for_good)
{
    begin();
    enter(CANNON_TURN);
    GUN->start_side = 1;
    GUN->ang.z = TURRET_ARC - TURN_SPEED;
    run(300);
    CHECK_INT(GUN->mode, CANNON_TURN);
    CHECK_INT(GUN->ang.z, TURRET_ARC - TURN_SPEED);
}

TEST(a_centering_overshoots_from_the_left)
{
    begin();
    enter(CANNON_CENTER);
    GUN->ang.z = -100; /* not taken for near */
    CHECK_INT(until_change(), 2);
    CHECK_INT(GUN->ang.z, TURN_SPEED - 100);
    enter(CANNON_CENTER);
    GUN->ang.z = TURN_SPEED - 1;
    CHECK_INT(until_change(), 1);
    CHECK_INT(GUN->ang.z, TURN_SPEED - 1);
    enter(CANNON_CENTER);
    GUN->ang.z = TURN_SPEED;
    CHECK_INT(until_change(), 2);
    CHECK_INT(GUN->ang.z, 0);
}

TEST(a_rest_ends_past_its_steps)
{
    begin();
    enter(CANNON_REST);
    CHECK_INT(until_change(), REST_STEPS + 1);
    CHECK_INT(GUN->mode, CANNON_WAIT);
}

/* a step of the sweep whose barrel comes to the middle */
static void sweep_through_the_middle(void)
{
    enter(CANNON_SWEEP);
    GUN->start_side = 1;
    GUN->ang.z = TURN_SPEED;
    run(1);
}

TEST(it_fires_a_pair_ahead)
{
    begin();
    below.found = TRUE;
    below.level = -7.0F;
    sweep_through_the_middle();
    CHECK_INT(shots, 2);
    CHECK_INT(sounds, 1);
    CHECK_AT(asked, 0.0F, 20.0F, SHOT_REACH + 5.0F);
    CHECK_AT(shot_from[0], MUZZLE_X, MUZZLE_Y, MUZZLE_Z);
    CHECK_AT(shot_from[1], -(MUZZLE_X), MUZZLE_Y, MUZZLE_Z);
    CHECK_AT(shot_to[0], -SHOT_SIDE, -7.0F + MARK_LIFT, SHOT_REACH + 5.0F);
    CHECK_AT(shot_to[1], SHOT_SIDE, -7.0F + MARK_LIFT, SHOT_REACH + 5.0F);
}

TEST(its_shots_turn_with_its_body_and_barrel)
{
    begin();
    below.found = TRUE;
    GUN->pos.x = 100.0F;
    GUN->pos.y = 200.0F;
    GUN->pos.z = 300.0F;
    GUN->ang.y = 0x4000;
    rolls[1] = 0.0F; /* the nearest */
    sweep_through_the_middle();
    CHECK_AT(asked, 100.0F + SHOT_REACH, 220.0F, 300.0F);
    CHECK_AT(shot_from[0], 100.0F + MUZZLE_Z, 200.0F + MUZZLE_Y,
             300.0F - (MUZZLE_X));
    CHECK_AT(shot_to[0], 100.0F + SHOT_REACH, MARK_LIFT, 300.0F + SHOT_SIDE);
    begin();
    below.found = TRUE;
    enter(CANNON_SWEEP);
    GUN->start_side = -1; /* it's at the end already */
    GUN->ang.z = TURRET_ARC;
    rolls[1] = 0.0F;
    run(1);
    CHECK_AT(asked, 0.70711F * SHOT_REACH, 20.0F, 0.70711F * SHOT_REACH);
    CHECK_AT(shot_from[0], 0.70711F * (MUZZLE_X + MUZZLE_Z), MUZZLE_Y,
             0.70711F * (MUZZLE_Z - (MUZZLE_X)));
}

TEST(it_holds_its_fire_by_chance)
{
    begin();
    below.found = TRUE;
    rolls[0] = HOLD_FIRE - 0.01F;
    sweep_through_the_middle();
    CHECK_INT(shots, 0);
    CHECK_INT(roll, 1);
    begin();
    below.found = TRUE;
    rolls[0] = HOLD_FIRE + 0.01F;
    sweep_through_the_middle();
    CHECK_INT(shots, 2);
}

TEST(its_shots_land_on_the_nearer_surface)
{
    static const struct {
        Bool is_below;
        Float below;
        Bool is_above;
        Float above;
        int shots;
        Float mark;
    } cases[] = {{FALSE, 1.0F, FALSE, 2.0F, 0, 0.0F},
                 {TRUE, 1.0F, FALSE, 21.0F, 2, 1.0F},
                 {FALSE, 19.0F, TRUE, 90.0F, 2, 90.0F},
                 {TRUE, 10.0F, TRUE, 29.0F, 2, 29.0F},
                 {TRUE, 10.0F, TRUE, 31.0F, 2, 10.0F},
                 {TRUE, 10.0F, TRUE, 30.0F, 2, 10.0F}};
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        below.found = cases[i].is_below;
        below.level = cases[i].below;
        above.found = cases[i].is_above;
        above.level = cases[i].above;
        sweep_through_the_middle();
        CHECK_INT(shots, cases[i].shots);
        if (shots) {
            CHECK_FLOAT(shot_to[0].y, cases[i].mark + MARK_LIFT);
            CHECK_FLOAT(shot_to[1].y, cases[i].mark + MARK_LIFT);
        }
    }
}

TEST(the_barrel_springs_back_and_bounces_off_rest)
{
    begin();
    GUN->recoil = 10.0F;
    run(1);
    CHECK_NEAR(GUN->recoil_speed, -2.85F, 1e-5F);
    CHECK_NEAR(GUN->recoil, 7.15F, 1e-5F);
    GUN->recoil = 1.0F;
    GUN->recoil_speed = -5.0F;
    run(1);
    CHECK_FLOAT(GUN->recoil, 0.0F);
    CHECK_NEAR(GUN->recoil_speed, 3.27275F, 1e-5F);
    run(1);
    CHECK_NEAR(GUN->recoil, 3.1091F, 1e-3F);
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
        CHECK_INT(sounds, 1);
        CHECK_INT(last_sound, (how & 1) ? SE_TURRET_BREAK : SE_CANNON_BREAK);
        CHECK_INT(last_volume, (how & 1) ? 64 : 32);
        CHECK_INT(registered, 0);
        CHECK_INT(motions, 1);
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
    } cases[] = {{CANNON_WAIT, 7, 0.0F},  {CANNON_REST, 7, 0.0F},
                 {CANNON_OPEN, 0, 0.0F},  {CANNON_OPEN, 9, 9.0F},
                 {CANNON_OPEN, 10, 9.0F}, {CANNON_CLOSE, 0, 9.0F},
                 {CANNON_CLOSE, 9, 0.0F}, {CANNON_CLOSE, 10, 0.0F}};
    int i;

    for (i = 0; i < 8; i++) {
        begin();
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

static void draw_open(void)
{
    begin();
    viewed = TRUE;
    GUN->mode = CANNON_SWEEP;
    GUN->pos.x = 100.0F;
    GUN->ang.y = 0x4000;
    GUN->ang.z = 0x4000;
    GUN->recoil = 1.0F;
    children[0].task.draw(&children[0].task);
    CHECK_INT(motions, 0);
    CHECK_INT(model_count, 3);
    CHECK_AT(model_at[0], 100.0F, 0.0F, 0.0F);
    CHECK_AT(model_side[0], 100.0F, 0.0F, -1.0F);
}

#endif
