/* src/enemy/zero_handle.c: the handle on the one Zero of a stage */
#include "check.h"

#include "enemy/zero_handle.c"

static struct task made_task;
static struct task_work made_work;
static struct task *made;
static struct zero_start *asked;
static int creates, kills, loads, act;
static Bool event;

struct task *zero_create(struct zero_start *start)
{
    asked = start;
    creates++;
    return made;
}

void task_kill(struct task *task)
{
    CHECK_PTR(task, &made_task);
    kills++;
}

Uint16 stage_get_stage_act(void)
{
    return act;
}

Bool event_in_control(void)
{
    return event;
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    CHECK_STR(name, "EGGROB");
    CHECK_PTR(texlist, &zero_texlist);
    loads++;
}

static void setup(void)
{
    act = STAGE_ACT(STAGE_TWINKLE, 1);
    event = FALSE;
    made = &made_task;
    made_task.work = &made_work;
    memset(&made_work, 0, sizeof made_work);
    creates = kills = 0;
    zero_init();
    loads = 0;
}

/* how many times a stage's start loads Zero's textures */
static int loads_in(int in, Bool controlled)
{
    act = in;
    event = controlled;
    loads = 0;
    zero_init();
    return loads;
}

TEST(which_stages_load_zero)
{
    setup();
    CHECK_INT(loads_in(STAGE_ACT(STAGE_TWINKLE, 1), FALSE), 1);
    CHECK_INT(loads_in(STAGE_ACT(STAGE_TWINKLE, 1), TRUE), 0);
    CHECK_INT(loads_in(STAGE_ACT(STAGE_FINAL, 0), TRUE), 1);
    CHECK_INT(loads_in(STAGE_ACT(STAGE_FINAL, 0), FALSE), 1);
    CHECK_INT(loads_in(STAGE_ACT(STAGE_FINAL, 1), TRUE), 0);
    CHECK_INT(loads_in(STAGE_ACT(STAGE_EGGMANROBO, 0), FALSE), 0);
    CHECK_INT(loads_in(STAGE_ACT(STAGE_EGGMANROBO, 1), FALSE), 0);
}

TEST(one_zero_at_a_time)
{
    struct zero_start start;
    NJS_POINT3 pos = {9.0F, 9.0F, 9.0F};

    setup();
    CHECK_INT(zero_exists(), FALSE);
    CHECK_INT(zero_kill(), FALSE);
    CHECK_INT(zero_leave(), FALSE);
    CHECK_INT(zero_get_pos(&pos), FALSE);
    CHECK_FLOAT(pos.x, 9.0F);
    made = NULL;
    CHECK_INT(zero_appear(&start), FALSE);
    CHECK_PTR(asked, &start);
    CHECK_INT(zero_exists(), FALSE);
    made = &made_task;
    CHECK_INT(zero_appear(&start), TRUE);
    CHECK_INT(zero_exists(), TRUE);
    CHECK_INT(creates, 2);
    CHECK_INT(zero_appear(&start), FALSE);
    CHECK_INT(creates, 2);
    CHECK_INT(zero_kill(), TRUE);
    CHECK_INT(kills, 1);
    CHECK_INT(zero_exists(), FALSE);
    CHECK_INT(zero_kill(), FALSE);
    CHECK_INT(kills, 1);
    /* a stage's start forgets it, without a kill */
    zero_appear(&start);
    zero_init();
    CHECK_INT(zero_exists(), FALSE);
    CHECK_INT(kills, 1);
}

TEST(zeros_place_and_leave)
{
    struct zero_start start;
    NJS_POINT3 pos;

    setup();
    zero_appear(&start);
    made_work.pos.x = 1.0F;
    made_work.pos.y = 2.0F;
    made_work.pos.z = 3.0F;
    CHECK_INT(zero_get_pos(NULL), FALSE);
    CHECK_INT(zero_get_pos(&pos), TRUE);
    CHECK_FLOAT(pos.x, 1.0F);
    CHECK_FLOAT(pos.y, 2.0F);
    CHECK_FLOAT(pos.z, 3.0F);
    made_work.tick = 4;
    CHECK_INT(zero_leave(), TRUE);
    CHECK_INT(made_work.tick, 4 | ZERO_LEAVING);
}
