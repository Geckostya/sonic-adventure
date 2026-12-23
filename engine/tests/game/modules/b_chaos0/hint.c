/* modules/b_chaos0/hint.c: when Tikal's two hints show */
#include "check.h"

#include "b_chaos0/hint.c"

#include "modules/b_chaos0/children.h"

static struct chaos chaos;
static int retries, homing, core;

int stage_get_retries(void)
{
    return retries;
}

struct task *tikal_hint_create(struct script_page *pages, Sint32 voice)
{
    if (voice == 181) {
        CHECK_PTR(pages, chaos0_homing_pages);
        homing++;
    } else {
        CHECK_INT(voice, 182);
        CHECK_PTR(pages, chaos0_core_pages);
        core++;
    }
    return NULL;
}

static void begin(int lost, Float health)
{
    children_begin();
    memset(chaos0_hint_shown, 0, sizeof chaos0_hint_shown);
    retries = lost;
    chaos.health = health;
    chaos_record = &chaos;
    homing = core = 0;
    task_create(TASK_WORK, 1, chaos0_hint_step);
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

TEST(a_lost_life_shows_the_first_once)
{
    begin(1, 2.0F);
    step(1);
    CHECK_INT(homing, 1);
    step(5000);
    CHECK_INT(homing, 1);
    CHECK_INT(core, 0);
    begin(0, 2.0F);
    step(5000);
    CHECK_INT(homing, 0);
}

TEST(a_long_fight_shows_the_second)
{
    begin(0, 3.0F);
    step(3600);
    CHECK_INT(core, 0);
    step(1);
    CHECK_INT(core, 1);
    step(2000);
    CHECK_INT(core, 1);
    CHECK_INT(homing, 0);
    begin(0, 2.9F);
    step(5000);
    CHECK_INT(core, 0);
}

TEST(hints_keep_600_steps_apart)
{
    begin(0, 3.0F);
    step(3590);
    retries = 1;
    step(1);
    CHECK_INT(homing, 1);
    step(600);
    CHECK_INT(core, 0);
    step(1);
    CHECK_INT(core, 1);
    /* once the second is due, the first can't show */
    begin(0, 3.0F);
    step(3601);
    CHECK_INT(core, 1);
    retries = 1;
    step(2000);
    CHECK_INT(homing, 0);
}
