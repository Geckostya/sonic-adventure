/* modules/stg09/lion.c: the lion's cycle of slams, their dust, quake and
 * push, and the bounce after each */
#include "check.h"

#include "stg09/lion.c"

#define CHILD_SHAPES 16
#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define LION CHILD(0)
#define LION_PARTS (PARTS(LION))
#define LION_SHAPE(i) (&children[0].shapes[i])

static NJS_MATRIX stack[16];
static struct lion_parts room;
static struct task_force force;
static struct task_work heroes[2];
static struct player hero;
static NJS_OBJECT nodes[5], sides[2];
static NJS_MODEL node_models[5], side_models[2];
static Bool editing, leaves, viewed, started, tested;
static int nearest_slot, world_adds, world_tests, removed, freed;
static int shifts_made, shifts_freed, shifts_used, shifts_restored, reads;
static NJS_OBJECT world_root;
static NJS_MODEL *drawn[5];
static NJS_POINT3 drawn_at[5];
static int draws;
static NJS_POINT3 dust_at[18], dust_speed[18], quake_at, push;
static int dusts, quakes, pushes, slams, cues;

void *heap_alloc(int size)
{
    CHECK_INT(size, (int)sizeof room);
    memset(&room, 0x55, sizeof room);
    return &room;
}

void heap_free(void *block)
{
    CHECK_PTR(block, &room);
    freed++;
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 640010.0F);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

int player_nearest(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &LION->pos);
    return nearest_slot;
}

struct player *player_get(Uint8 number)
{
    CHECK_INT(number, 0);
    return &hero;
}

void player_set_accel(Sint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    push.x = x;
    push.y = y;
    push.z = z;
    pushes++;
}

/* the cycle asks 20 below the lion, and the world's test 80 below */
Bool casino_any_above(Float y)
{
    if (y == LION->pos.y - 20.0F) {
        return started;
    }
    CHECK_FLOAT(y, LION->pos.y - 80.0F);
    return tested;
}

void casino_world_add(struct task *task, NJS_OBJECT *object, Float radius,
                      Sint32 flags)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(radius, 320.0F);
    CHECK_INT((int)flags, WORLD_MOVES | WORLD_GRIP_HIGH);
    world_root = *object;
    world_adds++;
}

void casino_world_remove(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    removed++;
}

void casino_world_test_near(struct task *task, Float radius)
{
    CHECK_FLOAT(radius, 320.0F);
    task->work->flags |= WORLD_TESTED;
    world_tests++;
}

void uv_shift_make(struct uv_shift *shifts, int count)
{
    CHECK_PTR(shifts, lion_shifts[0]);
    CHECK_INT(count, 2);
    shifts_made++;
}

void uv_shift_free(struct uv_shift *shifts, int count)
{
    CHECK_PTR(shifts, lion_shifts[0]);
    CHECK_INT(count, 2);
    shifts_freed++;
}

void uv_shift_use(struct uv_shift *shifts, int count)
{
    CHECK_PTR(shifts, lion_shifts[0]);
    CHECK_INT(count, 2);
    shifts_used++;
}

void uv_shift_restore(struct uv_shift *shifts, int count)
{
    CHECK_PTR(shifts, lion_shifts[0]);
    CHECK_INT(count, 2);
    shifts_restored++;
}

void present_read(struct task *task, void *block, Uint32 bytes)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_PTR(block, &room.left);
    CHECK_INT((int)bytes, (int)((char *)&room.node_4 - (char *)&room.left));
    reads++;
}

Bool draw_in_view(Float x, Float y, Float z, Float radius)
{
    CHECK_FLOAT(x, LION->pos.x);
    CHECK_FLOAT(y, LION->pos.y);
    CHECK_FLOAT(z, LION->pos.z);
    CHECK_FLOAT(radius, 320.0F);
    return viewed;
}

void casino_set_texture(int acts)
{
    CHECK_INT(acts, CASINO_TEXTURES_ACTS_12);
}

void draw_model(NJS_MODEL *model)
{
    drawn[draws % 5] = model;
    drawn_at[draws % 5] = placed(0.0F, 0.0F, 0.0F);
    draws++;
}

void dust_create(NJS_POINT3 *pos, const NJS_VECTOR *speed, Float scale)
{
    CHECK_FLOAT(scale, 7.0F);
    CHECK(dusts < 18);
    dust_at[dusts] = *pos;
    dust_speed[dusts++] = *speed;
}

struct task *quake_start(NJS_POINT3 *pos, Float reach, Float speed)
{
    CHECK_FLOAT(reach, 250.0F);
    CHECK_FLOAT(speed, 2.0F);
    quake_at = *pos;
    quakes++;
    return NULL;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    if (se == 276) {
        cues++;
    } else {
        CHECK_INT(se, SE_SLAM);
        slams++;
    }
    return 0;
}

/* a lion at 100, 200, 300 whose parts lie 1 to 5 along x, a player within
 * reach of a start, and the middle up */
static void place(void)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&force, 0, sizeof force);
    memset(heroes, 0, sizeof heroes);
    memset(&hero, 0, sizeof hero);
    memset(nodes, 0, sizeof nodes);
    memset(sides, 0, sizeof sides);
    for (i = 0; i < 5; i++) {
        nodes[i].model = &node_models[i];
        nodes[i].evalflags = NJD_EVAL_UNIT_POS | NJD_EVAL_UNIT_ANG;
        nodes[i].pos[0] = (Float)(i + 1);
        nodes[i].sibling = i < 4 ? &nodes[i + 1] : NULL;
    }
    for (i = 0; i < 2; i++) {
        sides[i].model = &side_models[i];
        sides[i].evalflags = NJD_EVAL_UNIT_POS;
        sides[i].pos[0] = (Float)(i ? 20 : -20);
    }
    sides[0].sibling = &sides[1];
    lion_object.child = &nodes[0];
    lion_world_object.child = &sides[0];
    player_work[0] = &heroes[0];
    player_work[1] = &heroes[1];
    editing = leaves = FALSE;
    viewed = started = tested = TRUE;
    nearest_slot = world_adds = world_tests = removed = freed = 0;
    shifts_made = shifts_freed = shifts_used = shifts_restored = reads = 0;
    draws = dusts = quakes = pushes = slams = cues = 0;
    task_create(TASK_WORK, 2, lion_step);
    children[0].task.force = (void *)&force;
    LION->pos.x = 100.0F;
    LION->pos.y = 200.0F;
    LION->pos.z = 300.0F;
    heroes[0].pos.x = 499.0F;
    heroes[0].pos.y = 200.0F;
    heroes[0].pos.z = 300.0F;
}

/* waiting, with its offsets set */
static void begin(void)
{
    place();
    started = FALSE;
    STEP_CHILD(0);
    STEP_CHILD(0);
    started = TRUE;
}

/* step timer of mode */
static void step_at(int mode, int timer)
{
    LION->mode = (Sint8)mode;
    TASK_TIMER(LION) = (Uint16)timer;
    WAIT(LION) = 0;
    STEP_CHILD(0);
}

/* ---- its life ------------------------------------------------------------ */

TEST(it_copies_its_parts)
{
    place();
    LION->ang.x = LION->ang.z = 7;
    STEP_CHILD(0);
    CHECK_INT(LION->mode, LION_WAITING);
    CHECK_INT(LION->ang.x, 0);
    CHECK_INT(LION->ang.z, 0);
    CHECK_INT(world_adds, 1);
    CHECK_PTR(world_root.child, &room.middle);
    CHECK_PTR(world_root.model, &room.world_model);
    CHECK_FLOAT(room.world_model.r, 320.0F);
    CHECK_PTR(room.world_model.points, NULL);
    CHECK_PTR(room.middle.sibling, &room.right);
    CHECK_PTR(room.right.sibling, &room.node_2);
    CHECK_PTR(room.node_2.sibling, &room.left);
    CHECK_PTR(room.left.sibling, NULL);
    CHECK_PTR(room.middle.model, &node_models[0]);
    CHECK_PTR(room.right.model, &side_models[1]);
    CHECK_PTR(room.right_model, &node_models[1]);
    CHECK_PTR(room.node_2.model, &node_models[2]);
    CHECK_PTR(room.left.model, &side_models[0]);
    CHECK_PTR(room.left_model, &node_models[3]);
    CHECK_PTR(room.node_4.model, &node_models[4]);
    CHECK_PTR(room.node_4.sibling, NULL);
    CHECK_INT((int)room.middle.evalflags, NJD_EVAL_UNIT_ANG);
    CHECK_INT((int)room.left.evalflags, 0);
    CHECK_INT((int)room.right.evalflags, 0);
    CHECK_INT((int)room.node_2.evalflags, NJD_EVAL_UNIT_ANG);
    CHECK_INT((int)room.node_4.evalflags, NJD_EVAL_UNIT_ANG);
    CHECK_FLOAT(room.left_bounce, 0.0F);
    CHECK_FLOAT(room.right_bounce_speed, 0.0F);
    CHECK_INT(children[0].collision.count, 16);
    CHECK_INT(shifts_made, 1);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(removed, 1);
    CHECK_INT(freed, 1);
    CHECK_INT(shifts_freed, 1);
}

TEST(it_does_nothing_in_the_editor_or_as_it_leaves)
{
    place();
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_INT(shifts_made, 0);
    leaves = FALSE;
    editing = TRUE;
    LION->ang.x = 7;
    STEP_CHILD(0);
    CHECK_INT(LION->ang.x, 7);
    CHECK_INT(world_adds, 0);
    CHECK_INT(children[0].collision.count, 0);
    memset(&room.middle_offset, 0, sizeof room.middle_offset);
    STEP_CHILD(0);
    CHECK_INT(draws, 5); /* but draw */
    CHECK_INT(LION->timer, 0);
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_INT(draws, 5);
}

TEST(it_starts_with_a_player_near_and_one_above_its_foot)
{
    static const struct {
        Float x;
        Bool above, starts;
    } cases[] = {
        {499.0F, TRUE, TRUE}, {500.0F, TRUE, FALSE}, {499.0F, FALSE, FALSE}};
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        nearest_slot = 1;
        heroes[1].pos = heroes[0].pos;
        heroes[1].pos.x = cases[i].x;
        heroes[0].pos.x = 5000.0F;
        started = cases[i].above;
        room.left_offset.point.y = room.right_offset.point.x = 5.0F;
        step_at(LION_WAITING, 9);
        CHECK_INT(LION->mode,
                  cases[i].starts ? LION_LEFT_RISING : LION_WAITING);
        CHECK_INT(LION->timer, cases[i].starts ? 1 : 10);
        /* a wait sets the parts in place */
        CHECK_FLOAT(room.left_offset.point.y, cases[i].starts ? 5.0F : 0.0F);
        CHECK_FLOAT(room.right_offset.point.x, cases[i].starts ? 5.0F : 0.0F);
        CHECK_FLOAT(room.middle_offset.point.y, 60.0F);
    }
}

/* ---- the cycle ----------------------------------------------------------- */

/* how many steps the lion takes to leave the mode it is in */
static int until_change(void)
{
    int mode = LION->mode, count;

    for (count = 0; LION->mode == mode && count < 999; count++) {
        STEP_CHILD(0);
    }
    return count;
}

TEST(it_runs_its_cycle)
{
    int count;

    begin();
    count = until_change();
    CHECK_INT(count, 1);
    count = until_change(); /* steps 1 to 90 rise */
    CHECK_INT(count, 91);
    CHECK_INT(LION->mode, LION_LEFT_SLAMMING);
    CHECK_NEAR(room.left_offset.point.y, 30.0F, 1e-3F);
    CHECK_INT(WAIT(LION), 15);
    count = until_change(); /* and the hold */
    CHECK_INT(count, 15 + 16);
    CHECK_INT(LION->mode, LION_RIGHT_RISING);
    CHECK_NEAR(room.left_offset.point.y, 0.0F, 1e-3F);
    CHECK_INT(slams, 1);
    CHECK_AT(quake_at, -20.0F, 205.0F, 510.0F);
    dusts = 0;
    count = until_change();
    CHECK_INT(count, 10 + 91);
    CHECK_INT(LION->mode, LION_RIGHT_SLAMMING);
    CHECK_NEAR(room.right_offset.point.y, 30.0F, 1e-3F);
    count = until_change();
    CHECK_INT(count, 15 + 16);
    CHECK_INT(LION->mode, LION_MIDDLE_SINKING);
    CHECK_INT(slams, 2);
    CHECK_AT(quake_at, 220.0F, 205.0F, 510.0F);
    count = until_change();
    CHECK_INT(count, 10 + 31);
    CHECK_INT(LION->mode, LION_MIDDLE_RISING);
    CHECK_INT(cues, 1);
    CHECK_NEAR(room.middle_offset.point.y, 0.0F, 1e-3F);
    count = until_change(); /* 150 steps down, in a Sint8 */
    CHECK_INT(count, 150 + 16);
    CHECK_INT(LION->mode, LION_WAITING);
    CHECK_NEAR(room.middle_offset.point.y, 60.0F, 1e-3F);
    count = until_change();
    CHECK_INT(count, 10 + 1);
}

TEST(each_part_moves_by_a_quarter_sine)
{
    begin();
    step_at(LION_LEFT_RISING, 45);
    CHECK_NEAR(room.left_offset.point.y, 21.213F, 0.01F);
    CHECK_FLOAT(room.left.pos[1], room.left_offset.point.y);
    CHECK_FLOAT(room.right.pos[1], 0.0F);
    CHECK_FLOAT(room.middle.pos[1], 60.0F);
    step_at(LION_LEFT_SLAMMING, 5);
    CHECK_NEAR(room.left_offset.point.y, 25.981F, 0.01F);
    step_at(LION_RIGHT_RISING, 30);
    CHECK_NEAR(room.right_offset.point.y, 15.0F, 0.01F);
    CHECK_FLOAT(room.right.pos[1], room.right_offset.point.y);
    step_at(LION_RIGHT_SLAMMING, 10);
    CHECK_NEAR(room.right_offset.point.y, 15.0F, 0.01F);
    step_at(LION_MIDDLE_SINKING, 15);
    CHECK_NEAR(room.middle_offset.point.y, 17.574F, 0.01F);
    CHECK_FLOAT(room.middle.pos[1], room.middle_offset.point.y);
    step_at(LION_MIDDLE_RISING, 5);
    CHECK_NEAR(room.middle_offset.point.y, 8.038F, 0.01F);
}

TEST(a_rising_part_lifts_player_0_who_stands_on_it)
{
    static const struct {
        int mode, timer;
        Float lift;
    } cases[] = {{LION_LEFT_RISING, 30, 15.0F},
                 {LION_RIGHT_RISING, 30, 15.0F},
                 {LION_MIDDLE_RISING, 15, 60.0F}};
    int i, on;

    for (i = 0; i < 3; i++) {
        for (on = 0; on < 3; on++) {
            NJS_OBJECT *parts[3];

            begin();
            parts[0] = &room.left;
            parts[1] = &room.right;
            parts[2] = &room.middle;
            room.middle_offset.point.y = 0.0F;
            hero.ground_object = parts[on];
            step_at(cases[i].mode, cases[i].timer);
            CHECK_NEAR(force.speed.y, on == i ? cases[i].lift : 0.0F, 0.01F);
            WAIT(LION) = 2;
            STEP_CHILD(0);
            CHECK_FLOAT(force.speed.y, 0.0F);
        }
    }
}

/* ---- its shapes ---------------------------------------------------------- */

TEST(only_a_slamming_side_and_a_raised_middle_have_their_shapes)
{
    int mode;

    for (mode = LION_WAITING; mode <= LION_MIDDLE_RISING; mode++) {
        int left = mode == LION_LEFT_SLAMMING;
        int right = mode == LION_RIGHT_SLAMMING;

        begin();
        started = FALSE;
        step_at(mode, 1);
        CHECK_INT(!(LION_SHAPE(0)->flags & SHAPE_OFF), right);
        CHECK_INT(!(LION_SHAPE(1)->flags & SHAPE_OFF), left);
        CHECK_INT(!(LION_SHAPE(3)->flags & SHAPE_OFF), right);
        CHECK_INT(!(LION_SHAPE(4)->flags & SHAPE_OFF), left);
        CHECK_INT(!(LION_SHAPE(2)->flags & SHAPE_OFF),
                  mode != LION_MIDDLE_RISING);
    }
    begin();
    WAIT(LION) = 5;
    room.middle_offset.point.y = 30.0F;
    STEP_CHILD(0);
    CHECK(LION_SHAPE(2)->flags & SHAPE_OFF);
    room.middle_offset.point.y = 30.1F;
    STEP_CHILD(0);
    CHECK(!(LION_SHAPE(2)->flags & SHAPE_OFF));
}

TEST(the_sides_shapes_go_with_them)
{
    begin();
    WAIT(LION) = 5;
    room.left_offset.point.y = 3.0F;
    room.right_offset.point.y = 7.0F;
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_FLOAT(LION_SHAPE(0)->center.y, 7.0F);
    CHECK_FLOAT(LION_SHAPE(1)->center.y, 3.0F);
    CHECK_FLOAT(LION_SHAPE(2)->center.y, 125.0F);
    CHECK_FLOAT(LION_SHAPE(3)->center.y, 27.0F);
    CHECK_FLOAT(LION_SHAPE(4)->center.y, 23.0F);
}

TEST(the_world_tests_it_with_one_above_80_below_it)
{
    begin();
    CHECK_INT(world_tests, 1);
    CHECK_INT(registered, 1);
    CHECK(LION->flags & WORLD_TESTED);
    tested = FALSE;
    STEP_CHILD(0);
    CHECK(!(LION->flags & WORLD_TESTED));
}

/* ---- the slam ------------------------------------------------------------ */

TEST(a_slam_raises_a_ring_of_dust)
{
    int i;

    begin();
    LION->ang.y = 0x4000;
    step_at(LION_RIGHT_SLAMMING, 16);
    CHECK_INT(dusts, 18);
    CHECK_INT(quakes, 1);
    CHECK_AT(quake_at, 310.0F, 205.0F, 180.0F);
    CHECK_AT(dust_at[0], 310.0F, 205.0F, 230.0F);
    CHECK_AT(dust_speed[0], 0.0F, 1.0F, 3.0F);
    for (i = 0; i < 18; i++) {
        Float turn = (Float)(90 + (20 * i)) * 3.1415927F / 180.0F;

        CHECK_NEAR(dust_at[i].x, 310.0F + (50.0F * cosf(turn)), 0.1F);
        CHECK_NEAR(dust_speed[i].z, 3.0F * sinf(turn), 0.01F);
    }
}

TEST(a_slam_pushes_player_0_off_the_ground_below_its_point)
{
    static const struct {
        NJS_POINT3 off;
        Bool ground;
        NJS_POINT3 push;
    } cases[] = {{{0.0F, -30.0F, 40.0F}, TRUE, {0.0F, -0.24F, 1.92F}},
                 {{0.0F, -30.0F, 40.0F}, FALSE, {0.0F, 0.0F, 0.0F}},
                 {{0.0F, 0.0F, 40.0F}, TRUE, {0.0F, 0.0F, 0.0F}},
                 {{-120.0F, -50.0F, 0.0F}, TRUE, {-1.32923F, 0.16615F, 0.0F}},
                 {{0.0F, -1.0F, 251.0F}, TRUE, {0.0F, 0.0F, 0.0F}}};
    int i;

    for (i = 0; i < 5; i++) {
        begin();
        memset(&push, 0, sizeof push);
        heroes[0].pos.x = -20.0F + cases[i].off.x;
        heroes[0].pos.y = 205.0F + cases[i].off.y;
        heroes[0].pos.z = 510.0F + cases[i].off.z;
        heroes[0].flags = cases[i].ground ? PLAYER_ON_GROUND : 0;
        step_at(LION_LEFT_SLAMMING, 16);
        CHECK_INT(pushes, i == 0 || i == 3);
        CHECK_NEAR(push.x, cases[i].push.x, 1e-3F);
        CHECK_NEAR(push.y, cases[i].push.y, 1e-3F);
        CHECK_NEAR(push.z, cases[i].push.z, 1e-3F);
    }
}

TEST(a_slammed_side_bounces)
{
    static const Float bounces[4] = {3.0F, 3.48F, 1.3068F, 0.0F};
    static const Float speeds[4] = {0.48F, -2.1732F, -2.957712F, 1.453333F};
    int side, i;

    for (side = 0; side < 2; side++) {
        Float *bounce, *speed, *other;

        begin();
        bounce = side ? &room.right_bounce : &room.left_bounce;
        speed = side ? &room.right_bounce_speed : &room.left_bounce_speed;
        other = side ? &room.left_bounce : &room.right_bounce;
        step_at(side ? LION_RIGHT_SLAMMING : LION_LEFT_SLAMMING, 16);
        for (i = 0; i < 4; i++) {
            CHECK_NEAR(*bounce, bounces[i], 1e-3F);
            CHECK_NEAR(*speed, speeds[i], 1e-3F);
            CHECK_FLOAT(*other, 0.0F);
            STEP_CHILD(0);
            CHECK_NEAR(side ? room.right.pos[1] : room.left.pos[1], bounces[i],
                       1e-3F);
        }
    }
}

/* ---- its drawing --------------------------------------------------------- */

TEST(it_draws_its_five_parts)
{
    begin();
    draws = 0;
    LION->ang.y = 0x8000;
    room.left.pos[1] = 7.0F;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 5);
    CHECK_PTR(drawn[0], &node_models[0]);
    CHECK_PTR(drawn[1], &node_models[1]);
    CHECK_PTR(drawn[2], &node_models[2]);
    CHECK_PTR(drawn[3], &node_models[3]);
    CHECK_PTR(drawn[4], &node_models[4]);
    CHECK_AT(drawn_at[0], 99.0F, 260.0F, 300.0F);
    CHECK_AT(drawn_at[1], 80.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_at[2], 97.0F, 200.0F, 300.0F);
    CHECK_AT(drawn_at[3], 120.0F, 207.0F, 300.0F);
    CHECK_AT(drawn_at[4], 95.0F, 200.0F, 300.0F);
    viewed = FALSE;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 5);
    leaves = TRUE;
    reads = 0;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 5);
    CHECK_INT(reads, 1); /* the port hears of its parts all the same */
}

TEST(its_uvs_shift_every_other_8_steps)
{
    int i;

    begin();
    shifts_used = shifts_restored = 0;
    LION->tick = 0;
    for (i = 0; i < 32; i++) {
        int used = shifts_used;

        STEP_CHILD(0);
        CHECK_INT(shifts_used - used, (i / 8) & 1);
        CHECK_INT(shifts_restored, shifts_used);
    }
    LION->tick = 40; /* past its count */
    children[0].task.draw(&children[0].task);
    CHECK_INT(shifts_used, 16);
}

TEST(its_timer_holds_at_its_top)
{
    begin();
    started = FALSE;
    step_at(LION_WAITING, 65535);
    CHECK_INT(TASK_TIMER(LION), 65535);
}
