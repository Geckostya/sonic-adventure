/* modules/stg03/doors.c: the doors that rise from one side and shut from the
 * other, and the double door with its keys */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg03/doors.c"
/* the SDK's own again */
#undef Sint32

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define IT CHILD(0)
#define TASK (&children[0].task)
#define IT_SHAPE(i) (&children[0].shapes[i])

static NJS_MATRIX stack[16];
static struct task_work hero;
static NJS_OBJECT leaves[2];
static NJS_MODEL models[3];
static NJS_MATERIAL mats[3][4];
static Bool editing, leaving, switch_on[3];
static int trees, draws, act, unlit;
static Float asked_range;
static const NJS_OBJECT *last_tree;
static NJS_MODEL *drawn[3];
static NJS_POINT3 tree_at, tree_side, drawn_at[3], drawn_side[3];

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, TASK);
    asked_range = range;
    return leaving;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, TASK);
    return editing;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)(0x0300 | act);
}

Bool switch_is_on(Uint32 id)
{
    CHECK(id < 3);
    return switch_on[id];
}

Angle angle_distance(Angle from, Angle to)
{
    int difference = (Sint16)(to - from);

    return difference < 0 ? -difference : difference;
}

struct task *task_create_children(struct task_spec *spec, struct task *parent)
{
    int first = made;

    for (; spec->step != NULL; spec++) {
        struct task *task = task_create(spec->create, 2, spec->step);

        task->parent = parent;
        task->work->pos = parent->work->pos;
        njAddVector(&task->work->pos, &spec->pos);
        task->work->vars.l[0] = spec->var;
        task->work->scl.x = 9.0F;
    }
    return &children[first].task;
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

void draw_model(NJS_MODEL *model)
{
    int part, i;

    drawn[draws % 3] = model;
    drawn_at[draws % 3] = placed(0.0F, 0.0F, 0.0F);
    drawn_side[draws % 3] = placed(1.0F, 0.0F, 0.0F);
    draws++;
    unlit = 0;
    for (part = 0; part < 3; part++) {
        for (i = 0; i < 4; i++) {
            if (mats[part][i].attrflags & NJD_FLAG_IGNORE_LIGHT) {
                unlit |= 1 << ((part * 4) + i);
            }
        }
    }
}

/* a door at 100, 200, 300, not yet stepped, and player 0 far off */
static void place(void (*step)(struct task *task))
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(mats, 0, sizeof mats);
    for (i = 0; i < 3; i++) {
        models[i].mats = mats[i];
    }
    double_door_object[0].model = &models[0];
    double_door_object[0].child = &leaves[0];
    double_door_object[0].pos[1] = 1.0F;
    leaves[0].model = &models[1];
    leaves[0].sibling = &leaves[1];
    leaves[0].pos[0] = 40.0F;
    leaves[1].model = &models[2];
    leaves[1].pos[0] = -40.0F;
    player_work[0] = &hero;
    editing = leaving = FALSE;
    memset(switch_on, 0, sizeof switch_on);
    edit_mode = 0;
    frame_step = 0;
    trees = draws = act = unlit = 0;
    task_create(TASK_WORK, 2, step);
    IT->pos.x = 100.0F;
    IT->pos.y = 200.0F;
    IT->pos.z = 300.0F;
}

static void stand(Float x, Float z)
{
    hero.pos.x = 100.0F + x;
    hero.pos.y = 200.0F;
    hero.pos.z = 300.0F + z;
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the two doors with panels, and what differs between them */
static const struct {
    void (*step)(struct task *task);
    const NJS_OBJECT *object;
    int panels;
    Float near, side, reach, top;
    Float way_x, way_z; /* the way to the side that opens it */
} doors[2] = {
    {door_step, door_panel_object, 7, 25.0F, 90.0F, 39.0F, 39.0F, 1.0F, 0.0F},
    {door_b_step, door_b_panel_object, 2, 60.0F, 180.0F, 40.0F, 40.0F, 0.0F,
     1.0F}};

static void begin(int door)
{
    place(doors[door].step);
    run(1);
}

/* ---- the rising doors ---------------------------------------------------- */

TEST(a_door_starts_with_its_panels)
{
    int door, i;

    for (door = 0; door < 2; door++) {
        begin(door);
        CHECK_FLOAT(asked_range, 372100.0F);
        CHECK_INT(IT->mode, DOOR_WAIT);
        CHECK_INT(made, 1 + doors[door].panels);
        CHECK_FLOAT(IT->scl.x, doors[door].near);
        CHECK_FLOAT(IT->scl.y, 0.0F);
        CHECK_FLOAT(IT->scl.z, doors[door].side);
        CHECK_FLOAT(children[0].collision.radius, doors[door].reach);
        CHECK_INT(children[0].collision.count, 1);
        run(1);
        CHECK_INT(trees, 0);
        run(1);
        CHECK_INT(trees, doors[door].panels);
        CHECK_PTR(last_tree, doors[door].object);
        CHECK_INT(registered, 0);
        for (i = 1; i < made; i++) {
            CHECK_FLOAT(CHILD(i)->scl.x, 0.0F);
        }
        TASK->destructor(TASK);
        children[1].task.destructor(&children[1].task);
        CHECK_INT(killed, 2);
    }
}

TEST(a_door_leaves)
{
    int door;

    for (door = 0; door < 2; door++) {
        place(doors[door].step);
        leaving = TRUE;
        run(1);
        CHECK_INT(IT->mode, DOOR_INIT);
    }
    place(double_door_step);
    leaving = TRUE;
    run(1);
    CHECK_FLOAT(asked_range, 1020100.0F);
    CHECK_INT(IT->mode, DOUBLE_DOOR_INIT);
}

TEST(the_editor_shows_a_panel)
{
    int door;

    for (door = 0; door < 2; door++) {
        begin(door);
        editing = TRUE;
        IT->ang.y = 0x4000;
        IT->scl.x = 1.0F;
        IT->scl.y = 2.0F;
        IT->scl.z = 3.0F;
        run(1);
        CHECK_INT(trees, 1);
        CHECK_PTR(last_tree, doors[door].object);
        CHECK_AT(tree_at, 101.0F, 202.0F, 303.0F);
        CHECK_AT(tree_side, 101.0F, 202.0F, 302.0F);
        edit_mode = 1; /* and each panel, though it hasn't started */
        STEP_CHILD(1);
        CHECK_INT(trees, 2);
        CHECK_INT(CHILD(1)->mode, PANEL_INIT);
        frame_step = 1;
        run(1);
        CHECK_INT(trees, 2);
    }
}

TEST(player_0_opens_a_door_by_coming_near)
{
    int door, i;

    for (door = 0; door < 2; door++) {
        for (i = -1; i <= 1; i += 2) { /* from either side */
            Float near = (doors[door].near - 1.0F) * (Float)i;

            begin(door);
            stand(doors[door].way_x * near, doors[door].way_z * near);
            run(1);
            CHECK_INT(IT->mode, DOOR_OPEN);
            CHECK_FLOAT(IT->scl.y, 0.0F);
            run(5);
            CHECK_FLOAT(IT->scl.y, 5.0F);
            CHECK_FLOAT(CHILD(1)->scl.y, 5.0F);
            CHECK_FLOAT(tree_at.y, 205.0F);
            run(100);
            CHECK_FLOAT(IT->scl.y, doors[door].top);
            CHECK_INT(registered, 0);
        }
    }
}

TEST(a_door_waits_on_its_way_in_and_shuts_on_the_other)
{
    int door;

    for (door = 0; door < 2; door++) {
        Float x = doors[door].way_x, z = doors[door].way_z;

        begin(door);
        stand(x * 99.0F, z * 99.0F);
        run(1);
        CHECK_INT(IT->mode, DOOR_WAIT);
        stand((x * 50.0F) + (z * 49.0F), (z * 50.0F) + (x * 49.0F));
        run(1);
        CHECK_INT(IT->mode, DOOR_WAIT);
        stand(x * -100.0F, z * -100.0F); /* too far to matter */
        run(1);
        CHECK_INT(IT->mode, DOOR_WAIT);
        stand(x * -99.0F, z * -99.0F);
        run(1);
        CHECK_INT(IT->mode, DOOR_SHUT);
        CHECK_INT(registered, 0);
        stand(0.0F, 0.0F);
        run(1);
        CHECK_INT(IT->mode, DOOR_SHUT); /* for good */
        CHECK_INT(registered, 1);
    }
}

TEST(a_doors_way_in_turns_with_it)
{
    int door;

    for (door = 0; door < 2; door++) {
        Float x = doors[door].way_x, z = doors[door].way_z;

        begin(door);
        IT->ang.y = 0x4000; /* x goes to -z, and z to x */
        stand(z * 80.0F, x * -80.0F);
        run(1);
        CHECK_INT(IT->mode, DOOR_WAIT);
        stand(z * -80.0F, x * 80.0F);
        run(1);
        CHECK_INT(IT->mode, DOOR_SHUT);
    }
}

TEST(an_open_door_lowers_once_player_0_goes)
{
    int door;

    for (door = 0; door < 2; door++) {
        Float x = doors[door].way_x, z = doors[door].way_z;

        begin(door);
        stand(0.0F, 0.0F);
        run(11);
        CHECK_FLOAT(IT->scl.y, 10.0F);
        stand(x * 80.0F, z * 80.0F);
        run(1);
        CHECK_INT(IT->mode, DOOR_WAIT);
        CHECK_FLOAT(IT->scl.y, 11.0F);
        run(11);
        CHECK_FLOAT(IT->scl.y, 0.0F);
        run(1);
        CHECK_FLOAT(IT->scl.y, 0.0F);
        stand(0.0F, 0.0F);
        run(11);
        stand(x * -80.0F, z * -80.0F); /* through it */
        run(1);
        CHECK_INT(IT->mode, DOOR_SHUT);
        run(3);
        CHECK_FLOAT(IT->scl.y, 8.0F);
        CHECK_FLOAT(CHILD(1)->scl.y, 8.0F);
        CHECK_INT(registered, 3); /* solid before it's down */
        run(20);
        CHECK_FLOAT(IT->scl.y, 0.0F);
        begin(door);
        stand(0.0F, 0.0F);
        run(3);
        stand(500.0F, 0.0F); /* a jump far off leaves it open */
        run(3);
        CHECK_INT(IT->mode, DOOR_OPEN);
    }
}

/* ---- the double door ----------------------------------------------------- */

/* the shapes of an open or a shut double door */
static void check_shapes(Bool open)
{
    int i;

    for (i = 0; i < 4; i++) {
        CHECK_INT(!(IT_SHAPE(i)->flags & SHAPE_OFF), i ? open : !open);
    }
}

static void begin_double(Float key)
{
    place(double_door_step);
    IT->scl.x = key;
    run(1);
}

TEST(a_double_door_takes_its_key_from_its_scale)
{
    begin_double(1.0F);
    CHECK_INT(IT->mode, DOUBLE_DOOR_SHUT);
    CHECK_INT(IT->submode, KEY_SWITCHES);
    CHECK_FLOAT(children[0].collision.radius, 80.0F);
    CHECK_INT(children[0].collision.count, 4);
    check_shapes(FALSE);
    CHECK_INT(draws, 0);
    begin_double(0.0F);
    CHECK_INT(IT->mode, DOUBLE_DOOR_SHUT);
    CHECK_INT(IT->submode, KEY_NEAR);
    begin_double(-1.0F);
    CHECK_INT(IT->mode, DOUBLE_DOOR_LOCKED);
    switch_on[0] = switch_on[1] = switch_on[2] = TRUE;
    stand(0.0F, 0.0F);
    VARS(IT)->hinge = 0x180;
    run(1);
    CHECK_INT(IT->mode, DOUBLE_DOOR_LOCKED);
    CHECK_INT(VARS(IT)->hinge, 0x80);
    CHECK_INT(registered, 1);
    CHECK_INT(draws, 3);
    begin_double(0.0F);
    IT->submode = 2; /* another key locks it */
    run(1);
    CHECK_INT(IT->mode, DOUBLE_DOOR_LOCKED);
}

TEST(three_switches_open_a_double_door_for_good)
{
    int on;

    for (on = 0; on < 8; on++) {
        begin_double(1.0F);
        stand(0.0F, 0.0F);
        switch_on[0] = on & 1;
        switch_on[1] = !!(on & 2);
        switch_on[2] = !!(on & 4);
        run(1);
        CHECK_INT(IT->mode, on == 7 ? DOUBLE_DOOR_OPEN : DOUBLE_DOOR_SHUT);
        check_shapes(on == 7);
        CHECK_INT(VARS(IT)->hinge, 0);
    }
    stand(500.0F, 0.0F);
    switch_on[0] = FALSE;
    run(63);
    CHECK_INT(VARS(IT)->hinge, 0xc100);
    run(1);
    CHECK_INT(VARS(IT)->hinge, 0xc000);
    run(1);
    CHECK_INT(VARS(IT)->hinge, 0xc000);
    CHECK_INT(IT->mode, DOUBLE_DOOR_OPEN);
    CHECK_INT(registered, 66);
}

TEST(player_0_holds_a_double_door_open)
{
    begin_double(0.0F);
    stand(0.0F, 50.0F);
    run(1);
    CHECK_INT(IT->mode, DOUBLE_DOOR_SHUT);
    stand(0.0F, 49.0F);
    run(1);
    CHECK_INT(IT->mode, DOUBLE_DOOR_OPEN);
    check_shapes(TRUE);
    stand(0.0F, 50.0F);
    run(4);
    CHECK_INT(IT->mode, DOUBLE_DOOR_OPEN);
    CHECK_INT(VARS(IT)->hinge, 0xfc00);
    stand(0.0F, 51.0F);
    run(1);
    CHECK_INT(IT->mode, DOUBLE_DOOR_SHUT);
    check_shapes(FALSE);
    CHECK_INT(VARS(IT)->hinge, 0xfb00);
    run(5);
    CHECK_INT(VARS(IT)->hinge, 0);
}

TEST(a_double_door_draws_its_arch_and_its_leaves)
{
    place(double_door_step);
    edit_mode = 1;
    IT->ang.y = 0x4000;
    VARS(IT)->hinge = 0xc000;
    run(1);
    CHECK_INT(draws, 3);
    CHECK_INT(IT->mode, DOUBLE_DOOR_INIT);
    CHECK_PTR(drawn[0], &models[0]);
    CHECK_PTR(drawn[1], &models[1]);
    CHECK_PTR(drawn[2], &models[2]);
    CHECK_AT(drawn_at[0], 100.0F, 201.0F, 300.0F);
    CHECK_AT(drawn_side[0], 100.0F, 201.0F, 299.0F);
    CHECK_AT(drawn_at[1], 100.0F, 201.0F, 260.0F);
    CHECK_AT(drawn_side[1], 99.0F, 201.0F, 260.0F);
    CHECK_AT(drawn_at[2], 100.0F, 201.0F, 340.0F);
    CHECK_AT(drawn_side[2], 101.0F, 201.0F, 340.0F);
    CHECK_INT(unlit, 0);
    frame_step = 1;
    run(1);
    CHECK_INT(draws, 3);
}

TEST(the_mirrors_act_draws_a_double_door_unlit)
{
    int part, i;

    begin_double(-1.0F);
    act = MIRRORS_ACT;
    run(1);
    CHECK_INT(draws, 3);
    CHECK_INT(unlit, 0x1 | 0x70 | 0x700);
    for (part = 0; part < 3; part++) { /* and leaves them as they were */
        for (i = 0; i < 4; i++) {
            CHECK_INT((int)mats[part][i].attrflags, 0);
        }
    }
}
