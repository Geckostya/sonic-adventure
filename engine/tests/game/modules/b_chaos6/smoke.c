/* modules/b_chaos6/smoke.c: a puff every seventh step */
#include "check.h"

#include "b_chaos6/smoke.c"

#include "modules/b_chaos0/children.h"

static Bool editing;
static int puffs, labels;

Bool placement_editing(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    return editing;
}

void njPrintC(Int loc, const char *s)
{
    CHECK_INT((int)loc,
              (int)EDITOR_LABEL(labels ? EDITOR_ROW_SCL_Y : EDITOR_ROW_SCL_X));
    CHECK_STR(s, labels ? "<- COLOR(0.0 - 1.0)" : "<- SIZE");
    labels++;
}

void dust_create_from(struct dust_params *params)
{
    CHECK_FLOAT(params->scale, 1.5F);
    CHECK_FLOAT(params->growth, 0.04F);
    CHECK_FLOAT(params->color.a, 1.0F);
    CHECK_FLOAT(params->color.r, 0.25F);
    CHECK_FLOAT(params->color.g, 0.25F);
    CHECK_FLOAT(params->color.b, 0.25F);
    CHECK_FLOAT(params->pos.x, 1.0F);
    CHECK_FLOAT(params->pos.y, 2.0F);
    CHECK_FLOAT(params->pos.z, 3.0F);
    puffs++;
}

static void begin(void)
{
    children_begin();
    puffs = labels = 0;
    editing = FALSE;
    task_create(TASK_WORK, 1, chaos6_smoke_step);
    CHILD(0)->pos.x = 1.0F;
    CHILD(0)->pos.y = 2.0F;
    CHILD(0)->pos.z = 3.0F;
    CHILD(0)->scl.x = 1.5F;
    CHILD(0)->scl.y = 0.25F;
}

TEST(it_puffs_every_seventh_step)
{
    int i;

    begin();
    for (i = 1; i <= 28; i++) {
        STEP_CHILD(0);
        CHECK_INT(puffs, i / 7);
    }
    CHECK_INT(labels, 0);
}

TEST(the_editor_names_its_fields)
{
    begin();
    editing = TRUE;
    STEP_CHILD(0);
    CHECK_INT(labels, 2);
}
