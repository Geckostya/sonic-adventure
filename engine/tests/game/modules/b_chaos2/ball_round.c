/* modules/b_chaos2/ball.c: his figure rounds into the ball and back */
#include "check.h"

#include <ninja.h>

void set_material(NJS_ARGB *mat);
#define njSetConstantMaterial set_material
#include "b_chaos2/ball.c"

#include "modules/b_chaos2/ball_world.h"

static NJS_POINT3 points[ROUND_POINTS];
static NJS_MODEL model;

static void step(int count)
{
    while (count-- > 0) {
        chaos2_round(&body, &chaos, &chaos);
    }
}

static void begin(int mode)
{
    int i;

    world_begin(mode);
    for (i = 0; i < ROUND_POINTS; i++) {
        points[i].x = 0.0F;
        points[i].y = 5.0F;
        points[i].z = 0.0F;
    }
    points[0].x = 10.0F;
    points[0].y = 0.0F;
    points[660].y = 0.0F;
    points[660].z = -30.0F;
    model.points = points;
    model.nbPoint = ROUND_POINTS;
    chaos2_round_object[0].model = &model;
    figure_kept = 0;
    round_blend = 0.0F;
    boss_return_mode = BOSS_BOUNCE;
    chaos.figures = FIGURE_BODY;
    chaos.motion.current = ACTION_WALK;
}

TEST(it_waits_until_he_stands)
{
    begin(BOSS_TO_BALL);
    step(3);
    CHECK_INT(chaos.motion.wanted, ACTION_STAND);
    CHECK_INT(body.submode, 1);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK_INT(emeralds, 0);
    CHECK_INT(trees, 3);
    chaos.motion.current = ACTION_STAND;
    step(1);
    CHECK_INT(body.submode, 2);
    CHECK_INT(chaos.figures, FIGURE_BALL);
    CHECK_INT(chaos.flags, CHAOS_NO_BEADS);
    CHECK_INT(brain_shown, 0);
    CHECK_INT(emeralds, 2);
    CHECK_INT(shapes_row, SHAPES_CORE);
    CHECK_FLOAT(boss_shapes[SHAPE_CORE].radius, 15.0F);
    CHECK_FLOAT(boss_shapes[SHAPE_CORE].center.y, 19.590952F);
    CHECK_INT(played[0x157], 1);
    CHECK_FLOAT(chaos.scale.y, 0.0F);
}

TEST(his_points_move_to_the_ball_in_90_steps)
{
    /* a point 5 out goes to half the ball's 17.59, and one 7.07 or more out
     * to all of it */
    begin(BOSS_TO_BALL);
    chaos.motion.current = ACTION_STAND;
    step(1);
    CHECK_AT(points[0], 20.0F - 17.591F, 0.0F, 0.0F); /* an odd first step */
    step(45);
    CHECK_AT(points[0], (10.0F + 17.591F) * 0.5F, 0.0F, 0.0F);
    CHECK_AT(points[1], 0.0F, (5.0F + 8.7955F) * 0.5F, 0.0F);
    CHECK_AT(points[660], 0.0F, 0.0F, -(30.0F + 17.591F) * 0.5F);
    CHECK_NEAR(chaos.scale.x, 0.5F, 1e-4F);
    CHECK_NEAR(boss_shapes[SHAPE_CORE].radius, 9.7955F, 1e-3F);
    step(44);
    CHECK_INT(boss_next_mode, -1);
    CHECK_INT(trees, 90);
    step(1);
    CHECK_INT(trees, 90); /* its last step draws nothing */
    CHECK_INT(body.submode, MODE_DONE);
    CHECK_AT(points[0], 17.591F, 0.0F, 0.0F);
    CHECK_AT(points[1], 0.0F, 8.7955F, 0.0F);
    CHECK_AT(points[660], 0.0F, 0.0F, -17.591F);
    CHECK_INT(boss_next_mode, BOSS_BOUNCE);
    CHECK_INT(boss_last_mode, BOSS_TO_BALL);
    CHECK_INT(chaos.figures, FIGURE_BALL);
    CHECK_INT(emeralds_home, 0);
}

TEST(the_ball_gives_his_figure_back)
{
    begin(BOSS_TO_BALL);
    chaos.motion.current = ACTION_STAND;
    step(91);
    boss_return_mode = BOSS_CHASE;
    body.mode = BOSS_FROM_BALL;
    body.submode = 0;
    step(46);
    /* found from the ball, the inner point goes from its surface */
    CHECK_AT(points[1], 0.0F, (5.0F + 17.591F) * 0.5F, 0.0F);
    CHECK_INT(emeralds, 2);
    CHECK_INT(chaos.figures, FIGURE_BALL);
    step(45);
    CHECK_INT(body.submode, MODE_DONE);
    CHECK_AT(points[0], 10.0F, 0.0F, 0.0F);
    CHECK_AT(points[1], 0.0F, 5.0F, 0.0F);
    CHECK_AT(points[660], 0.0F, 0.0F, -30.0F);
    CHECK_INT(chaos.figures, FIGURE_BODY);
    CHECK_INT(chaos.flags, 0);
    CHECK_INT(brain_shown, 1);
    CHECK_INT(emeralds_home, 1);
    CHECK_INT(boss_next_mode, BOSS_CHASE);
    CHECK_INT(played[0x157], 2);
}

TEST(it_asks_for_no_mode_he_is_in)
{
    begin(BOSS_TO_BALL);
    body.submode = MODE_DONE;
    boss_return_mode = BOSS_TO_BALL;
    step(1);
    CHECK_INT(boss_next_mode, -1);
    CHECK_INT(trees, 0);
}

TEST(it_rises_forward_and_fades_as_it_rounds)
{
    static const struct {
        Float blend, x, y, alpha;
    } cases[] = {{0.0F, 0.0F, 5.0F, 0.0F},
                 {0.5F, 3.0F, 12.2955F, 0.0F},
                 {0.7F, 4.2F, 15.2137F, 0.0F},
                 {0.85F, 5.1F, 17.4023F, -0.5F},
                 {1.0F, 6.0F, 19.591F, -1.0F}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(BOSS_TO_BALL);
        body.submode = 1; /* he doesn't stand yet, so nothing moves */
        round_blend = cases[i].blend;
        body.pos.x = 100.0F;
        body.ang.y = 0x8000;
        step(1);
        CHECK_PTR(tree, chaos2_round_object);
        CHECK_AT(tree_at, 100.0F + cases[i].x, cases[i].y, 0.0F);
        CHECK_NEAR(tree_color.a, cases[i].alpha, 1e-4F);
        CHECK_FLOAT(color.a, 0.0F);
        body.ang.y = 0;
        step(1);
        CHECK_AT(tree_at, 100.0F - cases[i].x, cases[i].y, 0.0F);
        CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
    }
}
