/* the arches', lights' and pole's cases, for Twinkle Park's and the cart
 * course's copies of the module. include it after the module, with
 * REDRAWN_AS_STEPPED defined as whether the second picture draws a prop as its
 * step left it. a copy without that draws the bare tree */

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"
#include "modules/b_chaos0/reckon.h"

#include "modules/b_chaos0/placed.h"

#define DRAWS 8
#define MESHSETS 9
#define UVS 64
#define DEGREES(x) ((int)((x) * ANGLE_PER_DEGREE))

static NJS_MATRIX stack[16];
static NJS_MODEL arch_model, pole_model, beam_model, frame_model, lamp_model;
static NJS_OBJECT beam;
static NJS_MESHSET meshsets[MESHSETS];
static NJS_COLOR uvs[MESHSETS][UVS];
static Bool editing, leaving;
static Uint16 stage_act;
static Float leave_range;
static int prints, trees, draws;
static const char *label_y;
static NJS_OBJECT *last_tree;
static NJS_POINT3 tree_at, tree_side;
static int drawn_v, drawn_after; /* the last scrolled uv's, and the next's */
static int watched_set, watched_uvs;
static struct drawn {
    NJS_MODEL *model;
    NJS_POINT3 at, side, up, ahead;
} drawn[DRAWS];

Bool placement_editing(struct task *task)
{
    CHECK(task != NULL);
    return editing;
}

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK(task != NULL);
    leave_range = range;
    return leaving;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

/* a child's place is its spec's, not turned or moved by the arch */
struct task *task_create_children(struct task_spec *specs, struct task *parent)
{
    for (; specs->step != NULL; specs++) {
        struct task *task = task_create(specs->create, 3, specs->step);

        task->parent = parent;
        task->work->flags = specs->flags;
        task->work->pos = specs->pos;
    }
    return NULL;
}

/* the tests step each child apart */
void task_step_children(struct task *task)
{
    CHECK(task != NULL);
}

void njPrintC(Int loc, const char *s)
{
    if (loc == EDITOR_LABEL(EDITOR_ROW_SCL_Y)) {
        label_y = s;
    }
    prints++;
}

static void watch(void)
{
    drawn_v = uvs[watched_set][watched_uvs - 1].tex.v;
    drawn_after = uvs[watched_set][watched_uvs].tex.v;
}

void draw_tree(NJS_OBJECT *object)
{
    last_tree = object;
    tree_at = placed(0.0F, 0.0F, 0.0F);
    tree_side = placed(1.0F, 0.0F, 0.0F);
    watch();
    trees++;
}

void draw_model(NJS_MODEL *model)
{
    CHECK(draws < DRAWS);
    drawn[draws].model = model;
    drawn[draws].at = placed(0.0F, 0.0F, 0.0F);
    drawn[draws].side = placed(1.0F, 0.0F, 0.0F);
    drawn[draws].up = placed(0.0F, 1.0F, 0.0F);
    drawn[draws].ahead = placed(0.0F, 0.0F, 1.0F);
    watch();
    draws++;
}

static void run(int i, int count)
{
    while (count-- > 0) {
        trees = draws = 0;
        STEP_CHILD(i);
    }
}

static void begin(void (*step)(struct task *task), Float x, Float y, Float z)
{
    int i;

    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(uvs, 0, sizeof uvs);
    for (i = 0; i < MESHSETS; i++) {
        meshsets[i].vertuv = uvs[i];
    }
    arch_model.meshsets = meshsets;
    pole_model.meshsets = meshsets;
    arch_1_object.model = arch_2_object.model = &arch_model;
    pole_object.model = &pole_model;
    pole_object.child = &beam;
    pole_object.pos[1] = 5.0F;
    beam.model = &beam_model;
    beam.pos[1] = 20.0F;
    spotlight_object[0].model = &frame_model;
    spotlight_object[0].child = &spotlight_object[1];
    spotlight_object[1].model = &lamp_model;
    spotlight_object[1].pos[1] = -2.0F;
    editing = leaving = FALSE;
    edit_mode = 0;
    frame_step = 0;
    frame_redrawing = 0;
    prints = trees = draws = 0;
    label_y = NULL;
    stage_act = STAGE_ACT(STAGE_TWINKLE, 0);
    watched_set = 0;
    watched_uvs = 1;
    task_create(TASK_WORK, 3, step);
    CHILD(0)->scl.x = x;
    CHILD(0)->scl.y = y;
    CHILD(0)->scl.z = z;
    CHILD(0)->pos.x = 100.0F;
    run(0, 1);
}

static void redraw(int i)
{
    trees = draws = 0;
    children[i].task.draw(&children[i].task);
}

/* ---- the arches ---------------------------------------------------------- */

static void check_scrolls(void (*step)(struct task *task), NJS_OBJECT *object,
                          int set, int count)
{
    begin(step, 100.9F, 0.0F, 0.0F);
    watched_set = set;
    watched_uvs = count;
    CHECK_INT(trees, 0);
    run(0, 1);
    CHECK_PTR(last_tree, object);
    CHECK_AT(tree_at, 100.0F, 0.0F, 0.0F);
    CHECK_INT(drawn_v, -100);
    CHECK_INT(drawn_after, 0);
    CHECK_INT(uvs[set][0].tex.v, 0); /* put back */
    CHECK_INT(uvs[set][count - 1].tex.v, 0);
    run(0, 1);
    CHECK_INT(drawn_v, -200);
    run(0, 1); /* 300 is past the texture */
    CHECK_INT(drawn_v, 0);
    run(0, 1);
    CHECK_INT(drawn_v, -100);
    frame_redrawing = 1; /* the second picture */
    redraw(0);
    CHECK_INT(drawn_v, REDRAWN_AS_STEPPED ? -100 : 0);
    CHECK_INT(uvs[set][0].tex.v, 0);
    frame_step = 1;
    run(0, 1);
    CHECK_INT(trees, 0);
}

TEST(an_archs_texture_scrolls)
{
    check_scrolls(arch_1_step, &arch_1_object, 3, 56);
    check_scrolls(arch_2_step, &arch_2_object, 8, 16);
}

TEST(a_scroll_wraps_at_256)
{
    begin(arch_1_step, 128.0F, 0.0F, 0.0F);
    watched_set = 3;
    run(0, 1);
    CHECK_INT(drawn_v, -128);
    run(0, 1);
    CHECK_INT(drawn_v, 0);
}

TEST(the_editor_scrolls_an_arch_too)
{
    begin(arch_1_step, 0.0F, 0.0F, 0.0F);
    edit_mode = 1;
    CHILD(0)->scl.x = 7.5F;
    watched_set = 3;
    run(0, 1);
    CHECK_INT(drawn_v, -7);
    CHECK_INT(prints, 0);
    editing = TRUE;
    run(0, 1);
    CHECK_INT(drawn_v, -14);
    CHECK_INT(prints, 1);
}

TEST(props_stand_only_in_the_park_and_the_course)
{
    static void (*const steps[])(struct task *task) = {
        arch_1_step, arch_2_step, light_1_step, light_2_step, pole_step};
    int i;

    for (i = 0; i < 5; i++) {
        begin(steps[i], 1.0F, 0.0F, 0.0F);
        CHECK_FLOAT(leave_range, i == 4 ? 12320100.0F : 9060100.0F);
        run(0, 1);
        CHECK(trees + draws > 0);
        stage_act = STAGE_ACT(STAGE_TWINKLE, 1);
        run(0, 1);
        CHECK_INT(trees + draws, 0);
        stage_act = STAGE_ACT(STAGE_CART, 2);
        run(0, 1);
        CHECK(trees + draws > 0);
        leaving = TRUE;
        run(0, 1);
        CHECK_INT(trees + draws, 0);
        children[0].task.destructor(&children[0].task);
        CHECK_INT(killed, 1);
    }
}

/* ---- the spotlights ------------------------------------------------------ */

TEST(scale_y_picks_the_spotlights)
{
    begin(arch_2_step, 0.0F, 0.0F, 30.0F);
    CHECK_INT(made, 1);
    begin(arch_2_step, 0.0F, 0.1F, 30.0F);
    CHECK_INT(made, 2);
    CHECK_AT(CHILD(1)->pos, 0.0F, 17.5F, 0.0F);
    begin(arch_2_step, 0.0F, 10.0F, 30.0F);
    CHECK_INT(made, 2);
    begin(arch_2_step, 0.0F, 10.1F, 30.0F);
    CHECK_INT(made, 3);
    CHECK_AT(CHILD(1)->pos, 18.0F, 17.5F, 0.0F);
    CHECK_AT(CHILD(2)->pos, -18.0F, 17.5F, 0.0F);
}

TEST(a_spotlight_rocks_either_way)
{
    int i, least = 0, most = 0;

    begin(arch_2_step, 0.0F, 1.0F, 1.0F); /* 182 units */
    run(1, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(VARS(CHILD(1))->limit, 182);
    run(1, 1);
    CHECK_INT(VARS(CHILD(1))->turn, 64);
    CHECK_INT(draws, 2);
    for (i = 0; i < 40; i++) {
        int turn;

        run(1, 1);
        turn = (Sint16)VARS(CHILD(1))->turn;
        least = turn < least ? turn : least;
        most = turn > most ? turn : most;
    }
    /* it turns back once within a step of its limit */
    CHECK_INT(most, 128);
    CHECK(least < -118);
    CHECK(least >= -182);
}

TEST(a_pair_rocks_the_mirror_way)
{
    int i;

    begin(arch_2_step, 0.0F, 11.0F, 45.0F);
    run(1, 1);
    run(2, 1);
    CHECK_INT(VARS(CHILD(2))->limit, 0x10000 - DEGREES(45));
    for (i = 0; i < 300; i++) {
        run(1, 1);
        run(2, 1);
        CHECK_INT((Sint16)(VARS(CHILD(1))->turn + VARS(CHILD(2))->turn), 0);
    }
}

TEST(a_lamp_turns_on_its_arch)
{
    begin(arch_2_step, 0.0F, 1.0F, 45.0F);
    run(1, 1);
    VARS(CHILD(1))->turn = 0x4000 - 64;
    VARS(CHILD(1))->limit = 0x7000;
    run(1, 1);
    CHECK_PTR(drawn[0].model, &frame_model);
    CHECK_AT(drawn[0].side, 1.0F, 17.5F, 0.0F);
    CHECK_PTR(drawn[1].model, &lamp_model);
    CHECK_AT(drawn[1].side, 0.0F, 16.5F, 0.0F); /* about z */
    CHILD(1)->flags = SPOTLIGHT_PLUS_X;
    VARS(CHILD(1))->turn = 0x4000 - 64;
    run(1, 1);
    CHECK_AT(drawn[1].side, 1.0F, 15.5F, 0.0F); /* about x */
    CHECK_AT(drawn[1].ahead, 0.0F, 14.5F, 0.0F);
    redraw(1);
    CHECK_PTR(last_tree, spotlight_object);
    CHECK_INT(draws, 0);
    frame_redrawing = 1;
    redraw(1);
    CHECK_INT(draws, REDRAWN_AS_STEPPED ? 2 : 0);
    CHECK_INT(trees, REDRAWN_AS_STEPPED ? 0 : 1);
}

TEST(the_editor_draws_the_spotlights_at_their_limit)
{
    begin(arch_2_step, 0.0F, 0.0F, 90.0F);
    edit_mode = 1;
    editing = TRUE;
    run(0, 1);
    CHECK_INT(draws, 0);
    CHECK_STR(label_y, "> W/O SUB ARCH");
    CHILD(0)->scl.y = 5.0F;
    run(0, 1);
    CHECK_INT(draws, 2);
    CHECK_AT(drawn[0].at, 100.0F, 17.5F, 0.0F);
    CHECK_AT(drawn[1].side, 100.0F, 16.5F, 0.0F);
    CHECK_STR(label_y, "> W/ 1 SUB ARCH");
    CHILD(0)->scl.y = 11.0F;
    run(0, 1);
    CHECK_INT(draws, 4);
    CHECK_AT(drawn[0].at, 118.0F, 17.5F, 0.0F);
    CHECK_AT(drawn[1].ahead, 118.0F, 16.5F, 0.0F);
    CHECK_AT(drawn[2].at, 82.0F, 17.5F, 0.0F);
    CHECK_AT(drawn[3].ahead, 82.0F, 14.5F, 0.0F);
    CHECK_STR(label_y, "> W/ 2 SUB ARCHES");
}

/* ---- the lights ---------------------------------------------------------- */

TEST(light_1_stands_still)
{
    begin(light_1_step, 3.0F, 90.0F, 0.0F);
    run(0, 3);
    CHECK_PTR(last_tree, light_1_object);
    CHECK_AT(tree_side, 101.0F, 0.0F, 0.0F);
    edit_mode = 1;
    run(0, 1);
    CHECK_INT(trees, 1);
}

TEST(light_2_turns)
{
    begin(light_2_step, 0.0F, 45.0F, 0.0F);
    run(0, 2);
    CHECK_PTR(last_tree, light_2_object);
    CHECK_INT(CHILD(0)->ang.y, 2 * DEGREES(45));
    CHECK_AT(tree_side, 100.0F, 0.0F, -1.0F);
    edit_mode = 1;
    run(0, 1);
    CHECK_INT(CHILD(0)->ang.y, 2 * DEGREES(45));
    editing = TRUE;
    CHILD(0)->scl.y = 90.0F;
    run(0, 1);
    CHECK_INT(CHILD(0)->ang.y, (2 * DEGREES(45)) + DEGREES(90));
    CHECK_INT(prints, 1);
}

/* ---- the pole ------------------------------------------------------------ */

TEST(the_poles_beam_swings)
{
    begin(pole_step, 100.0F, 1.0F, 0.0F); /* 182 units */
    run(0, 1);
    CHECK_INT(POLE_VARS(CHILD(0))->beam[BEAM_SWING], 100);
    run(0, 1);
    CHECK_INT(POLE_VARS(CHILD(0))->beam[BEAM_SWING], 182);
    run(0, 3);
    CHECK_INT(POLE_VARS(CHILD(0))->beam[BEAM_SWING], -118);
    run(0, 1);
    CHECK_INT(POLE_VARS(CHILD(0))->beam[BEAM_SWING], -182);
    run(0, 1);
    CHECK_INT(POLE_VARS(CHILD(0))->beam[BEAM_SWING], -82);
}

TEST(the_poles_texture_scrolls_the_other_way)
{
    begin(pole_step, 100.0F, 90.0F, 0.0F);
    watched_set = 1;
    watched_uvs = 12;
    POLE_VARS(CHILD(0))->beam[BEAM_SWING] = 0x4000 - 100;
    run(0, 1);
    CHECK_INT(draws, 2);
    CHECK_INT(drawn_v, 100);
    CHECK_INT(drawn_after, 0);
    CHECK_INT(uvs[1][11].tex.v, 0);
    CHECK_AT(drawn[0].at, 100.0F, 5.0F, 0.0F);
    CHECK_AT(drawn[1].at, 100.0F, 25.0F, 0.0F);
    CHECK_AT(drawn[1].ahead, 100.0F, 24.0F, 0.0F);
    frame_redrawing = 1;
    redraw(0);
    if (REDRAWN_AS_STEPPED) {
        CHECK_INT(draws, 2);
        CHECK_INT(drawn_v, 100);
        CHECK_AT(drawn[1].ahead, 100.0F, 24.0F, 0.0F);
    } else {
        CHECK_PTR(last_tree, &pole_object);
        CHECK_INT(drawn_v, 0);
    }
    CHECK_INT(uvs[1][11].tex.v, 0);
    frame_redrawing = 0;
    frame_step = 1; /* no draw, no scroll, but the beam goes on */
    run(0, 1);
    CHECK_INT(draws, 0);
    CHECK_INT(SCROLL(CHILD(0)), 100);
    frame_step = 0;
    run(0, 2);
    CHECK_INT(drawn_v, 0); /* 300 is past the texture */
}

TEST(the_editor_sets_the_beam)
{
    begin(pole_step, 0.0F, 0.0F, 0.0F);
    edit_mode = 1;
    CHILD(0)->scl.x = 9.5F;
    CHILD(0)->scl.y = 0x2000;
    run(0, 1);
    CHECK_INT(POLE_VARS(CHILD(0))->beam[BEAM_SWING], 0);
    editing = TRUE;
    run(0, 1);
    CHECK_INT(POLE_VARS(CHILD(0))->beam[BEAM_SWING], 0x2000);
    CHECK_INT(SCROLL_SPEED(CHILD(0)), 9);
    CHECK_INT(prints, 2);
}
