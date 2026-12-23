/* modules/b_e101/e101.c: the stage's task waits for the event, then starts
 * the fight and its music */
#include "check.h"

#include <ninja.h>

#include "b_e101/e101.c"

#include "modules/b_chaos0/children.h"

static int bosses, resets, music;
static Bool control;

Bool event_in_control(void)
{
    return control;
}

void e101_create(void)
{
    bosses++;
}

void stream_reset(void)
{
    CHECK_INT(music, 0);
    resets++;
}

void stream_request_music(int number)
{
    CHECK_INT(number, MUSIC_BOSSTRGT);
    music++;
}

TEST(the_fight_starts_after_the_event)
{
    struct task *task;
    int i;

    children_begin();
    task = task_create(TASK_WORK, 1, e101_step);
    control = TRUE;
    for (i = 0; i < 5; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(CHILD(0)->mode, E101_WAIT);
    CHECK(task->destructor != NULL);
    control = FALSE;
    STEP_CHILD(0);
    CHECK_INT(bosses, 0);
    for (i = 0; i < 5; i++) {
        STEP_CHILD(0);
        CHECK_INT(bosses, 1);
        CHECK_INT(resets, 1);
        CHECK_INT(music, 1);
        CHECK_INT(CHILD(0)->mode, E101_FIGHT);
    }
    task->destructor(task);
    e101_sky_step(task);
    CHECK_INT(CHILD(0)->mode, E101_FIGHT);
}

TEST(with_no_event_it_waits_a_step)
{
    children_begin();
    bosses = resets = music = 0;
    control = FALSE;
    task_create(TASK_WORK, 1, e101_step);
    STEP_CHILD(0);
    CHECK_INT(bosses, 0);
    STEP_CHILD(0);
    CHECK_INT(bosses, 1);
}
