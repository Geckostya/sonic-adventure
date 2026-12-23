/* the cases the Egg Carrier's two trains share, the deck's and the inside's.
 * the including file defines, after the module:
 *   ROUTE        the motion the train follows
 *   LENGTHS      the record's member that holds the route's lengths
 *   FLOORS_OPEN  the flag of a car whose doors stand open
 *   FRONT_FLOOR, REAR_FLOOR  the objects of the cars' floors
 *   STOP_AT      the front car's distance along the route at the stop
 *   CALL_SPEED   the train's speed as it is called */

#include <ninja.h>
#include <string.h>

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/invert.h"
#include "modules/b_chaos0/placed.h"

/* the tasks, in the order they are made */
#define TRAIN 0
#define FRONT 1
#define REAR 2
#define FLOOR_F 3
#define FLOOR_R 4
#define PARTS 5
#define THE_TRAIN MONORAIL(&children[TRAIN].task)

/* the train's modes, whose values the two modules share */
#define M_WAIT 2
#define M_LEAVE 3
#define M_COME 4
#define M_STOP 5
#define M_SHUT 7
#define M_BOARD 8

/* the route: frames 100 apart along x, 5 up */
#define FRAMES 22
#define FRAME_SPAN 100.0F
#define ROUTE_LENGTH ((FRAMES - 2) * FRAME_SPAN)

static NJS_MATRIX stack[16];
static struct task_work hero;
static NJS_OBJECT worlds[8], door_nodes[2][2];
static NJS_MODEL solid_models[4];
static int character, entrance, act, flag_asked;
static Bool allowed, near;
static int refused = -2; /* a flag that isn't set, whatever allowed is */
static Angle route_turn;
static int worlds_lent, added, removed, returned, freed, orphans;
static int pads_off, pads_on, comes, doors_sounds, suspended;
static int entrance_set, went_stage, went_act, trips;
static int trees;
static NJS_OBJECT *last_tree;
static NJS_POINT3 tree_at, tree_side;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 3, step);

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
    CHECK(task != NULL);
    orphans++;
}

void heap_free(void *mem)
{
    CHECK(mem != NULL);
    freed++;
}

int get_character(void)
{
    return character;
}

Bool event_flag_check(int flag)
{
    flag_asked = flag;
    return allowed && flag != refused;
}

Sint8 stage_get_entrance(void)
{
    return entrance;
}

void stage_set_entrance(Sint8 to)
{
    entrance_set = to;
}

void story_go_to(int stage, int to)
{
    went_stage = stage;
    went_act = to;
    trips++;
}

void pad_disable_player(Uint8 player)
{
    CHECK_INT(player, BOTH_PADS);
    pads_off++;
}

void pad_enable_player(Uint8 player)
{
    CHECK_INT(player, BOTH_PADS);
    pads_on++;
}

void player_suspend(Uint8 player)
{
    CHECK_INT(player, 0);
    suspended++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id | priority | volume, 0);
    if (se == SE_MONORAIL_COMES) {
        comes++;
    } else {
        CHECK_INT(se, SE_MONORAIL_DOORS);
        doors_sounds++;
    }
    return 0;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK(pos != NULL);
    CHECK_FLOAT(radius, 100.0F);
    return near;
}

NJS_OBJECT *world_object_alloc(void)
{
    return &worlds[worlds_lent++];
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK(object != NULL);
    returned++;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    int i = (int)((struct child *)task - children);

    CHECK_INT(flags, i <= REAR ? WORLD_MEDIUM | WORLD_MOVES |
                                     WORLD_UNCLIMBABLE | WORLD_SOLID
                               : WORLD_MEDIUM | WORLD_SOLID);
    CHECK(object != NULL);
    added++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK(task != NULL);
    CHECK(object != NULL);
    removed++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_tree(NJS_OBJECT *object)
{
    last_tree = object;
    tree_at = placed(0.0F, 0.0F, 0.0F);
    tree_side = placed(1.0F, 0.0F, 0.0F);
    trees++;
}

static void route_pose(NJS_OBJECT *object, NJS_MOTION *motion,
                       NJS_MOTION_DATA *data, Float frame)
{
    CHECK_PTR(object, &marker_object);
    CHECK_PTR(motion, &ROUTE);
    CHECK(frame >= 0.0F);
    data->pos[0] = frame * FRAME_SPAN;
    data->pos[1] = 5.0F;
    data->pos[2] = 0.0F;
    data->ang[0] = data->ang[2] = 0;
    data->ang[1] = route_turn;
}

static void step(int i)
{
    trees = 0;
    STEP_CHILD(i);
}

static void run(int count)
{
    while (count-- > 0) {
        step(TRAIN);
    }
}

/* the train and its parts, waiting for the station's call, or as an entrance
 * has them */
static void begin_at(int in_act, int from)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(worlds, 0, sizeof worlds);
    player_work[0] = &hero;
    ROUTE.nbFrame = FRAMES;
    monorail_front_object.child = &door_nodes[0][0];
    door_nodes[0][0].child = &door_nodes[0][1];
    monorail_rear_object.child = &door_nodes[1][0];
    door_nodes[1][0].child = &door_nodes[1][1];
    monorail_front_solid_object.model = &solid_models[0];
    monorail_rear_solid_object.model = &solid_models[1];
    FRONT_FLOOR.model = &solid_models[2];
    REAR_FLOOR.model = &solid_models[3];
    character = CHARACTER_SONIC;
    entrance = from;
    act = in_act;
    allowed = TRUE;
    near = FALSE;
    route_turn = 0;
    worlds_lent = added = removed = returned = freed = orphans = 0;
    pads_off = pads_on = comes = doors_sounds = suspended = 0;
    entrance_set = went_stage = went_act = trips = 0;
    event_flags[FLAG_MONORAIL_CALLED] = 0;
    task_create(TASK_WORK, 3, egg_carrier_monorail_step);
    children[TRAIN].task.motion = NULL;
    run(1);
}

/* the train at its stop with its doors open */
static void begin_open(void)
{
    begin_at(0, 0);
    event_flags[FLAG_MONORAIL_CALLED] = 1;
    run(1);
    THE_TRAIN->distance = STOP_AT;
    near = TRUE;
    hero.pos.y = 1000.0F;
    run(1 + 61 + 90);
}

/* player 0 at a place in a car's own frame, the cars unturned */
static void stand_in(int car, Float x, Float y, Float z)
{
    hero.pos.x = CHILD(car)->pos.x + x;
    hero.pos.y = CHILD(car)->pos.y + y;
    hero.pos.z = CHILD(car)->pos.z + z;
}

/* ---- the train ----------------------------------------------------------- */

TEST(it_measures_its_route_and_makes_its_cars)
{
    int i;

    begin_at(0, 0);
    CHECK_INT(made, PARTS);
    CHECK_INT(CHILD(TRAIN)->mode, M_WAIT);
    CHECK_FLOAT(THE_TRAIN->stop, STOP_AT);
    CHECK_INT(THE_TRAIN->doors, DOORS_SHUT);
    CHECK_PTR(THE_TRAIN->front, CHILD(FRONT));
    CHECK_PTR(THE_TRAIN->rear, CHILD(REAR));
    CHECK_FLOAT(THE_TRAIN->length, ROUTE_LENGTH);
    for (i = 0; i < FRAMES - 1; i++) {
        CHECK_FLOAT(THE_TRAIN->LENGTHS[i], i < FRAMES - 2 ? FRAME_SPAN : 0.0F);
    }
    CHECK_INT(added, 2);
    CHECK_PTR(worlds[0].model, &solid_models[0]);
    CHECK_PTR(worlds[1].model, &solid_models[1]);
    CHECK_FLOAT(worlds[0].scl[1], 1.0F);
}

TEST(it_does_nothing_until_its_story_flag)
{
    static const int flags[CHARACTER_COUNT] = {
        FLAG_SONIC_EC_MONORAIL,
        -1,
        FLAG_TAILS_EC_MONORAIL,
        FLAG_KNUCKLES_EC_MONORAIL,
        -1,
        FLAG_AMY_EC_MONORAIL,
        FLAG_E102_EC_MONORAIL,
        FLAG_BIG_EC_MONORAIL,
    };
    int i;

    begin_at(0, 0);
    event_flags[FLAG_MONORAIL_CALLED] = 1;
    allowed = FALSE;
    for (i = 0; i < CHARACTER_COUNT; i++) {
        character = i;
        run(1);
        CHECK_INT(flag_asked, flags[i]);
        CHECK_INT(CHILD(TRAIN)->mode, M_WAIT);
    }
}

TEST(it_comes_when_called)
{
    begin_at(0, 0);
    run(5);
    CHECK_INT(comes, 0);
    event_flags[FLAG_MONORAIL_CALLED] = 1;
    run(1);
    CHECK_INT(comes, 1);
    CHECK_INT(pads_off, 1);
    CHECK_INT(CHILD(TRAIN)->mode, M_COME);
    CHECK_FLOAT(THE_TRAIN->speed, CALL_SPEED);
    run(1);
    CHECK_FLOAT(THE_TRAIN->distance, CALL_SPEED);
    CHECK_FLOAT(THE_TRAIN->speed, 3.0F);
    THE_TRAIN->distance = STOP_AT - 203.0F;
    run(1); /* the slowing begins 200 short */
    CHECK_NEAR(THE_TRAIN->speed, 2.85F, 1e-4F);
    run(40);
    CHECK_FLOAT(THE_TRAIN->speed, 1.0F);
    THE_TRAIN->distance = STOP_AT - 1.5F;
    run(1);
    CHECK_INT(CHILD(TRAIN)->mode, M_COME);
    run(1);
    CHECK_INT(CHILD(TRAIN)->mode, M_STOP);
    CHECK_FLOAT(THE_TRAIN->distance, STOP_AT);
    CHECK_FLOAT(THE_TRAIN->speed, 0.0F);
    run(60);
    CHECK_INT(doors_sounds, 0);
    CHECK_INT(pads_on, 0);
    run(1);
    CHECK_INT(doors_sounds, 1);
    CHECK_INT(pads_on, 1);
    CHECK_INT(CHILD(TRAIN)->mode, M_BOARD);
}

TEST(an_empty_train_waits_again_past_its_route)
{
    begin_at(0, 0);
    event_flags[FLAG_MONORAIL_CALLED] = 1;
    CHILD(TRAIN)->mode = M_LEAVE;
    THE_TRAIN->distance = ROUTE_LENGTH - 2.0F;
    THE_TRAIN->speed = 1.0F;
    run(1);
    CHECK_NEAR(THE_TRAIN->speed, 1.05F, 1e-5F);
    CHECK_INT(CHILD(TRAIN)->mode, M_LEAVE);
    run(1);
    CHECK_INT(CHILD(TRAIN)->mode, M_WAIT);
    CHECK_INT(event_flags[FLAG_MONORAIL_CALLED], 0);
    CHECK_INT(trips, 0);
}

/* ---- the doors ----------------------------------------------------------- */

TEST(the_doors_open_a_little_then_all_the_way)
{
    int i;

    begin_at(0, 0);
    CHILD(TRAIN)->mode = M_STOP;
    CHILD(TRAIN)->timer = 0;
    run(1);
    CHECK_NEAR(THE_TRAIN->open, 0.035F, 1e-5F);
    run(5);
    CHECK_FLOAT(THE_TRAIN->open, 0.2F);
    run(14);
    CHECK_INT(THE_TRAIN->doors, DOORS_START_OPENING);
    run(1);
    CHECK_INT(THE_TRAIN->doors, DOORS_OPENING);
    CHECK_FLOAT(THE_TRAIN->open, 0.2F);
    for (i = 0; THE_TRAIN->doors == DOORS_OPENING; i++) {
        CHECK(i < 60);
        run(1);
    }
    CHECK(i == 53 || i == 54);
    CHECK_INT(THE_TRAIN->doors, DOORS_OPEN);
    CHECK_FLOAT(THE_TRAIN->open, 1.0F);
    CHECK_INT(door_nodes[0][0].ang[0], 10922);
    CHECK_INT(door_nodes[0][1].ang[0], 12288);
    CHECK_INT(door_nodes[1][0].ang[0], 10922);
    CHECK_INT(door_nodes[1][1].ang[0], 12288);
}

TEST(the_doors_shut_fast_then_slowly)
{
    begin_open();
    THE_TRAIN->doors = DOORS_START_SHUTTING;
    run(10);
    CHECK_NEAR(THE_TRAIN->open, 0.7F, 1e-4F);
    run(17);
    CHECK_INT(THE_TRAIN->doors, DOORS_SHUTTING);
    CHECK_FLOAT(THE_TRAIN->open, 0.2F);
    run(10);
    CHECK_NEAR(THE_TRAIN->open, 0.1F, 1e-4F);
    run(11);
    CHECK_INT(THE_TRAIN->doors, DOORS_SHUT);
    CHECK_FLOAT(THE_TRAIN->open, 0.0F);
    CHECK_INT(door_nodes[1][0].ang[0], 0);
}

/* ---- the cars ------------------------------------------------------------ */

TEST(the_cars_follow_the_route)
{
    begin_at(0, 0);
    CHILD(TRAIN)->mode = M_BOARD;
    route_turn = 0x4000;
    THE_TRAIN->distance = 0.0F;
    run(1);
    CHECK_AT(CHILD(FRONT)->pos, 0.0F, 5.0F, 0.0F);
    CHECK_AT(CHILD(REAR)->pos, 0.0F, 5.0F, 0.0F);
    THE_TRAIN->distance = 250.0F;
    run(1);
    CHECK_AT(CHILD(FRONT)->pos, 250.0F, 5.0F, 0.0F);
    CHECK_AT(CHILD(REAR)->pos, 166.0F, 5.0F, 0.0F);
    CHECK_FLOAT(worlds[1].pos[0], CHILD(REAR)->pos.x);
    CHECK_INT(worlds[1].ang[1], 0x4000);
    CHECK_INT(trees, 2);
    CHECK_PTR(last_tree, &monorail_rear_object);
    CHECK_AT(tree_side, 166.0F, 5.0F, -1.0F);
    CHECK_INT(registered, 4);
    children[FRONT].task.draw(&children[FRONT].task);
    CHECK_PTR(last_tree, &monorail_front_object);
    CHECK_AT(tree_at, 250.0F, 5.0F, 0.0F);
}

TEST(a_floor_is_solid_while_its_doors_are_open)
{
    begin_open();
    CHECK_INT(added, 4);
    CHECK_PTR(worlds[2].model, &solid_models[2]);
    CHECK_PTR(worlds[3].model, &solid_models[3]);
    CHECK_INT(CHILD(FRONT)->flags & WORLD_TESTED, WORLD_TESTED);
    CHECK_INT(CHILD(FRONT)->flags & FLOORS_OPEN, FLOORS_OPEN);
    CHECK_INT(CHILD(FLOOR_F)->flags & WORLD_TESTED, WORLD_TESTED);
    CHECK_NEAR(worlds[2].pos[0], STOP_AT, 1e-2F);
    CHECK_NEAR(worlds[3].pos[0], STOP_AT - 84.0F, 1e-2F);
    near = FALSE;
    run(1);
    CHECK_INT(CHILD(FRONT)->flags & WORLD_TESTED, 0);
    CHECK_INT(CHILD(FLOOR_F)->flags & WORLD_TESTED, 0);
    near = TRUE;
    THE_TRAIN->doors = DOORS_START_SHUTTING;
    run(1);
    CHECK_INT(CHILD(FRONT)->flags & WORLD_TESTED, WORLD_TESTED);
    CHECK_INT(CHILD(FRONT)->flags & FLOORS_OPEN, 0);
    CHECK_INT(CHILD(FLOOR_F)->flags & WORLD_TESTED, 0);
}

TEST(past_the_route_a_length_stands_for_a_frame)
{
    Float lengths[3] = {10.0F, 20.0F, 0.0F};

    CHECK_FLOAT(monorail_frame_at(lengths, 3, 0.0F), 0.0F);
    CHECK_FLOAT(monorail_frame_at(lengths, 3, 5.0F), 0.5F);
    CHECK_FLOAT(monorail_frame_at(lengths, 3, 10.0F), 1.0F);
    CHECK_FLOAT(monorail_frame_at(lengths, 3, 25.0F), 1.75F);
    CHECK_FLOAT(monorail_frame_at(lengths, 3, -5.0F), 0.0F);
    CHECK_FLOAT(monorail_frame_at(lengths, 3, 30.0F), 30.0F);
    CHECK_FLOAT(monorail_frame_at(lengths, 3, 99.0F), 30.0F);
}

/* ---- the ride ------------------------------------------------------------ */

TEST(only_inside_a_car_is_aboard)
{
    static const struct {
        Float x, y, z;
        Bool in;
    } cases[] = {
        {0.0F, -40.0F, 0.0F, TRUE},    {19.5F, -31.0F, 9.5F, TRUE},
        {-19.5F, -44.0F, -9.5F, TRUE}, {20.5F, -40.0F, 0.0F, FALSE},
        {-20.5F, -40.0F, 0.0F, FALSE}, {0.0F, -29.0F, 0.0F, FALSE},
        {0.0F, -46.0F, 0.0F, FALSE},   {0.0F, -40.0F, 10.5F, FALSE},
        {0.0F, -40.0F, -10.5F, FALSE},
    };
    int i;

    for (i = 0; i < 18; i++) {
        int car = i < 9 ? FRONT : REAR;

        begin_open();
        CHECK_INT(CHILD(TRAIN)->mode, M_BOARD);
        stand_in(car, cases[i % 9].x, cases[i % 9].y, cases[i % 9].z);
        run(1);
        CHECK_INT(CHILD(TRAIN)->mode, cases[i % 9].in ? M_SHUT : M_BOARD);
    }
}

TEST(the_box_turns_with_its_car)
{
    begin_open();
    route_turn = 0x4000;
    run(1);
    stand_in(FRONT, 15.0F, -40.0F, 0.0F); /* across the turned car */
    run(1);
    CHECK_INT(CHILD(TRAIN)->mode, M_BOARD);
    stand_in(FRONT, 0.0F, -40.0F, 15.0F);
    run(1);
    CHECK_INT(CHILD(TRAIN)->mode, M_SHUT);
}

TEST(a_far_car_cant_be_boarded)
{
    begin_open();
    near = FALSE;
    run(1);
    stand_in(FRONT, 0.0F, -40.0F, 0.0F);
    run(1);
    CHECK_INT(CHILD(TRAIN)->mode, M_BOARD);
}

/* player 0 aboard, and the train about to leave */
static void begin_ride(void)
{
    begin_open();
    stand_in(REAR, 0.0F, -40.0F, 0.0F);
    run(1);
    CHECK_INT(pads_off, 2);
    CHECK_INT(THE_TRAIN->doors, DOORS_START_SHUTTING);
    run(60);
    CHECK_INT(suspended, 0);
    CHECK_INT(CHILD(TRAIN)->mode, M_SHUT);
    run(1);
}

TEST(it_carries_him_off_once_its_doors_shut)
{
    begin_ride();
    CHECK_INT(suspended, 1);
    CHECK_INT(CHILD(TRAIN)->mode, M_LEAVE);
    run(1);
    CHECK_NEAR(THE_TRAIN->speed, 0.1F, 1e-5F);
    run(59);
    CHECK_INT(trips, 0);
    run(1);
    CHECK_INT(trips, 1);
    run(30);
    CHECK_INT(trips, 1); /* once */
}

TEST(it_waits_for_slow_doors)
{
    begin_open();
    CHILD(TRAIN)->mode = M_SHUT;
    CHILD(TRAIN)->timer = 0;
    THE_TRAIN->doors = DOORS_SHUTTING;
    THE_TRAIN->open = 0.055F;
    run(6);
    CHECK_INT(CHILD(TRAIN)->mode, M_SHUT);
    run(1);
    CHECK_INT(CHILD(TRAIN)->mode, M_LEAVE);
    CHECK_INT(suspended, 0); /* nobody aboard */
}

/* ---- the end ------------------------------------------------------------- */

TEST(it_gives_all_back)
{
    int i;

    begin_open();
    for (i = FRONT; i <= FLOOR_R; i++) {
        children[i].task.destructor(&children[i].task);
    }
    CHECK_INT(removed, 4);
    CHECK_INT(returned, 4);
    CHECK_INT(orphans, 2);
    children[TRAIN].task.destructor(&children[TRAIN].task);
    CHECK_INT(orphans, 3);
    CHECK_INT(freed, 2);
    CHECK_PTR(children[TRAIN].task.motion, NULL);
    children[TRAIN].task.destructor(&children[TRAIN].task);
    CHECK_INT(freed, 2);
    children[TRAIN].task.draw(&children[TRAIN].task);
}
