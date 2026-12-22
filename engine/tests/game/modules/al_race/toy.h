/* the bugle, the watering can and the scoop, three toys that work alike. a
 * test defines TOY_INIT, TOY_TELL, TOY_STEP, TOY_DESTROY, TOY_USE, TOY_DONE
 * and TOY_KIND, and includes this after the toy's file */
#include "things.h"

#define CHAO (&players[0].task)

static Bool dealing;
static void (*deal_set)(struct task *task, int lane);

Bool deal_add(struct task *task, void (*set)(struct task *task, int lane),
              Sint8 kind)
{
    CHECK_PTR(task, SELF);
    CHECK_INT(kind, TOY_KIND);
    deal_set = set;
    return dealing;
}

static void begin(void)
{
    world_begin();
    TOY_INIT(SELF);
    CHECK_INT(ITEM(SELF)->mode, ITEM_WAIT);
    CHECK_INT(ITEM(SELF)->kind, TOY_KIND);
    CHECK_INT(ITEM(SELF)->racer, -1);
}

/* dealt to lane 4 and taken by its Chao */
static void take(void)
{
    begin();
    dealing = TRUE;
    TOY_STEP(SELF);
    deal_set(SELF, 4);
    hitter = CHAO;
    hitter_lane = 4;
    TOY_STEP(SELF);
    CHECK_LOG("ask %d %d;", ITEM_TAKE, TOY_KIND);
    CHECK_INT(ITEM(SELF)->mode, ITEM_HELD);
}

TEST(a_toy_waits_for_the_deal)
{
    begin();
    hitter = CHAO;
    hitter_lane = 4;
    TOY_STEP(SELF);
    CHECK_INT(ITEM(SELF)->mode, ITEM_WAIT);
    dealing = TRUE;
    TOY_STEP(SELF);
    CHECK_INT(ITEM(SELF)->mode, ITEM_LYING);
    TOY_STEP(SELF); /* dealt to no lane yet */
    CHECK_INT(ITEM(SELF)->mode, ITEM_LYING);
    deal_set(SELF, 3);
    TOY_STEP(SELF);
    CHECK_INT(ITEM(SELF)->mode, ITEM_LYING);
    deal_set(SELF, 4);
    hears = 0;
    TOY_STEP(SELF);
    CHECK_INT(ITEM(SELF)->mode, ITEM_LYING);
    CHECK_PTR(ITEM(SELF)->owner, NULL);
    hears = 1;
    TOY_STEP(SELF);
    CHECK_PTR(ITEM(SELF)->owner, CHAO);
}

TEST(a_toy_in_use_turns)
{
    take();
    WORK->ang.y = 0;
    TOY_STEP(SELF);
    CHECK_INT(WORK->ang.y, 0);
    CHECK_INT(TOY_TELL(SELF, SELF, TOY_USE), 0);
    CHECK_INT(TOY_TELL(SELF, CHAO, TOY_USE), 1);
    CHECK_INT(TOY_TELL(SELF, CHAO, TOY_USE), 0);
    TOY_STEP(SELF);
    TOY_STEP(SELF);
    CHECK_INT(WORK->ang.y, 2 * 1820);
    CHECK_INT(TOY_TELL(SELF, CHAO, TOY_DONE), 1);
    CHECK_INT(ITEM(SELF)->mode, ITEM_USED);
    TOY_STEP(SELF);
    CHECK_INT(WORK->ang.y, 2 * 1820);
    CHECK_INT(TOY_TELL(SELF, CHAO, ITEM_LET_GO), 0);
}

/* the racer says only that it is done, never that it begins, so a toy it has
 * played stays held, and its end still speaks to the Chao */
TEST(done_without_a_start_is_not_heard)
{
    take();
    CHECK_INT(TOY_TELL(SELF, CHAO, TOY_DONE), 0);
    CHECK_INT(ITEM(SELF)->mode, ITEM_HELD);
    TOY_DESTROY(SELF);
    CHECK_LOG("ask 0 %d;", TOY_KIND);
}

TEST(a_toy_let_go_is_nobody_s)
{
    take();
    CHECK_INT(TOY_TELL(SELF, CHAO, ITEM_LET_GO), 1);
    CHECK_PTR(ITEM(SELF)->owner, NULL);
    TOY_DESTROY(SELF);
    CHECK_LOG("%s", "");
    TOY_STEP(SELF); /* and none can take it again */
    CHECK_INT(ITEM(SELF)->mode, ITEM_HELD);
}

TEST(a_toy_is_drawn_near_the_camera)
{
    begin();
    TOY_STEP(SELF);
    CHECK_INT(draws, 1);
    CHECK_VEC(drawn[0].at, 10.0F, 20.0F, 30.0F, 0.0F);
    far_away = TRUE;
    TOY_STEP(SELF);
    CHECK_INT(draws, 1);
    far_away = FALSE;
    frame_step = 1;
    TOY_STEP(SELF);
    CHECK_INT(draws, 1);
    CHECK_POPPED();
}

TEST(the_editor_holds_a_toy_out_of_the_deal)
{
    begin();
    dealing = TRUE;
    editing = TRUE;
    TOY_STEP(SELF);
    CHECK_INT(ITEM(SELF)->mode, ITEM_WAIT);
}
