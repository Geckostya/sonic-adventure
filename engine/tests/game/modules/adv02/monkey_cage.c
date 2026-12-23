/* modules/adv02/monkey_cage.c: O MONKEY CAGE, the monkey's walks and turns in
 * it, its actions' blends and its tail, and the cage blown apart */
#include "check.h"

#include "adv02/monkey_cage.c"

#include <ninja.h>
#include <string.h>

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define PICTURES 40
#define FRAMES 40
#define THE_CAGE VARS(CHILD(0))->cage
#define SHUT_PICTURES (1 + CAGE_PIECES + 3 + TAIL_SEGMENTS + 1)

static NJS_MATRIX stack[16];
static struct monkey_cage rooms[4];
static NJS_MOTION motions[6];
static NJS_MODEL models[20];
static Bool editing, leaving;
static int character, rooms_lent, freed, records_made, released;
static int labels, bombs, booms, dusts, placements_killed;
static NJS_POINT3 bomb_at, dust_at;
static NJS_VECTOR dust_speed;
static struct picture {
    NJS_MODEL *model;
    NJS_POINT3 at, side, up;
    Float fade;
} pictures[PICTURES];
static int taken;
static Float fade_now;
static NJS_ACTION *acted;
static Float acted_frame, linked;
static NJS_POINT3 monkey_at, monkey_side;

void *heap_alloc(int size)
{
    CHECK_INT(size, (int)sizeof rooms[0]);
    CHECK(rooms_lent < 4);
    memset(&rooms[rooms_lent], 0x55, sizeof rooms[0]);
    return &rooms[rooms_lent++];
}

void heap_free(void *mem)
{
    CHECK_PTR(mem, &rooms[freed]);
    freed++;
}

int get_character(void)
{
    return character;
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK(task != NULL);
    CHECK_FLOAT(range, 250000.0F);
    return leaving;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    placements_killed++;
}

struct lockon_target *enemy_alloc_record(struct task *task,
                                         struct task_work *work)
{
    CHECK_PTR(task->work, work);
    records_made++;
    return NULL;
}

void lockon_release(struct task *target)
{
    CHECK_PTR(target, &children[0].task);
    released++;
}

int debug_print(Int loc, const char *format, ...)
{
    (void)loc;
    CHECK(format != NULL);
    labels++;
    return 0;
}

void bomb_create(NJS_POINT3 *pos, Float scale)
{
    CHECK_FLOAT(scale, 1.0F);
    bomb_at = *pos;
    bombs++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id | priority | volume, 0);
    CHECK_INT(se, SE_BLOW_UP);
    booms++;
    return 0;
}

void dust_create_from(struct dust_params *params)
{
    CHECK_FLOAT(params->scale, 2.0F);
    dust_at = params->pos;
    dust_speed = params->speed;
    dusts++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_set_material(Float alpha, Float red, Float green, Float blue)
{
    CHECK_FLOAT(alpha, 0.0F);
    CHECK_FLOAT(green, red);
    CHECK_FLOAT(blue, red);
    fade_now = red;
}

void draw_model(NJS_MODEL *model)
{
    struct picture *p = &pictures[taken++];

    CHECK(taken <= PICTURES);
    p->model = model;
    p->at = placed(0.0F, 0.0F, 0.0F);
    p->side = placed(1.0F, 0.0F, 0.0F);
    p->up = placed(0.0F, 1.0F, 0.0F);
    p->fade = fade_now;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    acted = action;
    acted_frame = frame;
    linked = -1.0F;
    monkey_at = placed(0.0F, 0.0F, 0.0F);
    monkey_side = placed(1.0F, 0.0F, 0.0F);
}

void draw_action_link(NJS_ACTION_LINK *link, Float ratio)
{
    CHECK_PTR(link->object, &saru_object);
    CHECK_PTR(link->motionlink, &THE_CAGE->link);
    acted = NULL;
    linked = ratio;
}

/* the tail's base is at 100 for each action past the first, and at the frame
 * up */
Bool pose_action(NJS_MATRIX *base, NJS_ACTION *action, Float frame, Uint32 node,
                 NJS_MATRIX *out)
{
    static const Float unit[16] = {1.0F, 0.0F, 0.0F, 0.0F, 0.0F, 1.0F,
                                   0.0F, 0.0F, 0.0F, 0.0F, 1.0F, 0.0F,
                                   0.0F, 0.0F, 0.0F, 1.0F};
    Float *floats = (Float *)out;
    int i;

    CHECK_PTR(base, NULL);
    CHECK_INT(node, 37);
    memcpy(floats, unit, sizeof unit);
    for (i = 0; monkey_cage_actions[i] != action; i++) {
        CHECK(i < 5);
    }
    floats[12] = 100.0F * (Float)i;
    floats[13] = frame;
    return TRUE;
}

static void place_node(NJS_OBJECT *node, int model, Float x, Float y, Float z)
{
    node->model = &models[model];
    node->pos[0] = x;
    node->pos[1] = y;
    node->pos[2] = z;
}

static void run(int count)
{
    while (count-- > 0) {
        taken = 0;
        STEP_CHILD(0);
    }
}

/* a cage of an index, set up, its monkey about to walk */
static void begin_as(int who, Float index)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    roll_all(0.5F);
    character = who;
    editing = leaving = FALSE;
    rooms_lent = freed = records_made = released = labels = 0;
    bombs = booms = dusts = placements_killed = taken = 0;
    fade_now = 0.0F;
    memset(event_flags, 0, 512);
    for (i = 0; i < 6; i++) {
        motions[i].nbFrame = FRAMES;
        monkey_cage_actions[i]->motion = &motions[i];
    }
    for (i = 0; i < CAGE_PIECES; i++) {
        place_node(monkey_cage_pieces[i], i, (Float)i, 1.0F, (Float)-i);
    }
    place_node(&monkey_cage_object, 13, 10.0F, 20.0F, 30.0F);
    place_node(&monkey_cage_swing_object, 14, 5.0F, 6.0F, 7.0F);
    place_node(&monkey_cage_swing_plus_x_object, 15, 2.0F, 0.0F, 0.0F);
    place_node(&monkey_cage_swing_minus_x_object, 16, -2.0F, 0.0F, 0.0F);
    place_node(&monkey_cage_inside_object, 17, 0.0F, 4.0F, 0.0F);
    task_create(TASK_WORK, 3, monkey_cage_step);
    CHILD(0)->pos.x = 1000.0F;
    CHILD(0)->scl.x = index;
    run(1);
}

static void begin(void)
{
    begin_as(CHARACTER_SONIC, 1.0F);
}

/* the monkey at work with no blend to wait for */
static void set_move(int move, Float x, Float z, Angle ang)
{
    begin();
    CHILD(0)->tick = move == MOVE_WALK ? ACTION_WALK : ACTION_FIDGET;
    THE_CAGE->blending = FALSE;
    THE_CAGE->move = move;
    THE_CAGE->pos.x = x;
    THE_CAGE->pos.z = z;
    THE_CAGE->ang.y = ang;
    VARS(CHILD(0))->wait = 10000;
}

/* ---- the cage ------------------------------------------------------------ */

TEST(a_cage_sets_up)
{
    begin();
    CHECK_INT(CHILD(0)->mode, MONKEY_CAGE_RUN);
    CHECK_INT(CHILD(0)->submode, CAGE_SHUT);
    CHECK_INT(records_made, 1);
    CHECK_PTR(monkey_cages[1], CHILD(0));
    CHECK_PTR(monkey_cages[0], NULL);
    CHECK_FLOAT(CHILD(0)->collision->radius, 50.0F);
    CHECK_INT(THE_CAGE->move, MOVE_WALK);
    CHECK_INT(VARS(CHILD(0))->wait, 240);
    CHECK_INT(CHILD(0)->tick, ACTION_WALK);
    CHECK_INT(THE_CAGE->blending, TRUE);
    CHECK_INT(THE_CAGE->previous, ACTION_JUMP);
    leaving = TRUE;
    registered = 0;
    run(1);
    CHECK_INT(registered, 0);
    leaving = FALSE;
    CHILD(0)->mode = MONKEY_CAGE_KILL;
    run(1);
    CHECK_INT(placements_killed, 1);
}

TEST(only_e102_finds_it_unguarded)
{
    int i;

    for (i = 0; i < CHARACTER_COUNT; i++) {
        begin_as(i, 1.0F);
        CHECK_INT(children[0].shapes[0].levels & SHAPE_GUARD,
                  i == CHARACTER_E102 ? 0 : GUARD(1));
    }
}

TEST(its_index_is_held_to_the_two)
{
    begin_as(CHARACTER_SONIC, -3.0F);
    CHECK_INT(THE_CAGE->index, 0);
    begin_as(CHARACTER_SONIC, 0.9F);
    CHECK_INT(THE_CAGE->index, 0);
    begin_as(CHARACTER_SONIC, 9.0F);
    CHECK_INT(THE_CAGE->index, 1);
}

TEST(each_character_has_their_flags)
{
    static const int flags[CHARACTER_COUNT][2] = {
        {-1, FLAG_SONIC_MR_ENTRANCE_MOUNTAIN},
        {-1, -1},
        {-1, -1},
        {FLAG_KNUCKLES_MR_MONKEY_CAGE_A_BOMB,
         FLAG_KNUCKLES_MR_ENTRANCE_MOUNTAIN},
        {-1, -1},
        {-1, -1},
        {-1, FLAG_E102_MR_ENTRANCE_MOUNTAIN},
        {-1, -1},
    };
    int i, j;

    for (i = 0; i < CHARACTER_COUNT; i++) {
        for (j = 0; j < 2; j++) {
            memset(event_flags, 0, 512);
            character = i;
            monkey_cage_set_flag(j, TRUE);
            CHECK_INT(monkey_cage_flag(j), flags[i][j] >= 0);
            if (flags[i][j] >= 0) {
                CHECK_INT(event_flags[flags[i][j]], TRUE);
                monkey_cage_set_flag(j, FALSE);
                CHECK_INT(monkey_cage_flag(j), FALSE);
            }
        }
    }
}

TEST(a_broken_cage_stays_gone)
{
    begin();
    event_flags[FLAG_SONIC_MR_ENTRANCE_MOUNTAIN] = 1;
    monkey_cage_read_index(&children[0].task);
    CHECK_INT(CHILD(0)->submode, CAGE_GONE);
    registered = 0;
    run(5);
    CHECK_INT(taken, 0);
    CHECK_INT(registered, 0);
    CHECK_INT(bombs, 0);
}

TEST(the_editor_reads_its_index_each_step)
{
    begin();
    children[0].task.destructor(&children[0].task);
    editing = TRUE;
    CHILD(0)->mode = MONKEY_CAGE_INIT;
    CHILD(0)->tick = 0; /* as a new task has it */
    run(1);
    CHECK_PTR(monkey_cages[1], NULL); /* it isn't listed */
    CHECK_INT(labels, 0);
    CHILD(0)->scl.x = 0.0F;
    run(1);
    CHECK_INT(THE_CAGE->index, 0);
    CHECK_INT(labels, 2);
    CHECK_INT(taken, SHUT_PICTURES);
}

TEST(it_leaves_its_slot_and_memory)
{
    begin();
    children[0].task.destructor(&children[0].task);
    CHECK_PTR(monkey_cages[1], NULL);
    CHECK_INT(freed, 1);
    begin();
    monkey_cages[1] = CHILD(5); /* another's by now */
    children[0].task.destructor(&children[0].task);
    CHECK_PTR(monkey_cages[1], CHILD(5));
    CHECK_INT(freed, 1);
}

/* ---- the monkey's moves -------------------------------------------------- */

TEST(it_walks_once_its_action_has_blended)
{
    begin();
    run(17);
    CHECK_INT(THE_CAGE->blending, FALSE);
    CHECK_FLOAT(THE_CAGE->speed, 0.0F);
    run(1); /* its first step has no speed yet */
    CHECK_NEAR(THE_CAGE->speed, 0.01425F, 1e-6F);
    CHECK_FLOAT(THE_CAGE->pos.x, 0.0F);
    run(1);
    CHECK_NEAR(THE_CAGE->pos.x, -0.01425F, 1e-6F);
    run(60);
    CHECK_FLOAT(THE_CAGE->speed, 0.24F);
}

TEST(it_walks_along_the_edge)
{
    int i;

    set_move(MOVE_WALK, 0.0F, 0.0F, 0);
    for (i = 0; i < 200; i++) {
        run(1);
        CHECK(njSqrt((THE_CAGE->pos.x * THE_CAGE->pos.x) +
                     (THE_CAGE->pos.z * THE_CAGE->pos.z)) < 5.001F);
    }
    CHECK_NEAR(njSqrt((THE_CAGE->pos.x * THE_CAGE->pos.x) +
                      (THE_CAGE->pos.z * THE_CAGE->pos.z)),
               5.0F, 1e-2F);
}

TEST(it_turns_at_the_edge_the_way_it_was_going)
{
    static const struct {
        Angle from, to;
    } cases[] = {
        {0, -1024}, /* straight at it */
        {-1000, -2024}, /* on toward -z */
        {1000, 2024}, /* on toward +z */
        {-16000, -16383}, /* nearly along it */
        {16000, 16383},
    };
    int i;

    for (i = 0; i < 5; i++) {
        set_move(MOVE_WALK, -5.0F, 0.0F, cases[i].from);
        THE_CAGE->speed = 0.24F;
        run(1);
        CHECK_NEAR((Sint16)THE_CAGE->ang.y, cases[i].to, i < 3 ? 0.0F : 520.0F);
        CHECK_FLOAT(VARS(CHILD(0))->frame, 0.45F);
    }
}

TEST(it_faces_about_by_its_place)
{
    set_move(MOVE_FACE, 0.0F, 3.0F, 0); /* its place gives a quarter turn */
    run(1);
    CHECK_INT(THE_CAGE->ang.y, 768);
    run(20);
    CHECK_INT(THE_CAGE->ang.y, 768 * 21);
    run(1);
    CHECK_NEAR(THE_CAGE->ang.y, 0x4000, 2.0F);
    set_move(MOVE_FACE, 0.0F, -3.0F, 0);
    run(2);
    CHECK_INT(THE_CAGE->ang.y, -768 * 2);
    THE_CAGE->blending = TRUE;
    THE_CAGE->blend = 0.0F;
    run(3);
    CHECK_INT(THE_CAGE->ang.y, -768 * 2); /* it holds while it blends */
}

TEST(it_turns_to_its_target_then_walks)
{
    int i;

    for (i = -1; i <= 1; i += 2) {
        set_move(MOVE_TURN, 0.0F, 0.0F, 0);
        VARS(CHILD(0))->wait = -1;
        THE_CAGE->target = (Sint16)(i * 1600);
        run(1);
        CHECK_INT(THE_CAGE->ang.y, i * 768);
        run(1);
        CHECK_INT(THE_CAGE->ang.y, i * 1536);
        CHECK_INT(THE_CAGE->move, MOVE_TURN);
        run(1);
        CHECK_INT(THE_CAGE->ang.y, i * 1600);
        CHECK_INT(THE_CAGE->move, MOVE_WALK);
        CHECK_INT(VARS(CHILD(0))->wait, 120 + 300);
        CHECK_INT(VARS(CHILD(0))->next, MOVE_FACE);
    }
}

TEST(a_face_leads_to_a_turn_or_a_walk)
{
    set_move(MOVE_WALK, 0.0F, 0.0F, 100);
    VARS(CHILD(0))->wait = 0;
    VARS(CHILD(0))->next = MOVE_FACE;
    rolls[0] = 0.49F;
    rolls[1] = 0.25F;
    roll = 0;
    run(1);
    CHECK_INT(THE_CAGE->move, MOVE_FACE);
    CHECK_INT(VARS(CHILD(0))->next, MOVE_TURN);
    CHECK_INT(VARS(CHILD(0))->wait, 290);
    set_move(MOVE_WALK, 0.0F, 0.0F, 100);
    VARS(CHILD(0))->wait = 0;
    VARS(CHILD(0))->next = MOVE_FACE;
    run(1);
    CHECK_INT(VARS(CHILD(0))->next, MOVE_WALK);
    CHECK_INT(VARS(CHILD(0))->wait, 380);
}

TEST(a_turn_goes_about_within_an_eighth)
{
    static const struct {
        Float share;
        int target;
    } cases[] = {{0.5F, 0x8000}, {0.0F, 0x6000}, {0.75F, 0x9000}};
    int i;

    for (i = 0; i < 3; i++) {
        set_move(MOVE_WALK, 0.0F, 0.0F, 0);
        VARS(CHILD(0))->wait = 0;
        VARS(CHILD(0))->next = MOVE_TURN;
        roll_all(cases[i].share);
        run(1);
        CHECK_INT(THE_CAGE->move, MOVE_TURN);
        CHECK_INT((Uint16)THE_CAGE->target, cases[i].target);
        CHECK_INT(VARS(CHILD(0))->wait, -1);
        run(2);
        CHECK_INT(VARS(CHILD(0))->wait, -3);
    }
}

TEST(a_move_waits_for_the_blend)
{
    set_move(MOVE_WALK, 0.0F, 0.0F, 0);
    VARS(CHILD(0))->wait = 0;
    VARS(CHILD(0))->next = MOVE_FACE;
    THE_CAGE->blending = TRUE;
    THE_CAGE->blend = 0.9F;
    run(2);
    CHECK_INT(THE_CAGE->move, MOVE_WALK);
    CHECK_INT(THE_CAGE->blending, FALSE);
    run(1);
    CHECK_INT(THE_CAGE->move, MOVE_FACE);
}

TEST(its_action_plays_round)
{
    set_move(MOVE_WALK, 0.0F, 0.0F, 0);
    VARS(CHILD(0))->frame = 38.8F;
    run(1);
    CHECK_NEAR(VARS(CHILD(0))->frame, 0.25F, 1e-4F);
    VARS(CHILD(0))->frame = -1.0F;
    run(1);
    CHECK_NEAR(VARS(CHILD(0))->frame, 38.45F, 1e-4F);
}

/* ---- the picture --------------------------------------------------------- */

TEST(a_shut_cage_is_drawn_whole)
{
    int i;

    set_move(MOVE_WALK, 1.0F, 0.0F, 0);
    THE_CAGE->swing = 0x4000;
    run(1);
    CHECK_INT(taken, SHUT_PICTURES);
    CHECK_PTR(pictures[0].model, &models[13]);
    CHECK_AT(pictures[0].at, 1010.0F, 20.0F, 30.0F);
    for (i = 0; i < CAGE_PIECES; i++) {
        CHECK_PTR(pictures[1 + i].model, &models[i]);
        CHECK_AT(pictures[1 + i].at, 1010.0F + (Float)i, 21.0F,
                 30.0F - (Float)i);
    }
    CHECK_PTR(pictures[14].model, &models[14]);
    CHECK_AT(pictures[14].at, 1015.0F, 26.0F, 37.0F);
    CHECK_AT(pictures[14].side, 1015.0F, 26.0F, 36.0F);
    CHECK_AT(pictures[15].at, 1015.0F, 26.0F, 35.0F);
    CHECK_AT(pictures[16].at, 1015.0F, 26.0F, 39.0F);
    CHECK_PTR(acted, &saru_walk_action);
    CHECK_AT(monkey_at, 1011.0F, 24.0F, 30.0F);
}

TEST(its_tail_curls_from_the_pose)
{
    set_move(MOVE_WALK, 0.0F, 0.0F, 0);
    VARS(CHILD(0))->frame = 7.0F;
    CHILD(0)->timer = 0;
    run(1);
    CHECK_FLOAT(acted_frame, 7.0F);
    CHECK_PTR(pictures[17].model, &saru_body_prism_model);
    CHECK_AT(pictures[17].at, 200.0F, 7.0F, 0.0F);
    CHECK_AT(pictures[17].side, 200.4F, 7.0F, 0.0F);
    CHECK_AT(pictures[18].at, 200.0F + 0.63367F, 7.0F, 0.0F);
    CHECK_AT(pictures[18].side, 200.63367F + (0.4F * njCos(1536)),
             7.0F + (0.4F * njSin(1536)), 0.0F);
    CHECK_PTR(pictures[25].model, &saru_arm_prism_model);
    CHECK_NEAR(pictures[25].side.y - pictures[25].at.y, 0.8F * njSin(8 * 1536),
               1e-2F);
}

TEST(its_tail_blends_with_its_action)
{
    begin();
    run(1);
    CHECK_INT(acted == NULL, 1);
    CHECK_FLOAT(linked, 0.0F);
    CHECK_AT(pictures[17].at, 0.0F, 0.0F, 0.0F); /* the jump's */
    THE_CAGE->blend = 0.25F;
    THE_CAGE->link.frame[0] = 8.0F;
    run(1);
    CHECK_FLOAT(linked, 0.25F);
    CHECK_AT(pictures[17].at, 50.0F, 6.0F, 0.0F);
}

TEST(the_middle_swings)
{
    set_move(MOVE_WALK, 0.0F, 0.0F, 0);
    CHILD(0)->timer = 51;
    run(1);
    CHECK_NEAR(THE_CAGE->swing, 10240.0F * njSin(16320), 2.0F);
    CHILD(0)->timer = 153;
    run(1);
    CHECK_NEAR(THE_CAGE->swing, 10240.0F * njSin(48960), 2.0F);
}

/* ---- the cage broken ----------------------------------------------------- */

TEST(who_breaks_it_open)
{
    int i, j;

    for (i = 0; i < CHARACTER_COUNT; i++) {
        for (j = 0; j < 2; j++) {
            Bool breaks =
                j == 1 && (i == CHARACTER_SONIC || i == CHARACTER_E102);

            begin_as(i, (Float)j);
            run(1);
            CHECK_INT(CHILD(0)->submode, CAGE_SHUT);
            CHILD(0)->flags |= COLLISION_DAMAGED;
            run(1);
            CHECK_INT(CHILD(0)->submode, breaks ? CAGE_BLOWN : CAGE_SHUT);
            CHECK_INT(bombs, breaks);
            CHECK_INT(booms, breaks);
            CHECK_INT(released, i == CHARACTER_E102);
        }
    }
}

TEST(a_switch_breaks_it_for_knuckles)
{
    begin_as(CHARACTER_KNUCKLES, 0.0F);
    run(1);
    monkey_cage_set_flag(0, TRUE);
    run(1);
    CHECK_INT(CHILD(0)->submode, CAGE_BLOWN);
}

static void begin_blown(void)
{
    begin();
    CHILD(0)->ang.y = 0x4000;
    CHILD(0)->flags |= COLLISION_DAMAGED;
    run(1);
    CHECK_INT(CHILD(0)->submode, CAGE_BLOWN);
}

TEST(its_parts_fly_outward)
{
    struct monkey_cage_piece *piece;
    int i;

    begin_blown();
    CHECK_AT(bomb_at, 1030.0F, 24.0F, -10.0F);
    for (i = 0; i < CAGE_PIECES; i++) {
        piece = &THE_CAGE->pieces[i];
        CHECK_AT(piece->pos, 10.0F + (Float)i, 21.0F, 30.0F - (Float)i);
        CHECK_NEAR(piece->speed.x, 1.0F + (0.1F * (Float)i), 1e-4F);
        CHECK_NEAR(piece->speed.y, 3.1F, 1e-4F);
        CHECK_NEAR(piece->speed.z, 3.0F - (0.1F * (Float)i), 1e-4F);
        CHECK_INT(piece->ang.x | piece->ang.y | piece->ang.z, 0);
        CHECK_NEAR(piece->spin.x, 0.0625F * ((Float)RAND_MAX + 1.0F), 1.0F);
    }
    piece = &THE_CAGE->pieces[CAGE_PIECES]; /* at its x all round */
    CHECK_AT(piece->pos, 15.0F, 15.0F, 15.0F);
    CHECK_NEAR(piece->speed.y, 2.5F, 1e-4F);
    CHECK_NEAR(piece->speed.z, 1.5F, 1e-4F);
}

TEST(its_parts_fall_slow_and_smoke)
{
    struct monkey_cage_piece *piece;

    begin_blown();
    registered = 0;
    piece = &THE_CAGE->pieces[0];
    piece->spin.x = 1000;
    run(1);
    CHECK_INT(registered, 0);
    CHECK_AT(piece->pos, 11.0F, 24.1F, 33.0F);
    CHECK_INT(piece->ang.x, 1000);
    CHECK_INT(piece->spin.x, 960);
    CHECK_NEAR(piece->speed.x, 0.985F, 1e-4F);
    CHECK_NEAR(piece->speed.y, (3.1F - 0.0272222F) * 0.985F, 1e-4F);
    CHECK_INT(dusts, PIECES);
    /* the last is the swinging part's, turned with the cage */
    CHECK_AT(dust_at, 1016.5F, 17.5F, -16.5F);
    CHECK_NEAR(dust_speed.x, 1.5F * 0.985F, 1e-3F);
    CHECK_NEAR(dust_speed.z, -1.5F * 0.985F, 1e-3F);
    run(7);
    CHECK_INT(dusts, PIECES);
    run(1);
    CHECK_INT(dusts, 2 * PIECES);
}

TEST(its_parts_are_drawn_until_they_are_gone)
{
    begin_blown();
    CHILD(0)->ang.y = 0;
    THE_CAGE->pieces[0].ang.x = 0x4000;
    THE_CAGE->pieces[13].ang.z = 0x4000;
    THE_CAGE->fade = -0.5F;
    run(1);
    CHECK_INT(taken, CAGE_PIECES + 3);
    CHECK_AT(pictures[0].at, 1010.0F, 21.0F, 30.0F);
    CHECK_AT(pictures[0].up, 1010.0F, 21.0F, 31.0F);
    CHECK_PTR(pictures[13].model, &models[14]);
    CHECK_FLOAT(pictures[13].fade, 0.0F);
    CHECK_PTR(pictures[14].model, &models[15]);
    CHECK_AT(pictures[14].at, 1015.0F, 17.0F, 15.0F);
    CHECK_FLOAT(pictures[14].fade, -0.5F);
    CHECK_AT(pictures[15].at, 1015.0F, 13.0F, 15.0F);
    CHECK_FLOAT(pictures[15].fade, -0.5F);
    CHECK_FLOAT(fade_now, 0.0F);
    CHECK_NEAR(THE_CAGE->fade, -0.5F - (1.0F / 55.0F), 1e-5F);
    run(100);
    CHECK_FLOAT(THE_CAGE->fade, -1.0F);
    run(138);
    CHECK_INT(CHILD(0)->submode, CAGE_BLOWN);
    run(1);
    CHECK_INT(CHILD(0)->submode, CAGE_GONE);
    run(1);
    CHECK_INT(taken, 0);
    CHECK_INT(bombs, 1);
}
