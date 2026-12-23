/* modules/b_chaos6/defense.c: the flash as he guards */
#include "check.h"

#include <ninja.h>

#include "b_chaos6/defense.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct task_work body;
static NJS_MODEL model;
static NJS_MATERIAL material;
static Float alpha;
static NJS_POINT3 at, tip;
static int draws, saves;

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    saves--;
}

void draw_control_set(Uint32 control)
{
    CHECK_INT((int)control, (int)NJD_CONTROL_3D_CONSTANT_MATERIAL);
    CHECK_INT(saves, 1);
}

void draw_set_material(Float a, Float r, Float g, Float b)
{
    CHECK_FLOAT(r + g + b, 0.0F);
    alpha = a;
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK_PTR(object, &chaos6_defense_object);
    at = placed(0.0F, 0.0F, 0.0F);
    tip = placed(1.0F, 0.0F, 0.0F);
    draws++;
}

static void begin(Float x, Float z)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&body, 0, sizeof body);
    memset(&material, 0, sizeof material);
    model.mats = &material;
    chaos6_defense_object.model = &model;
    body.pos.x = 100.0F;
    body.pos.y = 50.0F;
    body.pos.z = 300.0F;
    boss_work = &body;
    draws = saves = 0;
    task_create(TASK_WORK, 1, chaos6_defense_step);
    CHILD(0)->pos.x = 100.0F + x;
    CHILD(0)->pos.y = 7.0F;
    CHILD(0)->pos.z = 300.0F + z;
    STEP_CHILD(0);
}

TEST(it_stands_beside_him_toward_where_it_was_made)
{
    begin(5.0F, 0.0F);
    CHECK_INT(draws, 0);
    CHECK((material.attrflags & NJD_FLAG_USE_ALPHA) != 0);
    STEP_CHILD(0);
    CHECK_AT(CHILD(0)->pos, 138.0F, 7.0F, 300.0F);
    CHECK_AT(at, 146.0F, 12.0F, 300.0F);
    CHECK_AT(tip, 144.5F, 12.0F, 300.0F);
    body.pos.x = 0.0F; /* it keeps by him */
    STEP_CHILD(0);
    CHECK_AT(CHILD(0)->pos, 38.0F, 7.0F, 300.0F);
    begin(0.0F, 9.0F);
    STEP_CHILD(0);
    CHECK_AT(CHILD(0)->pos, 100.0F, 7.0F, 338.0F);
    CHECK_AT(at, 100.0F, 12.0F, 346.0F);
}

TEST(it_fades_in_plays_once_and_fades_out)
{
    int i, count;

    begin(5.0F, 0.0F);
    for (count = 0; CHILD(0)->mode == DEFENSE_IN; count++) {
        STEP_CHILD(0);
        CHECK_NEAR(alpha, 0.05F * (Float)(count + 1), 1e-3F);
        CHECK_INT((int)material.attr_texId, 20);
    }
    CHECK_NEAR((Float)count, 20.0F, 1.0F);
    for (i = 0; i < 12; i++) {
        STEP_CHILD(0);
        CHECK_INT((int)material.attr_texId, 20 + i);
    }
    CHECK_INT(CHILD(0)->mode, DEFENSE_OUT);
    draws = 0;
    for (count = 0; killed == 0; count++) {
        STEP_CHILD(0);
    }
    CHECK_NEAR((Float)count, 20.0F, 1.0F);
    CHECK_INT(draws, count - 1);
    CHECK_INT((int)material.attr_texId, 31);
    CHECK_INT(saves, 0);
}
