/* modules/adv00/elevators.c: who each elevator opens for, its doors, the
 * ride, its floor, and the lights on the way to Twinkle Park */
#include "check.h"

#include "adv00/elevators.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)
#define IT_SHAPE(i) (&children[0].shapes[i])
#define FLOOR_TASK (&children[1].task)

static NJS_MATRIX stack[16];
static struct task_force force;
static NJS_OBJECT panels[4], world_floor;
static NJS_MODEL models[6];
static NJS_MATERIAL light_mats[2];
static Bool leaves, editing, near_door, near_far, inside;
static int character, sounds, modes, last_mode, faced, fades, faded_to;
static int entrance, stepped, orphaned, floors, floors_freed, floors_out;
static int draws, trees, dropped, stage_act;
static NJS_MODEL *drawn[5];
static NJS_POINT3 drawn_at[5], drawn_side[5];
static NJS_OBJECT *last_tree;
static NJS_POINT3 lights_at[LIGHTS];

Bool placement_try_leave(struct task *task)
{
    CHECK_PTR(task, TASK);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, TASK);
    return editing;
}

void placement_kill(struct task *task)
{
    CHECK_PTR(task, TASK);
    dropped++;
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

Bool event_flag_check(int flag)
{
    return event_flags[flag];
}

int player_in_cylinder(NJS_POINT3 *pos, Float radius, Float height)
{
    CHECK_FLOAT(radius, height);
    CHECK_FLOAT(pos->y, 200.0F);
    if (radius == 10.0F) { /* 18 behind the doors */
        CHECK_NEAR(pos->x, 100.0F - (18.0F * njSin(IT->ang.y)), 1e-3F);
        CHECK_NEAR(pos->z, 300.0F - (18.0F * njCos(IT->ang.y)), 1e-3F);
        return inside;
    }
    CHECK_FLOAT(pos->x, 100.0F);
    CHECK_FLOAT(pos->z, 300.0F);
    CHECK(radius == 20.0F || radius == 30.0F);
    return radius == 20.0F ? near_door : near_far;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    last_mode = mode;
    modes++;
}

void player_set_heading(Sint8 player, Angle heading)
{
    CHECK_INT(player, 0);
    faced = heading;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(se, 531);
    CHECK_INT(id + priority + volume, 0);
    sounds++;
    return 0;
}

void stage_set_entrance(Sint8 number)
{
    entrance = number;
}

void stage_fade_to(Uint8 stage, Uint8 act)
{
    CHECK_INT(act, 0);
    faded_to = stage;
    fades++;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)stage_act;
}

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    struct task *task = task_create(flags, 2, step);

    CHECK(flags & TASK_FORCE);
    CHECK(step == elevator_floor_init);
    task->parent = parent;
    task->work->pos = parent->work->pos;
    task->work->ang = parent->work->ang;
    memset(&force, 0x55, sizeof force);
    task->force = &force;
    return task;
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    stepped++;
}

void task_destroy_children(struct task *task)
{
    CHECK_PTR(task, TASK);
    orphaned++;
}

NJS_OBJECT *world_object_alloc(void)
{
    memset(&world_floor, 0x55, sizeof world_floor);
    return &world_floor;
}

void world_object_free(NJS_OBJECT *object)
{
    CHECK_PTR(object, &world_floor);
    CHECK_INT(floors_out, 1); /* out of the world first */
    floors_freed++;
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, WORLD_SMALL | WORLD_SOLID);
    CHECK_PTR(task, FLOOR_TASK);
    CHECK_PTR(object, &world_floor);
    floors++;
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    CHECK_PTR(task, FLOOR_TASK);
    CHECK_PTR(object, &world_floor);
    floors_out++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    CHECK_PTR(texlist, &ss_twins_texlist);
    return 1;
}

void draw_model(NJS_MODEL *model)
{
    drawn[draws % 5] = model;
    drawn_at[draws % 5] = placed(0.0F, 0.0F, 0.0F);
    drawn_side[draws % 5] = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

void draw_tree(NJS_OBJECT *object)
{
    last_tree = object;
    lights_at[trees % LIGHTS] = placed(0.0F, 0.0F, 0.0F);
    trees++;
}

/* a task at 100, 200, 300, not yet stepped, for a character with no flags */
static void place(void (*step)(struct task *task), int who)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(event_flags, 0, FLAG_COUNT);
    leaves = editing = near_door = near_far = inside = FALSE;
    character = who;
    last_mode = faced = faded_to = entrance = -1;
    sounds = modes = fades = stepped = orphaned = 0;
    floors = floors_freed = floors_out = draws = trees = dropped = 0;
    stage_act = STAGE_ACT(STAGE_STATION_SQUARE, STATION_SQUARE_TWINKLE);
    elevator_object.model = highway_elevator_object.model = &models[0];
    elevator_object.child = highway_elevator_object.child = &panels[0];
    for (i = 0; i < 4; i++) {
        panels[i].model = &models[1 + i];
    }
    panels[0].child = &panels[1];
    panels[0].sibling = &panels[2];
    panels[2].child = &panels[3];
    task_create(TASK_WORK, 2, step);
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the hotel's elevator, which is always open */
static void begin(void)
{
    place(hotel_elevator_init, CHARACTER_BIG);
    run(1);
    CHECK(TASK->step == elevator_step);
}

/* its steps until it leaves a mode */
static int steps_in(int mode)
{
    int count = 0;

    while (IT->mode == mode) {
        CHECK(count++ < 1000);
        run(1);
    }
    return count;
}

/* ---- its start ----------------------------------------------------------- */

static const struct {
    void (*init)(struct task *task);
    int stage;
    NJS_OBJECT *object;
    Float height;
} elevators[3] = {
    {lookout_elevator_init, STAGE_CHAOS2, &elevator_object, 12.5F},
    {hotel_elevator_init, STAGE_ALIFE_SS, &elevator_object, 12.5F},
    {highway_elevator_init, STAGE_HIGHWAY, &highway_elevator_object, 20.0F}};

TEST(each_elevator_starts_shut_with_a_floor)
{
    int i;

    for (i = 0; i < 3; i++) {
        place(elevators[i].init, CHARACTER_BIG);
        IT->ang.x = IT->ang.z = 5;
        IT->ang.y = 0x4000;
        IT->scl.x = 3.0F;
        run(1);
        CHECK_INT(IT->ang.x | IT->ang.z, 0);
        CHECK_FLOAT(IT->scl.x, 0.0F);
        CHECK_INT(IT->mode, DOORS_SHUT);
        CHECK_INT(IT->tick, elevators[i].stage);
        CHECK_INT(IT->submode, 0);
        CHECK_PTR(VARS(IT)->object, elevators[i].object);
        CHECK_INT(children[0].collision.count, 5);
        CHECK_FLOAT(IT_SHAPE(0)->size_y, elevators[i].height);
        CHECK_INT(made, 2);
        CHECK_PTR(FLOOR_TASK->parent, TASK);
        TASK->destructor(TASK);
        CHECK_INT(orphaned, 1);
        place(elevators[i].init, CHARACTER_BIG);
        editing = TRUE;
        run(1);
        CHECK_INT(made, 1);
        CHECK_PTR(IT->collision, NULL);
        run(1);
        CHECK_INT(draws, 5);
        CHECK_INT(registered + stepped, 0);
    }
}

TEST(the_floor_is_the_elevator_in_the_world)
{
    place(highway_elevator_init, CHARACTER_BIG);
    IT->ang.y = 0x4000;
    run(1);
    STEP_CHILD(1);
    CHECK_INT(floors, 1);
    CHECK_FLOAT(world_floor.pos[0], 100.0F);
    CHECK_FLOAT(world_floor.pos[1], 200.0F);
    CHECK_FLOAT(world_floor.pos[2], 300.0F);
    CHECK_INT(world_floor.ang[0], 0);
    CHECK_INT(world_floor.ang[1], 0x4000);
    CHECK_INT(world_floor.ang[2], 0);
    CHECK_FLOAT(world_floor.scl[0], 1.0F);
    CHECK_FLOAT(world_floor.scl[1], 1.0F);
    CHECK_FLOAT(world_floor.scl[2], 1.0F);
    CHECK_PTR(world_floor.model, &models[0]);
    CHECK_PTR(world_floor.child, NULL);
    CHECK_PTR(world_floor.sibling, NULL);
    CHECK(CHILD(1)->flags & WORLD_TESTED);
    CHECK_FLOAT(force.speed.x + force.speed.y + force.speed.z, 0.0F);
    CHECK_INT(force.turn.x | force.turn.y | force.turn.z, 0);
    STEP_CHILD(1);
    CHECK_INT(floors, 1);
    FLOOR_TASK->destructor(FLOOR_TASK);
    CHECK_INT(floors_freed, 1);
    VARS(CHILD(1))->object = NULL;
    FLOOR_TASK->destructor(FLOOR_TASK);
    CHECK_INT(floors_freed, 1);
}

/* ---- whom it opens for --------------------------------------------------- */

TEST(the_way_to_the_highway_opens_with_the_story)
{
    int who;

    for (who = CHARACTER_SONIC; who <= CHARACTER_BIG; who++) {
        Bool may = who == CHARACTER_SONIC || who == CHARACTER_TAILS;
        int mine = who == CHARACTER_SONIC ? FLAG_SONIC_SS_ENTRANCE_HIGHWAY
                                          : FLAG_TAILS_SS_ENTRANCE_HIGHWAY;
        int others = who == CHARACTER_SONIC ? FLAG_TAILS_SS_ENTRANCE_HIGHWAY
                                            : FLAG_SONIC_SS_ENTRANCE_HIGHWAY;

        place(highway_elevator_init, who);
        event_flags[others] = 1;
        near_door = TRUE;
        run(5);
        CHECK(TASK->step == elevator_wait_open);
        CHECK_INT(IT->mode, DOORS_SHUT);
        CHECK_INT(registered, 4);
        CHECK_INT(stepped, 4);
        CHECK_INT(draws, 20);
        event_flags[mine] = 1; /* it opens while it stands */
        run(1);
        CHECK_INT(TASK->step == elevator_step, may);
        run(1);
        CHECK_INT(IT->mode, may ? DOORS_OPENING : DOORS_SHUT);
        place(highway_elevator_init, who);
        event_flags[mine] = 1;
        run(1);
        CHECK_INT(TASK->step == elevator_step, may);
    }
}

TEST(the_lookout_opens_for_knuckles_until_chaos_2)
{
    int who, flags;

    for (who = CHARACTER_SONIC; who <= CHARACTER_BIG; who++) {
        for (flags = 0; flags < 4; flags++) {
            place(lookout_elevator_init, who);
            event_flags[FLAG_KNUCKLES_LOOKOUT] = flags & 1;
            event_flags[FLAG_KNUCKLES_CLEAR_CHAOS2] = flags >> 1;
            run(1);
            CHECK_INT(TASK->step == elevator_step,
                      who == CHARACTER_KNUCKLES && flags == 1);
        }
    }
}

TEST(a_waiting_elevator_can_leave)
{
    place(lookout_elevator_init, CHARACTER_KNUCKLES);
    run(1);
    leaves = TRUE;
    event_flags[FLAG_KNUCKLES_LOOKOUT] = 1;
    run(1);
    CHECK(TASK->step == elevator_wait_open);
    CHECK_INT(draws, 0);
    leaves = FALSE;
    editing = TRUE;
    run(1);
    CHECK(TASK->step == elevator_wait_open);
    CHECK_INT(draws, 5);
    CHECK_INT(registered, 0);
    editing = FALSE;
    VARS(IT)->open_test = NULL;
    run(1);
    CHECK(TASK->step == elevator_wait_open);
}

/* ---- its doors ----------------------------------------------------------- */

/* which shapes are on, a bit each */
static int solid(void)
{
    int bits = 0, i;

    for (i = 0; i < 5; i++) {
        bits |= !(IT_SHAPE(i)->flags & SHAPE_OFF) << i;
    }
    return bits;
}

TEST(the_doors_open_for_a_player_and_shut_behind)
{
    int count;

    begin();
    near_far = TRUE;
    run(3);
    CHECK_INT(IT->mode, DOORS_SHUT);
    CHECK_INT(sounds, 0);
    near_door = TRUE;
    run(1);
    CHECK_INT(IT->mode, DOORS_OPENING);
    CHECK_INT(sounds, 1);
    CHECK_FLOAT(IT->scl.x, 0.0F);
    run(10);
    CHECK_NEAR(IT->scl.x, 1.0F, 1e-4F);
    CHECK_NEAR(IT_SHAPE(0)->center.x, 7.0F, 1e-3F);
    CHECK_NEAR(IT_SHAPE(1)->center.x, -7.0F, 1e-3F);
    CHECK_INT(solid(), 0x1b);
    count = steps_in(DOORS_OPENING);
    CHECK(count == 40 || count == 41);
    CHECK_FLOAT(IT->scl.x, 5.0F);
    CHECK_FLOAT(IT_SHAPE(0)->center.x, 15.0F);
    CHECK_INT(IT->mode, DOORS_OPEN);
    near_door = FALSE;
    run(200); /* player 0 stays within 30 */
    CHECK_INT(IT->mode, DOORS_OPEN);
    CHECK_INT(IT->timer, 111);
    near_far = FALSE;
    run(1);
    CHECK_INT(IT->mode, DOORS_CLOSING);
    CHECK_INT(sounds, 2);
    run(10);
    CHECK_NEAR(IT->scl.x, 4.0F, 1e-4F);
    CHECK_NEAR(IT_SHAPE(0)->center.x, 13.0F, 1e-3F);
    count = steps_in(DOORS_CLOSING);
    CHECK(count == 40 || count == 41);
    CHECK_INT(IT->mode, DOORS_SHUT);
    CHECK_FLOAT(IT->scl.x, 0.0F);
    CHECK_INT(IT->timer, 0);
    CHECK_INT(solid(), 0x1c);
    CHECK_INT(modes, 0);
}

TEST(open_doors_wait_111_steps)
{
    begin();
    near_door = TRUE;
    run(1);
    steps_in(DOORS_OPENING);
    CHECK_INT(steps_in(DOORS_OPEN), 112);
    CHECK_INT(IT->mode, DOORS_CLOSING);
}

TEST(an_elevator_can_leave)
{
    begin();
    leaves = near_door = TRUE;
    run(1);
    CHECK_INT(IT->mode, DOORS_SHUT);
    CHECK_INT(draws, 0);
}

TEST(the_editors_doors_move_without_shapes)
{
    place(hotel_elevator_init, CHARACTER_BIG);
    editing = near_door = TRUE;
    run(2);
    steps_in(DOORS_OPENING);
    steps_in(DOORS_OPEN);
    steps_in(DOORS_CLOSING);
    CHECK_INT(registered + stepped, 0);
    CHECK_INT(IT->mode, DOORS_SHUT);
}

/* ---- the ride ------------------------------------------------------------ */

TEST(player_0_rides_after_51_steps_inside)
{
    int i, count;

    for (i = 0; i < 3; i++) {
        place(elevators[i].init, CHARACTER_KNUCKLES);
        IT->ang.y = 0x3000;
        run(1);
        TASK->step = elevator_step;
        near_door = near_far = TRUE;
        run(1);
        steps_in(DOORS_OPENING);
        inside = TRUE;
        run(50);
        CHECK_INT(IT->mode, DOORS_OPEN);
        inside = FALSE; /* a step out starts it over */
        run(1);
        inside = TRUE;
        run(50);
        CHECK_INT(IT->mode, DOORS_OPEN);
        CHECK_INT(modes, 0);
        run(1);
        CHECK_INT(IT->mode, DOORS_LEAVING);
        CHECK_INT(sounds, 2);
        CHECK_INT(last_mode, PLAYER_MODE_STILL);
        CHECK_INT(faced, 0x3000);
        CHECK_FLOAT(IT->pos.x, 100.0F);
        CHECK_FLOAT(IT->pos.z, 300.0F);
        count = steps_in(DOORS_LEAVING);
        CHECK(count == 50 || count == 51);
        CHECK_INT(IT->mode, DOORS_GONE);
        CHECK_FLOAT(IT->scl.x, 0.0F);
        CHECK_INT(last_mode, PLAYER_MODE_RESET);
        CHECK_INT(entrance, 0);
        CHECK_INT(fades, 1);
        CHECK_INT(faded_to, elevators[i].stage);
        run(300);
        CHECK_INT(IT->mode, DOORS_GONE);
        CHECK_INT(fades, 1);
        CHECK_INT(modes, 2);
    }
}

/* ---- its draw ------------------------------------------------------------ */

TEST(its_inner_panels_slide_twice_as_far)
{
    static const Float at[5] = {0.0F, -2.0F, -4.0F, 2.0F, 4.0F};
    int i;

    begin();
    IT->scl.x = 2.0F;
    TASK->draw(TASK);
    CHECK_INT(draws, 5);
    for (i = 0; i < 5; i++) {
        CHECK_PTR(drawn[i], &models[i]);
        CHECK_AT(drawn_at[i], 100.0F + at[i], 200.0F, 300.0F);
        CHECK_AT(drawn_side[i], 100.0F + at[i] + (i >= 3 ? -1.0F : 1.0F),
                 200.0F, 300.0F);
    }
    IT->ang.y = 0x4000;
    TASK->draw(TASK);
    CHECK_AT(drawn_at[2], 100.0F, 200.0F, 304.0F);
}

/* ---- the lights, and O ROUKA --------------------------------------------- */

TEST(the_corridor_goes_outside_the_editor)
{
    place(corridor_step, CHARACTER_SONIC);
    editing = TRUE;
    run(1);
    CHECK_INT(dropped, 0);
    editing = FALSE;
    run(1);
    CHECK_INT(dropped, 1);
}

/* the lights as twinkle_lights_start makes them */
static void begin_lights(void)
{
    int i;

    place(twinkle_lights_init, CHARACTER_SONIC);
    made = 0;
    twinkle_light_object.model = &models[4];
    twinkle_light_lit_object.model = &models[5];
    models[4].mats = &light_mats[0];
    models[5].mats = &light_mats[1];
    for (i = 0; i < LIGHTS; i++) {
        twinkle_light_places[i][0] = (Float)(10 * i);
        twinkle_light_places[i][1] = (Float)(-20 * i);
    }
    twinkle_lights_start();
}

TEST(the_lights_run_only_in_their_act)
{
    begin_lights();
    CHECK_INT(made, 1);
    run(2);
    CHECK_INT(trees, LIGHTS);
    stage_act++;
    run(1);
    CHECK_INT(killed, 1);
    CHECK_INT(trees, LIGHTS);
    made = 0;
    twinkle_lights_start();
    CHECK_INT(made, 0);
    place(twinkle_lights_init, CHARACTER_SONIC);
    stage_act++;
    run(1);
    CHECK_INT(killed, 1);
    CHECK(TASK->draw == NULL);
}

TEST(the_lights_blink_every_70_steps)
{
    begin_lights();
    run(1);
    run(69);
    CHECK_PTR(last_tree, &twinkle_light_object);
    CHECK_INT((int)light_mats[0].attr_texId, 10);
    run(1);
    CHECK_PTR(last_tree, &twinkle_light_lit_object);
    CHECK_INT((int)light_mats[1].attr_texId, 12);
    run(70); /* the 140th still shows them lit */
    CHECK_PTR(last_tree, &twinkle_light_lit_object);
    CHECK_INT(LIGHTS_VARS(IT)->steps, 0);
    run(1);
    CHECK_PTR(last_tree, &twinkle_light_object);
    TASK->destructor(TASK);
}

TEST(the_lights_stand_on_either_side)
{
    int lit, i;

    begin_lights();
    run(1);
    for (lit = 0; lit < 2; lit++) {
        LIT(IT) = (Sint8)lit;
        TASK->draw(TASK);
        for (i = 0; i < LIGHTS; i++) {
            Float side = (i ^ lit) & 1 ? -6.0F : 6.0F;
            Float x = 10.0F * (Float)i;
            Float z = -20.0F * (Float)i;

            CHECK_AT(lights_at[i], x + (i >= 18 ? side : 0.0F), 50.01F,
                     z + (i >= 18 ? 0.0F : side));
        }
    }
}
