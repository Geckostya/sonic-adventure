/* modules/al_race/coconut_palm.c: the palms the Chao sway */
#include "check.h"

#include "al_race/coconut_palm.c"

#include "things.h"

#define CHAO (&players[0].task)

static int actions;

void draw_action(NJS_ACTION *action, Float frame)
{
    actions++;
}

void njGetAction(NJS_ACTION *action, NJS_MOTION_DATA *data, Float frame)
{
    ((Float *)data->pos)[0] = 1.0F;
    ((Float *)data->pos)[1] = 2.0F;
    ((Float *)data->pos)[2] = 3.0F;
    ((Angle *)data->ang)[0] = 0x1234;
    ((Angle *)data->ang)[1] = 0x99;
}

static NJS_POINT3 fell;
static struct angles turned;

void palm_coconut_create(int lane, NJS_POINT3 *pos, struct angles *ang,
                         struct task *owner)
{
    say("drop %d %d;", lane, owner == CHAO);
    fell = *pos;
    turned = *ang;
}

static void begin(void)
{
    static NJS_MOTION sway;

    world_begin();
    sway.nbFrame = 30;
    dat_0cbd3758.motion = &sway;
    coconut_palm_create();
    CHECK_INT(added, RACE_LANES);
}

static struct task *claimed(int lane)
{
    struct task *task = thing(lane);

    hitter = CHAO;
    hitter_lane = lane;
    coconut_palm_step(task);
    CHECK_INT(COCONUT_PALM(task)->mode, PALM_CLAIMED);
    world_log[0] = 0;
    return task;
}

TEST(each_lane_has_a_palm)
{
    NJS_POINT3 pos;
    int i;

    begin();
    for (i = 0; i < RACE_LANES; i++) {
        CHECK_INT(COCONUT_PALM(thing(i))->lane, i);
        CHECK(COCONUT_PALM(thing(i))->timer >= 0 &&
              COCONUT_PALM(thing(i))->timer < 60);
    }
    CHECK_INT(coconut_palm_get_place(&pos, 7), 1);
    CHECK_INT(coconut_palm_get_place(&pos, 8), 0);
    CHECK_INT(coconut_palm_get_place(&pos, -1), 0);
    CHECK_INT(coconut_palm_get_place(NULL, 1), 0);
}

TEST(a_palm_waits_for_its_lane_s_chao)
{
    struct task *task;

    begin();
    task = thing(5);
    hitter = CHAO;
    hitter_lane = 4;
    coconut_palm_step(task);
    CHECK_INT(COCONUT_PALM(task)->mode, PALM_WAIT);
    hitter_lane = 5;
    hears = 0;
    coconut_palm_step(task);
    CHECK_INT(COCONUT_PALM(task)->mode, PALM_WAIT);
    hears = 1;
    claimed(5);
    CHECK_PTR(COCONUT_PALM(task)->owner, CHAO);
}

TEST(a_swayed_palm_drops_one_coconut)
{
    struct task *task;

    begin();
    task = claimed(2);
    COCONUT_PALM(task)->timer = 3;
    CHECK_INT(coconut_palm_tell(task, SELF, COCONUT_PALM_SWAY), 0);
    CHECK_INT(coconut_palm_tell(task, CHAO, COCONUT_PALM_SWAY), 1);
    CHECK_LOG("near %d;", SE_PALM);
    CHECK_INT(coconut_palm_tell(task, CHAO, COCONUT_PALM_SWAY), 0);
    coconut_palm_step(task);
    coconut_palm_step(task);
    coconut_palm_step(task);
    CHECK_LOG("%s", "");
    place(&task->work->pos, 10.0F, 20.0F, 30.0F);
    task->work->ang.y = 0x4000; /* the palm's own turn isn't counted */
    coconut_palm_step(task);
    CHECK_LOG("drop 2 1;");
    CHECK_VEC(fell, 11.0F, 22.0F, 33.0F, 0.0F);
    CHECK_INT(turned.x, 0x1234);
    CHECK_INT(turned.y, 0);
    actions = 0;
    coconut_palm_step(task);
    CHECK_LOG("%s", "");
    CHECK_INT(actions, 1); /* the palm without its coconut */
    CHECK_POPPED();
}

TEST(a_sway_sounds_each_time_round)
{
    struct task *task;
    int i;

    begin();
    task = claimed(0);
    COCONUT_PALM(task)->coconut = NULL;
    coconut_palm_tell(task, CHAO, COCONUT_PALM_SWAY);
    world_log[0] = 0;
    for (i = 0; i < 29; i++) {
        coconut_palm_step(task);
    }
    CHECK_LOG("%s", "");
    coconut_palm_step(task);
    CHECK_LOG("near %d;", SE_PALM);
    CHECK_FLOAT(COCONUT_PALM(task)->frame, 0.0F);
}

TEST(a_stopped_palm_finishes_its_sway)
{
    struct task *task;
    int i;

    begin();
    task = claimed(0);
    CHECK_INT(coconut_palm_tell(task, CHAO, COCONUT_PALM_STOP), 0);
    coconut_palm_tell(task, CHAO, COCONUT_PALM_SWAY);
    COCONUT_PALM(task)->timer = 59;
    for (i = 0; i < 10; i++) {
        coconut_palm_step(task);
    }
    CHECK_INT(coconut_palm_tell(task, CHAO, COCONUT_PALM_STOP), 1);
    CHECK_PTR(COCONUT_PALM(task)->owner, NULL);
    for (i = 0; i < 19; i++) {
        coconut_palm_step(task);
    }
    CHECK_INT(COCONUT_PALM(task)->mode, PALM_STOPPING);
    coconut_palm_step(task);
    CHECK_INT(COCONUT_PALM(task)->mode, PALM_STILL);
    CHECK_FLOAT(COCONUT_PALM(task)->frame, 0.0F);
    CHECK(COCONUT_PALM(task)->coconut != NULL); /* it kept its coconut */
}

TEST(a_palm_s_end_lets_its_chao_go)
{
    struct task *task;

    begin();
    task = claimed(0);
    coconut_palm_destroy(task);
    CHECK_LOG("ask 0 0;");
    coconut_palm_tell(task, CHAO, ITEM_LET_GO);
    coconut_palm_destroy(task);
    CHECK_LOG("%s", "");
}
