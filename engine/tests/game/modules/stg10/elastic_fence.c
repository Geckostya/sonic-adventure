/* modules/stg10/elastic_fence.c: how the band bends, pulls and throws, and
 * how it draws stretched */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "stg10/elastic_fence.c"

#define BAND_START elastic_fence_start
#define BEND(work) (VARS(work)->stretch)
#define SLIDE(work) (VARS(work)->slide)
#define HEADING(work) (VARS(work)->heading)
#define ALIVE elastic_fence_count
#define CHAINED elastic_fence_chain
#define BAND_OBJECT elastic_fence_object
#define BAND_X 0.0F
#define BAND_Y 3.6F
#define MARGIN 9.25F
#define PULL 0.006587F
#define STRING_PULL 0.002169F
#define FLING(speed) (1.5F + (1.1F * (speed)))
#define FASTEST 6.0F
#define BAND_BEGIN()                                                           \
    (frame_step = 0, elastic_fence_stretch_action.object = &band_object)

#include "modules/stg01/band_cases.h"

TEST(it_throws_only_past_a_deep_bend)
{
    begin(0, 0, 0);
    going[0].speed.x = -1.0F;
    press(0, 3.0F);
    press(0, 1.0F);
    press(0, 2.6F);
    CHECK_INT(bounces, 0);
    CHECK_INT(records_of[0].launch_steps, 0);
    press(0, 2.0F); /* it turns, if only to bend again */
    CHECK_INT(bounces, 1);
    press(0, 1.9F); /* it bends on */
    CHECK_INT(bounces, 1);
    press(0, 2.4F); /* and turns back */
    CHECK_INT(bounces, 2);
}

TEST(it_pulls_to_its_middle_from_anywhere)
{
    begin(2, 0, 0);
    going[0].speed.x = -1.0F;
    heroes[0].pos.z = 3.0F;
    press(0, 3.0F);
    CHECK_NEAR(pushed.z / pushed.x, -3.0F / 1.5F, 1e-2F);
}

TEST(it_draws_stretched_as_it_is)
{
    static NJS_MODEL posts, rest, full;
    static NJS_OBJECT rest_object, full_object;
    static NJS_POINT3 flat[15], pulled[15];

    begin(0, 0, 0);
    elastic_fence_object.model = &posts;
    elastic_fence_object.child = &rest_object;
    elastic_fence_stretch_action.object = &full_object;
    rest_object.model = &rest;
    full_object.model = &full;
    rest.points = flat;
    full.points = pulled;
    flat[0].x = pulled[0].x = 1.6F;
    pulled[0].z = 9.0F;
    flat[1].x = pulled[1].x = 1.5F;
    flat[1].y = 2.0F;
    pulled[1].y = 5.0F;
    flat[2].x = pulled[2].x = 3.9F;
    flat[3].x = pulled[3].x = 4.0F;
    BAND->pos.x = 5.0F;
    draws = 0;
    children[0].task.draw(&children[0].task);
    CHECK_PTR(drawn[0], &posts);
    CHECK_PTR(drawn[1], &rest);
    /* its model lies along x, turned to lie along z */
    CHECK_AT(drawn_at[0], 5.0F, 0.0F, -7.498F);
    CHECK_AT(drawn_z[1], 6.0F, 0.0F, -7.498F);
    CHECK_FLOAT(shape[0].z, 0.0F);
    BEND(BAND) = -1.0F;
    SLIDE(BAND) = 2.7F;
    draws = 0;
    children[0].task.draw(&children[0].task);
    CHECK_AT(shape[0], 2.6F, 0.0F, 3.0F);
    CHECK_AT(shape[1], 1.5F, 3.0F, 0.0F);
    CHECK_AT(shape[2], 4.9F, 0.0F, 0.0F);
    CHECK_AT(shape[3], 4.0F, 0.0F, 0.0F);
    CHECK_PTR(rest.points, flat);
    draws = 0;
    leaves = TRUE;
    children[0].task.draw(&children[0].task);
    leaves = FALSE;
    frame_step = 1;
    children[0].task.draw(&children[0].task);
    CHECK_INT(draws, 0);
}
