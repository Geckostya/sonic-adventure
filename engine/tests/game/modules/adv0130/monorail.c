/* modules/adv0130/monorail.c: the train inside the Egg Carrier, which carries
 * player 0 out to the deck, and the camera's play as it comes. the cases it
 * shares with the deck's are in monorail_cases.h */
#include "check.h"

#include <ninja.h>

static void route_pose(NJS_OBJECT *object, NJS_MOTION *motion,
                       NJS_MOTION_DATA *data, Float frame);
#define njGetDrawMotion route_pose
#include "adv0130/monorail.c"

#define ROUTE monorail_route_motion
#define LENGTHS segments
#define FLOORS_OPEN CAR_DOORS_OPEN
#define FRONT_FLOOR monorail_front_gangway_object
#define REAR_FLOOR monorail_rear_gangway_object
#define STOP_AT 928.0F
#define CALL_SPEED 3.0F
#include "modules/adv0100/monorail_cases.h"

#define CAMERA PARTS

static int plays;
static Float played_frame;

Bool camera_play_action(NJS_CACTION *action, Float frame)
{
    CHECK_PTR(action, &monorail_camera_action);
    played_frame = frame;
    plays++;
    return TRUE;
}

TEST(it_goes_out_to_the_deck)
{
    static const int flags[CHARACTER_COUNT] = {
        FLAG_SONIC_EC_TRANSFORM,
        -1,
        FLAG_TAILS_EC_TRANSFORM,
        FLAG_KNUCKLES_EC_TRANSFORM,
        -1,
        FLAG_AMY_EC_TRANSFORM,
        FLAG_E102_EC_TRANSFORM,
        FLAG_BIG_EC_TRANSFORM,
    };
    int i;

    for (i = 0; i < CHARACTER_COUNT; i++) {
        begin_ride();
        character = i;
        run(61);
        CHECK_INT(flag_asked, flags[i]);
        CHECK_INT(entrance_set, 2);
        CHECK_INT(went_stage, STAGE_EGG_CARRIER);
        CHECK_INT(went_act, 1);
    }
}

TEST(before_the_deck_changes_it_goes_to_act_0)
{
    begin_ride();
    refused = FLAG_SONIC_EC_TRANSFORM;
    run(61);
    CHECK_INT(entrance_set, 5);
    CHECK_INT(went_act, 0);
}

TEST(he_boards_only_once_the_doors_are_open)
{
    begin_open();
    THE_TRAIN->doors = DOORS_OPENING;
    THE_TRAIN->open = 0.5F;
    stand_in(FRONT, 0.0F, -40.0F, 0.0F);
    run(5);
    CHECK_INT(CHILD(TRAIN)->mode, M_BOARD);
    THE_TRAIN->open = 0.99F;
    run(1);
    CHECK_INT(CHILD(TRAIN)->mode, M_BOARD);
    run(1);
    CHECK_INT(CHILD(TRAIN)->mode, M_SHUT);
}

TEST(come_by_it_he_sees_it_leave_empty)
{
    begin_at(0, 9);
    CHECK_INT(CHILD(TRAIN)->mode, M_SHUT);
    CHECK_INT(pads_off, 1);
    CHECK_NEAR(THE_TRAIN->open, 0.97F, 1e-4F);
    run(60);
    CHECK_INT(CHILD(TRAIN)->mode, M_LEAVE);
    CHECK_INT(suspended, 0);
    CHECK_INT(trips, 0);
}

TEST(the_camera_watches_it_come)
{
    begin_at(0, 0);
    event_flags[FLAG_MONORAIL_CALLED] = 1;
    event_flags[FLAG_BRIDGE_UP] = 0;
    run(1);
    CHECK_INT(made, PARTS + 1);
    CHECK_INT(plays, 0);
    run(120);
    CHECK_FLOAT(played_frame, 60.0F);
    CHECK_INT(event_flags[FLAG_BRIDGE_UP], 0);
    run(1);
    CHECK_INT(event_flags[FLAG_BRIDGE_UP], 1);
    while (plays < 399) {
        CHECK_INT(killed, 0);
        STEP_CHILD(CAMERA);
    }
    STEP_CHILD(CAMERA);
    CHECK_INT(killed, 1);
    CHECK_INT(plays, 399);
}
