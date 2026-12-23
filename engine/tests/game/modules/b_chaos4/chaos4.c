/* modules/b_chaos4/chaos4.c: Chaos 4's stage task, his sky's, and the wait
 * before the music */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_chaos4/chaos4.c"

#include "modules/b_chaos0/children.h"

static char order[128];
static int music, destroyed, freed, backs, fogs;

Uint16 stage_get_stage_act(void)
{
    return 0;
}

void time_stop(void)
{
    strcat(order, "time ");
}

void effect_counts_clear(void)
{
    strcat(order, "counts ");
}

void chaos4_sprites_init(void)
{
    strcat(order, "sprites ");
}

void boss_name_create(const char *text, int x, int y, int delay)
{
    CHECK(text != NULL);
    CHECK_INT(x, -1);
    CHECK_INT(y, 240);
    CHECK_INT(delay, 120);
    strcat(order, "name ");
}

void chaos4_create(void)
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

void stream_request_music(int number)
{
    strcat(order, "music ");
    music = number;
}

void task_destroy(struct task *task)
{
    CHECK((struct child *)task >= children);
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

TEST(the_stage_starts_the_fight_a_step_late)
{
    begin(chaos4_step);
    STEP_CHILD(0);
    CHECK_STR(order, "");
    CHECK_INT(CHILD(0)->mode, CHAOS4_START);
    STEP_CHILD(0);
    CHECK_STR(order, "time counts boss effects sprites name ");
    CHECK_INT(made, 2);
    CHECK_INT(CHILD(0)->mode, CHAOS4_FIGHT);
    STEP_CHILD(0);
    CHECK_INT(made, 2);
    CHILD(0)->mode = CHAOS4_END;
    order[0] = 0;
    STEP_CHILD(0);
    CHECK_STR(order, "silence ");
}

TEST(the_music_waits_out_five_steps)
{
    int i;

    begin(chaos4_step);
    STEP_CHILD(0);
    STEP_CHILD(0);
    order[0] = 0;
    for (i = 0; i < 5; i++) {
        STEP_CHILD(1);
        CHECK_STR(order, "");
    }
    STEP_CHILD(1);
    CHECK_STR(order, "reset music ");
    CHECK_INT(music, MUSIC_CHAOS);
    CHECK_INT(destroyed, 1);
}

TEST(the_sky_is_only_a_color)
{
    begin(chaos4_sky_step);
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
