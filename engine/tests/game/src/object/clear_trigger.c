/* src/object/clear_trigger.c: the trigger that clears a stage */
#include "check.h"

#include "object/clear_trigger.c"

#include "src/object/objects.h"

static int stage_act;
static int set_flag = -1;
static int in_range;
static Float asked_radius;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

Bool event_flag_check(int flag)
{
    return flag == set_flag;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    CHECK_PTR(pos, &WORK->pos);
    asked_radius = radius;
    return in_range;
}

void stage_clear(void)
{
    say("clear;");
}

void capsule_start(struct task *task)
{
}

static void started(int stage)
{
    world_begin();
    stage_act = STAGE_ACT(stage, 1);
    WORK->mode = CLEAR_INIT;
    VARS(WORK)->flag = 0;
    clear_trigger_step(SELF);
    CHECK_INT(WORK->mode, CLEAR_WAIT);
}

TEST(three_stages_have_a_flag)
{
    started(STAGE_MOUNTAIN);
    CHECK_INT(VARS(WORK)->flag, FLAG_SONIC_CLEAR_MOUNTAIN);
    started(STAGE_RUIN);
    CHECK_INT(VARS(WORK)->flag, FLAG_SONIC_CLEAR_RUIN);
    started(STAGE_FINAL);
    CHECK_INT(VARS(WORK)->flag, FLAG_SONIC_CLEAR_FINAL_EGG);
    started(STAGE_TWINKLE);
    CHECK_INT(VARS(WORK)->flag, 0);
}

TEST(player_0_clears_the_stage)
{
    started(STAGE_TWINKLE);
    WORK->scl.x = 0.5F;
    clear_trigger_step(SELF);
    CHECK_FLOAT(asked_radius, 21.0F);
    CHECK_LOG("");
    in_range = 2;
    clear_trigger_step(SELF);
    CHECK_LOG("");
    in_range = 1;
    clear_trigger_step(SELF);
    CHECK_LOG("clear;");
    CHECK_INT(WORK->mode, CLEAR_DONE);
    clear_trigger_step(SELF);
    CHECK_LOG("");
    CHECK_INT(WORK->mode, CLEAR_DONE);
}

TEST(once_sonic_has_cleared_it_a_capsule_stands_there)
{
    started(STAGE_RUIN);
    set_flag = FLAG_SONIC_CLEAR_RUIN;
    in_range = 1;
    clear_trigger_step(SELF);
    CHECK_LOG("");
    CHECK_INT(WORK->mode, CLEAR_CAPSULE);
    CHECK_INT(made, 1);
    clear_trigger_step(SELF);
    CHECK_INT(WORK->mode, CLEAR_PLACED);
    CHECK_INT(made, 2);
    CHECK(MADE(0)->task.step == capsule_start);
    CHECK_INT(MADE(0)->flags, TASK_WORK);
    CHECK_INT(MADE(0)->level, 2);
    CHECK_VEC(MADE(0)->body.work.pos, 10.0F, 20.0F, 30.0F, 0.0F);
    clear_trigger_step(SELF);
    CHECK_INT(made, 2);
}

/* a stage with no flag of its own asks for flag 0 */
TEST(event_flag_0_brings_the_capsule_to_any_other_stage)
{
    started(STAGE_TWINKLE);
    set_flag = 0;
    clear_trigger_step(SELF);
    CHECK_INT(WORK->mode, CLEAR_CAPSULE);
}

TEST(the_editor_labels_and_draws_it)
{
    started(STAGE_TWINKLE);
    editing = TRUE;
    in_range = 1;
    WORK->scl.x = 1.5F;
    clear_trigger_step(SELF);
    CHECK_LOG("print 19 <- SCALE;");
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &marker_object);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 1e-4F);
    CHECK_VEC(drawn[0].x, 2.5F, 0.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 2.5F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].z, 0.0F, 0.0F, 2.5F, 1e-4F);
    CHECK_POPPED();
    /* another object in the editor's hand */
    editing = FALSE;
    in_range = 0;
    edit_mode = 1;
    clear_trigger_step(SELF);
    CHECK_LOG("");
    CHECK_INT(draws, 2);
    edit_mode = 0;
    clear_trigger_step(SELF);
    CHECK_INT(draws, 2);
}

TEST(out_of_range_it_does_nothing)
{
    world_begin();
    leaves = TRUE;
    clear_trigger_step(SELF);
    CHECK_INT(WORK->mode, CLEAR_INIT);
}
