/* modules/adv0100/monorail.c: the train the deck's station calls, which
 * carries player 0 into the Egg Carrier. the cases it shares with the inside's
 * are in monorail_cases.h */
#include "check.h"

#include <ninja.h>

static void route_pose(NJS_OBJECT *object, NJS_MOTION *motion,
                       NJS_MOTION_DATA *data, Float frame);
#define njGetDrawMotion route_pose
#include "adv0100/monorail.c"

#define ROUTE (*route_now)
#define LENGTHS lengths
#define FLOORS_OPEN CAR_OPEN
#define FRONT_FLOOR monorail_front_inside_object
#define REAR_FLOOR monorail_rear_inside_object
#define STOP_AT 480.0F
#define CALL_SPEED 5.0F
static NJS_MOTION *route_now = &monorail_route_0;
#include "modules/adv0100/monorail_cases.h"

Uint16 stage_get_stage_act(void)
{
    return (Uint16)(STAGE_ACT(STAGE_EGG_CARRIER, 0) | act);
}

TEST(each_act_has_its_route)
{
    begin_at(0, 5);
    CHECK_PTR(THE_TRAIN->route, &monorail_route_0);
    CHECK_INT(CHILD(TRAIN)->mode, M_WAIT);
    route_now = &monorail_route_1;
    begin_at(1, 2);
    CHECK_PTR(THE_TRAIN->route, &monorail_route_1);
    CHECK_INT(CHILD(TRAIN)->mode, M_WAIT);
    begin_at(2, 0);
    CHECK_INT(CHILD(TRAIN)->mode, MONORAIL_NONE);
    CHECK_INT(made, 1);
    run(3);
    CHECK_INT(made, 1);
}

TEST(it_goes_inside)
{
    begin_ride();
    run(61);
    CHECK_INT(entrance_set, 2);
    CHECK_INT(went_stage, STAGE_EGG_CARRIER_INSIDE);
    CHECK_INT(went_act, 1);
}

TEST(he_can_board_as_the_doors_open)
{
    begin_open();
    THE_TRAIN->doors = DOORS_START_OPENING;
    stand_in(FRONT, 0.0F, -40.0F, 0.0F);
    run(1);
    CHECK_INT(CHILD(TRAIN)->mode, M_SHUT);
    CHECK_NEAR(THE_TRAIN->open, 0.97F, 1e-4F); /* shutting from all the way */
}
