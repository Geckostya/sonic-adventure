/* modules/b_chaos2/chaos2.c: Chaos 2's stage task, his sky's, and the wait
 * before the music */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_chaos2/chaos2.c"

#include "modules/b_chaos0/children.h"

static char order[128];
static int music, destroyed, freed, backs, fogs;

void chaos_start(void)
{
    strcat(order, "chaos ");
}

void chaos2_create(void)
{
    strcat(order, "boss ");
}

void chaos_effect_init(void)
{
    strcat(order, "effects ");
}

void stream_destroy(void)
{
    strcat(order, "silence ");
}

void stream_reset(void)
{
    strcat(order, "reset ");
}

void stream_request_and_save_music(int number)
{
    strcat(order, "music ");
    music = number;
}

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

void heap_free(void *mem)
{
    CHECK_PTR(mem, &children[0].task);
    freed++;
}

void njSetBackColor(Uint32 a, Uint32 b, Uint32 c)
{
    CHECK_INT((int)a, 0x1040);
    CHECK_INT((int)b, 0x401074);
    CHECK_INT((int)c, 0x807474);
    backs++;
}

void njFogDisable(void)
{
    fogs--;
}

void njFogEnable(void)
{
    fogs++;
}

static void begin(void (*step)(struct task *task))
{
    children_begin();
    order[0] = 0;
    destroyed = freed = backs = fogs = 0;
    task_create(TASK_WORK, 1, step);
}

TEST(the_stage_starts_the_fight_once)
{
    begin(chaos2_step);
    STEP_CHILD(0);
    CHECK_STR(order, "chaos boss effects ");
    CHECK_INT(made, 2);
    CHECK_PTR(children[1].task.step, chaos2_land_fade_step);
    CHECK_INT(CHILD(0)->mode, CHAOS2_FIGHT);
    STEP_CHILD(0);
    CHECK_INT(made, 2);
    CHILD(0)->mode = CHAOS2_END;
    order[0] = 0;
    STEP_CHILD(0);
    CHECK_STR(order, "silence ");
}

TEST(the_music_waits_out_its_steps)
{
    int i;

    begin(chaos2_music_wait_step);
    CHILD(0)->timer = 5;
    CHILD(0)->mode = 77;
    for (i = 0; i < 5; i++) {
        STEP_CHILD(0);
        CHECK_STR(order, "");
    }
    STEP_CHILD(0);
    CHECK_STR(order, "reset music ");
    CHECK_INT(music, 77);
    CHECK_INT(destroyed, 1);
}

TEST(the_sky_is_only_a_color)
{
    begin(chaos2_sky_step);
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_INT(backs, 1);
    CHECK_INT(fogs, 0);
    CHECK_INT(CHILD(0)->mode, SKY_RUN);
    CHILD(0)->mode = SKY_RESET;
    STEP_CHILD(0);
    CHECK_INT(CHILD(0)->mode, SKY_START);
    STEP_CHILD(0);
    CHECK_INT(backs, 2);
    CHECK_INT(freed, 0);
    CHILD(0)->mode = 9; /* a known bug frees the task itself */
    STEP_CHILD(0);
    CHECK_INT(freed, 1);
}
