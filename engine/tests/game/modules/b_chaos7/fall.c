/* modules/b_chaos7/fall.c: the waterfall's flow and its splashes */
#include "check.h"

#include <ninja.h>

#include "b_chaos7/fall.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static NJS_MODEL model;
/* the model's two mesh sets, each with a UV past its last: the flow walks
 * the first's FALL_UVS0 and the second's FALL_UVS1 */
static NJS_MESHSET meshes[2];
static NJS_COLOR uvs[FALL_UVS0 + 1], uvs1[FALL_UVS1 + 1];
static Bool leaves, editing;
static int draws, labels, splashes, first_v, last_v;
static NJS_POINT3 at, side, splash_at;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_PTR(task, &children[0].task);
    CHECK_FLOAT(range, 4010.0F * 4010.0F);
    return leaves;
}

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

void njPrintC(Int loc, const char *s)
{
    (void)loc;
    CHECK_INT(s[0], '>');
    labels++;
}

Bool texture_set_stage(void)
{
    return TRUE;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &fall_object);
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(1.0F, 1.0F, 0.0F);
    first_v = uvs[0].tex.v;
    last_v = uvs1[FALL_UVS1 - 1].tex.v;
    draws++;
}

void splash_create_from(struct dust_params *params)
{
    CHECK_FLOAT(params->scale, 3.0F);
    CHECK_FLOAT(params->speed.y, 1.0F);
    CHECK_FLOAT(params->speed.x, 0.0F);
    splash_at = params->pos;
    splashes++;
}

static void begin(void)
{
    children_begin();
    roll_all(0.0F);
    njInitMatrix(stack, 16, 0);
    memset(uvs, 0, sizeof uvs);
    memset(uvs1, 0, sizeof uvs1);
    uvs[0].tex.v = 1000;
    uvs1[FALL_UVS1 - 1].tex.v = 2000;
    meshes[0].vertuv = uvs;
    meshes[1].vertuv = uvs1;
    model.meshsets = meshes;
    fall_object.model = &model;
    leaves = editing = FALSE;
    edit_mode = 0;
    draws = labels = splashes = 0;
    task_create(TASK_WORK, 1, chaos7_fall_0_step);
    CHILD(0)->pos.x = 100.0F;
    CHILD(0)->pos.y = 50.0F;
    CHILD(0)->pos.z = 300.0F;
    CHILD(0)->ang.x = 100;
    CHILD(0)->ang.z = 3;
    CHILD(0)->scl.x = 10.0F;
    CHILD(0)->scl.y = 1.0F;
    CHILD(0)->scl.z = 2.0F;
}

TEST(it_flows_and_puts_its_uvs_back)
{
    static const int scrolls[] = {100, 200, 0, 100};
    int i;

    begin();
    STEP_CHILD(0);
    CHECK_INT(draws, 0);
    for (i = 0; i < 4; i++) {
        STEP_CHILD(0);
        CHECK_INT(first_v, 1000 - scrolls[i]);
        CHECK_INT(last_v, 2000 - scrolls[i]);
        CHECK_INT(uvs[0].tex.v, 1000);
        CHECK_INT(uvs1[FALL_UVS1 - 1].tex.v, 2000);
    }
    CHECK_INT(uvs[FALL_UVS0].tex.v, 0);
    CHECK_INT(uvs1[FALL_UVS1].tex.v, 0);
}

TEST(it_draws_scaled_and_set_back)
{
    begin();
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_AT(at, 100.0F, 50.0F, 270.0F);
    CHECK_AT(side, 103.0F, 52.0F, 270.0F);
    CHILD(0)->ang.y = 0x4000;
    children[0].task.draw(&children[0].task);
    CHECK_AT(at, 70.0F, 50.0F, 300.0F);
}

TEST(it_splashes_on_a_half_circle)
{
    int i;

    begin();
    STEP_CHILD(0);
    for (i = 1; i <= 15; i++) {
        STEP_CHILD(0);
        CHECK_INT(splashes, i / 5);
    }
    CHECK_AT(splash_at, 130.0F, 0.0F, 300.0F);
    roll_all(0.5F);
    fall_splash(&children[0].task);
    CHECK_AT(splash_at, 100.0F, 0.0F, 270.0F);
    CHILD(0)->ang.y = 0x4000;
    fall_splash(&children[0].task);
    CHECK_AT(splash_at, 70.0F, 0.0F, 300.0F);
}

TEST(the_editor_shows_it_at_once)
{
    begin();
    edit_mode = 1;
    STEP_CHILD(0);
    CHECK_INT(draws, 1);
    CHECK_INT(labels, 0);
    editing = TRUE;
    STEP_CHILD(0);
    CHECK_INT(labels, 6);
    STEP_CHILD(0);
    CHECK_INT(splashes, 0);
    STEP_CHILD(0);
    CHECK_INT(splashes, 1);
    CHECK_INT(CHILD(0)->mode, FALL_INIT);
}

TEST(it_leaves_far_off)
{
    begin();
    STEP_CHILD(0);
    leaves = TRUE;
    STEP_CHILD(0);
    CHECK_INT(draws, 0);
    leaves = FALSE;
    CHILD(0)->mode = FALL_IDLE;
    STEP_CHILD(0);
    CHECK_INT(draws, 0);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(killed, 1);
}
