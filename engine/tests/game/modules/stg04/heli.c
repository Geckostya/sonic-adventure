/* modules/stg04/heli.c: the hovering helicopters and their searchlights, and
 * the one that carries player 0 along its route */
#include "check.h"

#include "stg04/heli.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define COPTER CHILD(0)
#define TASK (&children[0].task)

static NJS_MATRIX stack[16];
static struct task_work hero, camera;
static NJS_VECTOR ahead;
static int character, mode_set, orphaned, cleared, sounds;
static int draws;
static const void *drawn[4];
static NJS_POINT3 drawn_at[4], drawn_x[4], drawn_z[4];

int get_character(void)
{
    return character;
}

Uint16 stage_get_stage_act(void)
{
    return 0x0400;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    task->parent = parent;
    return task;
}

void task_step_children(struct task *task)
{
    int i;

    for (i = 0; i < made; i++) {
        if (children[i].task.parent == task) {
            STEP_CHILD(i);
        }
    }
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    orphaned++;
}

void object_clear_touch(struct task_work *work, struct task_motion *motion)
{
    CHECK(work != NULL);
    CHECK_PTR(motion, NULL);
    cleared++;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    mode_set = mode;
}

/* the route runs level at 500, two along z for each along x */
Bool path_sample(struct path *path, struct path_sample *sample)
{
    CHECK_PTR(path, &heli_route);
    sample->pos.x = sample->distance;
    sample->pos.y = 500.0F;
    sample->pos.z = 2.0F * sample->distance;
    sample->ahead = ahead;
    return TRUE;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    CHECK_INT(se, 96);
    CHECK_INT(id, (int)(size_t)COPTER);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 64);
    CHECK_FLOAT(x, COPTER->pos.x);
    CHECK_FLOAT(y, COPTER->pos.y);
    CHECK_FLOAT(z, COPTER->pos.z);
    CHECK_INT(updates, 2);
    sounds++;
    return 0;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

static void draw(const void *what)
{
    drawn[draws % 4] = what;
    drawn_at[draws % 4] = placed(0.0F, 0.0F, 0.0F);
    drawn_x[draws % 4] = placed(1.0F, 0.0F, 0.0F);
    drawn_z[draws % 4] = placed(0.0F, 0.0F, 1.0F);
    draws++;
}

void draw_tree(NJS_OBJECT *object)
{
    draw(object);
}

void draw_model(NJS_MODEL *model)
{
    draw(model);
}

/* a helicopter at 100, 200, 300 with the camera on it and player 0 far off */
static void place(void (*step)(struct task *task))
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&camera, 0, sizeof camera);
    player_work[0] = &hero;
    camera_work = &camera;
    camera.pos.y = 500.0F;
    ahead.x = ahead.y = 0.0F;
    ahead.z = 1.0F;
    character = CHARACTER_SONIC;
    mode_set = -1;
    orphaned = cleared = sounds = draws = 0;
    task_create(TASK_WORK, 2, step);
    COPTER->pos.x = 100.0F;
    COPTER->pos.y = 200.0F;
    COPTER->pos.z = 300.0F;
    STEP_CHILD(0);
}

/* the route's, in a mode at a distance, its pieces placed by one step */
static void ride(int mode, Float distance)
{
    place(heli_route_step);
    COPTER->mode = (Sint8)mode;
    DISTANCE(COPTER) = distance;
    COPTER->pos.x = distance;
    COPTER->pos.y = 500.0F;
    COPTER->pos.z = 2.0F * distance;
    camera.pos = COPTER->pos;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* ---- the hover ----------------------------------------------------------- */

TEST(the_two_hovering_ones_start)
{
    place(heli_a_step);
    CHECK_INT(COPTER->submode, LIGHT_SWEEP_UP);
    CHECK_INT(HELI(COPTER)->tilt, 0x800);
    CHECK_INT(HELI(COPTER)->pan, 0);
    CHECK_INT(ROTOR_SPEED(COPTER), 0x1000);
    CHECK_INT(children[0].collision.count, 1);
    CHECK(COPTER->flags & HELI_BOB);
    run(1);
    CHECK_INT(registered, 1);
    CHECK_INT(cleared, 1);
    CHECK_INT(sounds, 1);
    CHECK_INT(HELI(COPTER)->rotor, 0x1000);
    hero.flags = PLAYER_RECOILING;
    run(1);
    CHECK_INT(registered, 1); /* a player its blades hit is let be */
    CHECK_INT(sounds, 2);
    orphaned = 0;
    TASK->destructor(TASK);
    CHECK_INT(orphaned, 1);
    place(heli_b_step);
    CHECK_INT(COPTER->submode, LIGHT_FOLLOW);
}

TEST(it_bobs_and_keeps_its_rise)
{
    int i;
    Float y = 200.0F, bob = 0.0F;
    Bool rising = FALSE;

    place(heli_a_step);
    for (i = 0; i < 60; i++) {
        run(1);
        bob += rising ? 0.2F : -0.2F;
        if (bob >= 1.9999F || bob <= -1.9999F) {
            bob = rising ? 2.0F : -2.0F;
            rising = !rising;
        }
        y += bob;
        CHECK_NEAR(BOB(COPTER), bob, 1e-4F);
        CHECK_INT(!!(COPTER->flags & HELI_RISE), rising);
        CHECK_NEAR(COPTER->pos.y, y, 1e-2F);
    }
    CHECK(COPTER->flags & HELI_BOB);
}

TEST(it_rests_far_from_the_camera)
{
    place(heli_a_step);
    camera.pos = COPTER->pos;
    camera.pos.x += 1000.0F;
    run(1);
    CHECK_INT(draws, 0);
    CHECK_FLOAT(COPTER->pos.y, 200.0F);
    CHECK_INT(HELI(COPTER)->tilt, 0x800);
    CHECK_INT(registered, 1);
    camera.pos.x -= 1.0F;
    run(1);
    CHECK_INT(draws, 3);
}

/* ---- the light ----------------------------------------------------------- */

TEST(a_sweep_turns_back_at_each_end)
{
    place(heli_a_step);
    run(10);
    CHECK_INT(HELI(COPTER)->tilt, 0x1700);
    CHECK_INT(HELI(COPTER)->pan, 0xa00);
    CHECK_INT(COPTER->submode, LIGHT_SWEEP_UP);
    run(1);
    CHECK_INT(HELI(COPTER)->tilt, 0x1880);
    CHECK_INT(COPTER->submode, LIGHT_SWEEP_DOWN);
    run(32);
    CHECK_INT(HELI(COPTER)->tilt, -0x1780);
    CHECK_INT(COPTER->submode, LIGHT_SWEEP_DOWN);
    run(1);
    CHECK_INT(HELI(COPTER)->tilt, -0x1900);
    CHECK_INT(HELI(COPTER)->pan, 0xb00 - 0x2100);
    CHECK_INT(COPTER->submode, LIGHT_SWEEP_UP);
    COPTER->submode = LIGHT_STILL;
    run(1);
    CHECK_INT(HELI(COPTER)->tilt, -0x1900);
}

TEST(the_light_tilts_to_player_0)
{
    static const struct {
        Float x; /* from the mount's offset */
        int tilt, next;
    } cases[] = {{30.0F, 0x800, 0x840}, /* 30 degrees are 5461 */
                 {30.0F, 5500, 5500},   {30.0F, 5420, 5420},
                 {30.0F, 5530, 5466},   {30.0F, 5390, 5454},
                 {500.0F, 9150, 9150}, /* 50 degrees are 9102 */
                 {500.0F, 9180, 9116}};
    int i;

    for (i = 0; i < 7; i++) {
        place(heli_b_step);
        hero.pos.x = 100.0F + LIGHT_X - cases[i].x;
        hero.pos.z = 300.0F;
        HELI(COPTER)->tilt = cases[i].tilt;
        run(1);
        CHECK_INT(HELI(COPTER)->tilt, cases[i].next);
    }
}

TEST(the_light_pans_to_player_0_or_a_little_past)
{
    static const struct {
        Float x, z;
        Angle ang;
        int pan, next;
    } cases[] = {{30.0F, 0.0F, 0, 0, 0x180},
                 {30.0F, 0.0F, 0, 0x8000, 0x8000 - 0x180},
                 {30.0F, 0.0F, 0, 0x4100, 0x4100},
                 {30.0F, 0.0F, 0, 0x3ff0, 0x4170}, /* never short of it */
                 {30.0F, 0.0F, 0, 0x4190, 0x4010},
                 {30.0F, 0.0F, 0x4000, 0x100, 0x100},
                 {0.0F, 30.0F, 0, 0x100, 0x100},
                 {0.0F, -30.0F, 0, 0x8100, 0x8100}};
    int i;

    for (i = 0; i < 8; i++) {
        place(heli_b_step);
        hero.pos.x = 100.0F + LIGHT_X - cases[i].x;
        hero.pos.z = 300.0F - cases[i].z;
        COPTER->ang.y = cases[i].ang;
        HELI(COPTER)->pan = cases[i].pan;
        run(1);
        CHECK_INT(HELI(COPTER)->pan, cases[i].next);
    }
}

/* ---- the route ----------------------------------------------------------- */

TEST(the_routes_one_starts_for_all_but_tails)
{
    ride(HELI_WAIT, 0.0F);
    CHECK_INT(made, 3);
    CHECK_INT(CHILD(1)->mode, 0);
    CHECK_INT(CHILD(2)->mode, 1);
    CHECK_INT(children[2].collision.count, 1);
    CHECK_INT(COPTER->submode, LIGHT_FOLLOW);
    CHECK_INT(COPTER->flags, 0);
    CHECK(TASK->step == heli_carry_step);
    children_begin();
    character = CHARACTER_TAILS;
    task_create(TASK_WORK, 2, heli_route_step);
    STEP_CHILD(0);
    CHECK_INT(made, 1);
    CHECK(TASK->step == heli_route_step);
}

TEST(player_0_wakes_it_in_a_box)
{
    static const struct {
        Float x, z;
        Bool wakes;
    } cases[] = {{3121.0F, 1400.0F, TRUE},  {3120.0F, 1400.0F, FALSE},
                 {3499.0F, 1400.0F, TRUE},  {3500.0F, 1400.0F, FALSE},
                 {3300.0F, 1220.0F, FALSE}, {3300.0F, 1221.0F, TRUE},
                 {3300.0F, 1599.0F, TRUE},  {3300.0F, 1600.0F, FALSE}};
    int i;

    for (i = 0; i < 8; i++) {
        ride(HELI_WAIT, 0.0F);
        hero.pos.x = cases[i].x;
        hero.pos.y = -9999.0F;
        hero.pos.z = cases[i].z;
        run(1);
        CHECK_INT(COPTER->mode, cases[i].wakes ? HELI_SPIN_UP : HELI_WAIT);
        CHECK_INT(sounds, cases[i].wakes);
        CHECK_INT(ROTOR_SPEED(COPTER), 0);
    }
}

TEST(it_spins_up_creeps_out_and_opens)
{
    ride(HELI_SPIN_UP, 0.0F);
    run(59);
    CHECK_INT(ROTOR_SPEED(COPTER), 59 * 64);
    run(1);
    CHECK_INT(ROTOR_SPEED(COPTER), 0xf00);
    CHECK_FLOAT(DISTANCE(COPTER), 0.0F);
    run(60);
    CHECK_FLOAT(DISTANCE(COPTER), 30.0F);
    CHECK_AT(COPTER->pos, 30.0F, 500.0F, 60.0F);
    CHECK_INT(COPTER->mode, HELI_SPIN_UP);
    COPTER->ang.y = 0x123;
    run(1);
    CHECK_INT(COPTER->mode, HELI_BOARD);
    CHECK(COPTER->flags & HELI_BOB);
    CHECK(!(COPTER->flags & HELI_TARGET_SKIDS));
    CHECK(children[1].collision.flags & COLLISION_TARGET);
    CHECK(children[2].collision.flags & COLLISION_TARGET);
    CHECK_AT(CHILD(1)->pos, 30.0F, 475.0F, 48.0F);
    CHECK_AT(CHILD(2)->pos, 30.0F, 475.0F, 72.0F);
    CHECK_INT(CHILD(1)->ang.y, 0x123);
}

TEST(it_turns_along_its_route_by_240_a_step)
{
    static const struct {
        Float x, z;
        Angle from, to;
    } cases[] = {{0.0F, 1.0F, 0, 240},
                 {0.0F, 1.0F, 0x5000, 0x5000 - 240},
                 {0.0F, 1.0F, 0x4010, 0x4000},
                 {1.0F, 0.0F, 0x7f80, 0x8000},
                 {-1.0F, 0.0F, 0x80, 0}};
    int i;

    for (i = 0; i < 5; i++) {
        ride(HELI_WAIT, 100.0F);
        ahead.x = cases[i].x;
        ahead.z = cases[i].z;
        COPTER->ang.y = cases[i].from;
        run(1);
        CHECK_NEAR(COPTER->ang.y, cases[i].to, 1.0F);
        CHECK_AT(COPTER->pos, 100.0F, 500.0F, 200.0F);
    }
}

TEST(player_0_boards_from_below_it)
{
    static const struct {
        Float x, y, z;
        Bool boards;
    } cases[] = {{0.0F, -20.0F, 0.0F, TRUE},    {0.0F, -9.9F, 0.0F, FALSE},
                 {0.0F, -10.1F, 0.0F, TRUE},    {0.0F, -31.9F, 0.0F, TRUE},
                 {0.0F, -32.1F, 0.0F, FALSE},   {19.9F, -20.0F, 0.0F, TRUE},
                 {15.0F, -20.0F, 15.0F, FALSE}, {0.0F, -20.0F, -20.0F, FALSE}};
    int i;

    for (i = 0; i < 8; i++) {
        ride(HELI_BOARD, 30.0F);
        COPTER->flags |= HELI_BOB;
        hero.pos.x = 30.0F + cases[i].x;
        hero.pos.y = 500.0F + cases[i].y;
        hero.pos.z = 60.0F + cases[i].z;
        run(1);
        CHECK_INT(COPTER->mode, cases[i].boards ? HELI_CARRY : HELI_BOARD);
        CHECK_INT(mode_set, cases[i].boards ? PLAYER_MODE_HANG_ON : -1);
        CHECK_INT(!(COPTER->flags & HELI_BOB), cases[i].boards);
        /* the skids step only while it waits */
        CHECK_INT(registered, cases[i].boards ? 1 : 3);
    }
    ride(HELI_BOARD, 29.0F);
    hero.pos = COPTER->pos;
    hero.pos.y -= 20.0F;
    run(1);
    CHECK_INT(COPTER->mode, HELI_BOARD);
    CHECK_INT(registered, 1);
}

TEST(player_0_hangs_on_the_side_it_came_to)
{
    static const struct {
        Angle heading, facing;
        Float x, z;
        int flag;
        Float at_x, at_z;
        Angle ang;
    } cases[] = {
        {0, 0, 0.0F, -5.0F, HANG_AGAINST, 0.0F, -13.8F, 0},
        {0, 0x8000, 0.0F, -5.0F, HANG_AGAINST_TURNED, 0.0F, -11.2F, 0x8000},
        {0, 0, 0.0F, 5.0F, HANG_ALONG, 0.0F, 12.0F, 0},
        {0, 0x8000, 0.0F, 5.0F, HANG_ALONG_TURNED, 0.0F, 14.2F, 0x8000},
        {0, 0x4000, 0.0F, 5.0F, HANG_ALONG, 0.0F, 12.0F, 0},
        {0, 0x4001, 0.0F, 5.0F, HANG_ALONG_TURNED, 0.0F, 14.2F, 0x8000},
        {0, 0xc000, 0.0F, 5.0F, HANG_ALONG, 0.0F, 12.0F, 0},
        {0x4000, 0, 5.0F, 0.0F, HANG_ALONG, 12.0F, 0.0F, -0x4000},
        {0x4000, 0x4000, 5.0F, 0.0F, HANG_ALONG_TURNED, 14.2F, 0.0F, 0x4000},
        {0x4000, 0, -5.0F, 0.0F, HANG_AGAINST, -13.8F, 0.0F, -0x4000},
        {0x4000, 0x4000, -5.0F, 0.0F, HANG_AGAINST_TURNED, -11.2F, 0.0F,
         0x4000}};
    int i;

    for (i = 0; i < 11; i++) {
        ride(HELI_BOARD, 30.0F);
        /* the route keeps its heading */
        ahead.x = cases[i].heading ? 0.0F : -1.0F;
        ahead.z = cases[i].heading ? 1.0F : 0.0F;
        COPTER->ang.y = cases[i].heading;
        BOB(COPTER) = 1.5F;
        hero.ang.y = cases[i].facing;
        hero.pos.x = 30.0F + cases[i].x;
        hero.pos.y = 480.0F;
        hero.pos.z = 60.0F + cases[i].z;
        run(1);
        CHECK_INT(COPTER->flags & HANG_ANY, cases[i].flag);
        run(1);
        CHECK_AT(hero.pos, 30.0F + cases[i].at_x, 474.5F,
                 60.0F + cases[i].at_z);
        CHECK_NEAR((Sint16)(hero.ang.y - cases[i].ang), 0, 1.0F);
    }
}

TEST(it_carries_player_0_brakes_and_lets_go)
{
    ride(HELI_CARRY, 30.0F);
    COPTER->flags |= HANG_ALONG;
    run(10);
    CHECK_NEAR(SPEED(COPTER), 0.6F, 1e-4F);
    CHECK_INT(COPTER->ang.z, 320);
    CHECK_NEAR(DISTANCE(COPTER), 33.3F, 1e-3F);
    SPEED(COPTER) = 6.0F;
    run(1);
    CHECK_FLOAT(SPEED(COPTER), 6.0F);
    CHECK_INT(COPTER->ang.z, 320);
    DISTANCE(COPTER) = 941.0F;
    run(3);
    CHECK_NEAR(SPEED(COPTER), 5.7F, 1e-4F);
    CHECK_INT(COPTER->ang.z, 32);
    run(1);
    CHECK_INT(COPTER->ang.z, -64);
    run(1);
    CHECK_INT(COPTER->ang.z, 0);
    CHECK_INT(mode_set, -1);
    COPTER->pos.y = 500.0F;
    DISTANCE(COPTER) = 1101.0F;
    run(1);
    CHECK_INT(COPTER->mode, HELI_RETURN);
    CHECK_INT(mode_set, PLAYER_MODE_RESET);
    CHECK_FLOAT(hero.pos.y, 470.0F);
    CHECK_FLOAT(SPEED(COPTER), 1.0F);
    CHECK_FLOAT(DISTANCE(COPTER), 1102.0F);
    CHECK_INT(COPTER->flags & HANG_ANY, 0);
}

TEST(it_returns_to_board_again)
{
    ride(HELI_RETURN, 1102.0F);
    SPEED(COPTER) = 1.0F;
    ROTOR_SPEED(COPTER) = ROTOR_LIFT;
    run(5);
    CHECK_NEAR(SPEED(COPTER), 1.6F, 1e-4F);
    CHECK_INT(COPTER->ang.z, 320);
    SPEED(COPTER) = 4.0F;
    run(1);
    CHECK_FLOAT(SPEED(COPTER), 4.0F);
    CHECK_INT(COPTER->ang.z, 320);
    DISTANCE(COPTER) = 2200.0F;
    run(1);
    CHECK_INT(COPTER->mode, HELI_SPIN_UP);
    CHECK_FLOAT(SPEED(COPTER), 0.0F);
    CHECK_FLOAT(DISTANCE(COPTER), 30.0F);
    CHECK_INT(COPTER->ang.z, 0);
    run(1);
    CHECK_INT(COPTER->mode, HELI_BOARD);
}

TEST(a_recoiling_player_is_not_hit_again)
{
    ride(HELI_WAIT, 0.0F);
    run(1);
    CHECK_INT(registered, 1);
    CHECK_INT(cleared, 1);
    hero.flags = PLAYER_RECOILING;
    run(1);
    CHECK_INT(registered, 1);
}

/* ---- its drawing --------------------------------------------------------- */

TEST(it_draws_its_rotor_by_its_speed_and_its_light)
{
    place(heli_a_step);
    COPTER->ang.y = 0x4000;
    HELI(COPTER)->rotor = 0x4000;
    HELI(COPTER)->pan = 0x4000;
    HELI(COPTER)->tilt = 0x4000;
    TASK->draw(TASK);
    CHECK_INT(draws, 3);
    CHECK_PTR(drawn[0], &heli_object);
    CHECK_PTR(drawn[1], &heli_rotor_object);
    CHECK_PTR(drawn[2], &heli_light_object);
    CHECK_AT(drawn_at[0], 100.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_x[0], 100.0F, 200.0F, 299.0F);
    CHECK_AT(drawn_x[1], 99.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_at[2], 100.0F, 188.19821F, 328.88489F);
    CHECK_AT(drawn_x[2], 99.0F, 188.19821F, 328.88489F);
    CHECK_AT(drawn_z[2], 100.0F, 187.19821F, 328.88489F);
    COPTER->ang.z = 0x4000;
    ROTOR_SPEED(COPTER) = 0xbff;
    draws = 0;
    TASK->draw(TASK);
    CHECK_AT(drawn_x[0], 100.0F, 201.0F, 300.0F);
    CHECK_PTR(drawn[1], &heli_rotor_model);
    ROTOR_SPEED(COPTER) = 0xc00;
    draws = 0;
    TASK->draw(TASK);
    CHECK_PTR(drawn[1], &heli_rotor_object);
}
