/* modules/al_race/ball.c: the balls the Chao push */
#include "check.h"

#include "al_race/ball.c"

#include "things.h"

#define CHAO (&players[0].task)

static void begin(void)
{
    world_begin();
    ball_create();
    CHECK_INT(added, RACE_LANES);
}

/* the ball of lane, pushed by its Chao */
static struct task *pushed(int lane)
{
    struct task *task = thing(lane);

    hitter = CHAO;
    hitter_lane = lane;
    ball_step(task);
    CHECK_INT(ball_tell(task, CHAO, BALL_PUSH), 1);
    return task;
}

TEST(each_lane_has_a_ball)
{
    NJS_POINT3 pos;
    int i;

    begin();
    for (i = 0; i < RACE_LANES; i++) {
        CHECK_INT(BALL(thing(i))->lane, i);
        CHECK_INT(BALL(thing(i))->mode, BALL_LYING);
        CHECK_PTR(BALL(thing(i))->owner, NULL);
        CHECK_INT(ball_get_place(&pos, i), 1);
    }
    CHECK_INT(ball_get_place(&pos, -1), 0);
    CHECK_INT(ball_get_place(&pos, RACE_LANES), 0);
    CHECK_INT(ball_get_place(NULL, 0), 0);
}

TEST(only_its_own_lane_s_chao_claims_it)
{
    struct task *task;

    begin();
    task = thing(2);
    ball_step(task);
    CHECK_INT(BALL(task)->mode, BALL_LYING);
    hitter = CHAO;
    hitter_lane = 3;
    ball_step(task);
    CHECK_INT(BALL(task)->mode, BALL_LYING);
    hitter_lane = 2;
    hears = 0;
    ball_step(task);
    CHECK_INT(BALL(task)->mode, BALL_LYING);
    world_log[0] = 0;
    hears = 1;
    ball_step(task);
    CHECK_LOG("ask %d 2;", ITEM_PUSH);
    CHECK_INT(BALL(task)->mode, BALL_CLAIMED);
    CHECK_PTR(BALL(task)->owner, CHAO);
}

TEST(a_ball_heeds_only_its_owner_and_in_turn)
{
    struct task *task;

    begin();
    task = thing(0);
    CHECK_INT(ball_tell(task, CHAO, BALL_PUSH), 0);
    hitter = CHAO;
    hitter_lane = 0;
    ball_step(task);
    CHECK_INT(ball_tell(task, SELF, BALL_PUSH), 0);
    CHECK_INT(ball_tell(task, CHAO, BALL_STOP), 0);
    CHECK_INT(ball_tell(task, CHAO, 99), 0);
    CHECK_INT(ball_tell(task, CHAO, BALL_PUSH), 1);
    CHECK_INT(ball_tell(task, CHAO, BALL_PUSH), 0);
    CHECK_INT(ball_tell(task, CHAO, BALL_STOP), 1);
    CHECK_INT(BALL(task)->mode, BALL_STOPPED);
    CHECK_INT(ball_tell(task, CHAO, ITEM_LET_GO), 0); /* no longer his */
}

TEST(a_pushed_ball_keeps_its_place_by_the_chao)
{
    struct task *task;

    begin();
    place(&PLAYER(0)->pos, 0.0F, 0.0F, 0.0F);
    place(&thing(1)->work->pos, 5.0F, 1.0F, 2.0F);
    task = pushed(1);
    place(&PLAYER(0)->pos, 100.0F, 10.0F, -20.0F);
    ball_step(task);
    CHECK_VEC(task->work->pos, 105.0F, 11.0F, -18.0F, 1e-4F);
    ball_tell(task, CHAO, BALL_STOP);
    place(&PLAYER(0)->pos, 0.0F, 0.0F, 0.0F);
    ball_step(task);
    CHECK_FLOAT(task->work->pos.x, 105.0F);
}

/* a known @bug: the ball's last x is taken from its angle as it stands */
TEST(a_ball_s_roll_takes_a_distance_for_an_angle)
{
    struct task *task;
    Angle once;

    begin();
    place(&PLAYER(0)->pos, 0.0F, 0.0F, 0.0F);
    place(&thing(0)->work->pos, 100.0F, 0.0F, 0.0F);
    task = pushed(0);
    ball_step(task);
    once = task->work->ang.z;
    CHECK_NEAR(once, -(100.0F * 65536.0F / (2.0F * 3.14159265F * 2.7F)) - 100,
               2);
}

/* let go in the middle of the push, it stops with the push still on */
TEST(a_ball_let_go_stays_put)
{
    struct task *task;

    begin();
    task = pushed(0);
    CHECK_INT(ball_tell(task, CHAO, ITEM_LET_GO), 1);
    PLAYER(0)->pos.x += 50.0F;
    task->work->pos.x = 7.0F;
    ball_step(task);
    CHECK_FLOAT(task->work->pos.x, 7.0F);
    CHECK_INT(BALL(task)->mode, BALL_PUSHED);
}

TEST(a_ball_s_end_lets_its_chao_go)
{
    struct task *task;

    begin();
    task = pushed(0);
    world_log[0] = 0;
    ball_destroy(task);
    CHECK_LOG("ask 0 2;");
    ball_destroy(thing(1));
    CHECK_LOG("%s", "");
}

TEST(a_ball_is_drawn_its_size)
{
    begin();
    place(&thing(0)->work->pos, 1.0F, 2.0F, 3.0F);
    ball_step(thing(0));
    CHECK_INT(draws, 1);
    CHECK_VEC(drawn[0].at, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_FLOAT(drawn[0].x.x, 2.7F);
    far_away = TRUE;
    ball_step(thing(0));
    CHECK_INT(draws, 1);
    CHECK_POPPED();
}
