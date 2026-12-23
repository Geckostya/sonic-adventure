/* modules/b_chaos6/chaos6.c: the fight's start, and its music */
#include "check.h"

#include <string.h>

#include "b_chaos6/chaos6.c"

#include "modules/b_chaos0/children.h"

static char order[128];
static int music, destroyed, child_steps;

void chaos_start(void)
{
    strcat(order, "chaos ");
}

void chaos6_create(void)
{
    strcat(order, "boss ");
}

void chaos_effect_init(void)
{
    strcat(order, "effects ");
}

void chaos6_clouds_step(struct task *task)
{
    (void)task;
}

void stream_reset(void)
{
    strcat(order, "reset ");
}

void stream_request_and_save_music(int number)
{
    music = number;
    strcat(order, "music ");
}

void task_step_children(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    child_steps++;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

static void begin(void (*step)(struct task *task))
{
    children_begin();
    order[0] = 0;
    music = destroyed = child_steps = 0;
    task_create(TASK_WORK, 1, step);
}

TEST(the_first_step_starts_the_fight)
{
    begin(chaos6_step);
    STEP_CHILD(0);
    CHECK_STR(order, "chaos boss effects ");
    CHECK_INT(made, 2);
    CHECK(children[1].task.step == chaos6_clouds_step);
    CHECK_INT(child_steps, 0);
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_INT(child_steps, 2);
    CHECK_INT(made, 2);
    CHILD(0)->mode = 2;
    STEP_CHILD(0);
    CHECK_INT(child_steps, 2);
}

TEST(the_music_waits_its_timer_out)
{
    int i;

    begin(chaos6_music_wait_step);
    CHILD(0)->timer = 3;
    CHILD(0)->mode = 25;
    for (i = 0; i < 3; i++) {
        STEP_CHILD(0);
        CHECK_STR(order, "");
    }
    STEP_CHILD(0);
    CHECK_STR(order, "reset music ");
    CHECK_INT(music, 25);
    CHECK_INT(destroyed, 1);
}
