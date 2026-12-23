/* modules/b_chaos7/tornado.c: a tornado's growth, path, sway and touch */
#include "check.h"

#include <ninja.h>

#include "b_chaos7/tornado.c"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

static NJS_MATRIX stack[16];
static struct collision_work touch;
static int destroyed, knocks, draws;
static NJS_POINT3 at, side;
static Float frame_drawn;

void task_destroy(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    destroyed++;
}

void chaos7_knock_player_back(void)
{
    knocks++;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_PTR(action, &tornado_action);
    at = placed(0.0F, 0.0F, 0.0F);
    side = placed(0.0F, 0.0F, 1.0F);
    frame_drawn = frame;
    draws++;
}

static void begin(int mode, Angle heading)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    frame_step = 0;
    destroyed = knocks = draws = 0;
    task_create(TASK_WORK, 1, chaos7_tornado_start);
    CHILD(0)->mode = (Sint8)mode;
    CHILD(0)->pos.x = 100.0F;
    CHILD(0)->pos.y = 20.0F;
    CHILD(0)->pos.z = 300.0F;
    CHILD(0)->ang.y = heading;
}

static void step(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

TEST(it_grows_twice_as_fast_as_it_was_to)
{
    begin(TORNADO_SWAYS + 1, 0);
    step(2);
    CHECK_NEAR(CHILD(0)->scl.x, 2.0F * 2.0F / 30.0F, 1e-4F);
    step(14);
    CHECK_INT(CHILD(0)->submode, TORNADO_GROWING);
    CHECK_NEAR(CHILD(0)->scl.x, 2.0F, 1e-4F);
    step(1);
    CHECK_INT(CHILD(0)->submode, TORNADO_STAYING);
}

TEST(it_stays_and_then_never_goes)
{
    begin(TORNADO_SWAYS + 1, 0);
    step(17 + 600);
    CHECK_INT(CHILD(0)->submode, TORNADO_STAYING);
    step(1);
    CHECK_INT(CHILD(0)->submode, TORNADO_SHRINKING);
    /* a known bug: what it loses, it gains back */
    step(300);
    CHECK_NEAR(CHILD(0)->scl.x, 2.0F, 1e-2F);
    CHECK_INT(destroyed, 0);
    CHILD(0)->scl.x = 0.05F;
    step(1);
    CHECK_INT(destroyed, 1);
}

TEST(it_moves_out_the_way_it_faces)
{
    begin(TORNADO_SWAYS + 1, 0);
    step(11);
    CHECK_AT(CHILD(0)->pos, 160.0F, 20.0F, 300.0F);
    CHECK_AT(at, 160.0F, 20.0F, 300.0F);
    CHECK_AT(side, 160.0F, 20.0F, 300.0F + CHILD(0)->scl.x);
    CHECK_FLOAT(frame_drawn, 10.0F);
    CHECK_INT(tornado_funnel_0_object.ang[1], -10 * 0x1000);
    CHECK_INT(tornado_funnel_1_object.ang[1], 10 * 0x800);
    CHECK_INT(tornado_funnel_2_object.ang[1], -10 * 0x1000);
    step(20);
    CHECK_FLOAT(frame_drawn, 0.0F);
    begin(TORNADO_SWAYS + 1, 0x4000);
    step(11);
    CHECK_AT(CHILD(0)->pos, 100.0F, 20.0F, 360.0F);
}

TEST(one_kind_sways_across_its_path)
{
    begin(TORNADO_SWAYS, 0);
    step(2);
    CHECK_AT(CHILD(0)->pos, 106.0F, 20.0F, 300.0F + (120.0F * njSin(910)));
    step(17);
    CHECK_AT(CHILD(0)->pos, 208.0F, 20.0F, 300.0F + (120.0F * njSin(16380)));
    step(36);
    CHECK_AT(CHILD(0)->pos, 424.0F, 20.0F, 300.0F + (120.0F * njSin(49140)));
    begin(TORNADO_SWAYS, 0x4000);
    step(2);
    CHECK_AT(CHILD(0)->pos, 100.0F - (120.0F * njSin(910)), 20.0F, 306.0F);
}

TEST(it_knocks_back_the_player_it_touches)
{
    begin(TORNADO_SWAYS, 0);
    step(1);
    children[0].collision.hit = &touch;
    touch.kind = COLLISION_PLAYER;
    step(1);
    CHECK_INT(knocks, 0);
    children[0].collision.flags = COLLISION_HIT;
    step(2);
    CHECK_INT(knocks, 2);
    touch.kind = COLLISION_ENEMY;
    step(1);
    CHECK_INT(knocks, 2);
    CHECK_INT(registered, 4);
}

TEST(it_draws_once_a_frame_and_needs_room)
{
    begin(TORNADO_SWAYS, 0);
    frame_step = 1;
    step(5);
    CHECK_INT(draws, 0);
    begin(TORNADO_SWAYS, 0);
    no_memory = TRUE;
    step(1);
    CHECK_INT(destroyed, 1);
    CHECK_PTR(CHILD(0)->collision, NULL);
}
