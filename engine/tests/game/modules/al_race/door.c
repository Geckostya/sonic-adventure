/* modules/al_race/door.c: the door out of the race's hall */
#include "check.h"

#include "al_race/door.c"

#include "things.h"

static struct collision_shape touched[2];
static struct collision_work someone;
static NJS_OBJECT object;
static NJS_MOTION opening;

void scenery_place(struct task_work *work, NJS_OBJECT *object)
{
}

void player_hold(Sint8 player)
{
    say("hold %d;", player);
}

void stage_set_entrance(Sint8 entrance)
{
    say("entrance %d;", entrance);
}

void stage_fade_to(Uint8 stage, Uint8 act)
{
    say("fade %d %d;", stage, act);
}

#define THE_DOOR DOOR(thing(0))

static void begin(void)
{
    world_begin();
    opening.nbFrame = 2;
    dat_0cbd22fc.motion = &opening;
    dat_0cbd22fc.object = &object;
    door_create();
    thing(0)->work->collision->shapes = touched;
}

/* count steps with a touch, until the mode changes */
static int step_through(enum door_touch touch)
{
    int mode = THE_DOOR->mode, steps = 0;

    touched[0].hit = touch == TOUCH_NEAR ? &someone : NULL;
    touched[1].hit = touch == TOUCH_IN ? &someone : NULL;
    do {
        door_step(thing(0));
        steps++;
    } while (THE_DOOR->mode == mode && steps < 100);
    return steps;
}

TEST(it_opens_for_one_before_it_and_shuts_after)
{
    int steps;

    begin();
    CHECK_INT(step_through(TOUCH_NONE), 100);
    CHECK_INT(step_through(TOUCH_NEAR), 1);
    CHECK_LOG("near %d;", SE_DOOR);
    CHECK_INT(door_opening(), TRUE);
    steps = step_through(TOUCH_NEAR);
    CHECK(steps == 30 || steps == 31);
    CHECK_INT(door_opening(), FALSE);
    CHECK_INT(THE_DOOR->mode, DOOR_OPEN);
    CHECK_FLOAT(THE_DOOR->frame, 1.0F);
    CHECK_INT(step_through(TOUCH_NEAR), 100);
    CHECK_INT(step_through(TOUCH_NONE), 1);
    steps = step_through(TOUCH_NONE);
    CHECK(steps == 30 || steps == 31);
    CHECK_INT(THE_DOOR->mode, DOOR_SHUT);
    CHECK_FLOAT(THE_DOOR->frame, 0.0F);
    CHECK_LOG("%s", "");
}

/* it opens all the way though the one before it has gone */
TEST(it_opens_whole_before_it_shuts)
{
    begin();
    step_through(TOUCH_NEAR);
    CHECK(step_through(TOUCH_NONE) >= 30);
    CHECK_INT(THE_DOOR->mode, DOOR_SHUTTING);
    door_step(thing(0));
    CHECK_INT(step_through(TOUCH_NEAR), 1); /* and opens again midway */
    CHECK_INT(THE_DOOR->mode, DOOR_OPENING);
    CHECK_INT(door_opening(), FALSE);
}

static void check_taken(void)
{
    while (THE_DOOR->mode != DOOR_TAKE_WAIT) {
        CHECK(step_through(TOUCH_NONE) <= 31);
    }
    CHECK_LOG("%s", "");
    CHECK_INT(step_through(TOUCH_NONE), DOOR_WAIT + 1);
    CHECK_LOG("entrance 2;fade %d 0;", STAGE_ALIFE_SS);
    CHECK_INT(step_through(TOUCH_IN), 100);
    CHECK_LOG("%s", "");
}

TEST(one_in_the_doorway_is_taken_from_any_mode)
{
    static const enum door_touch ways[][3] = {
        {TOUCH_NONE}, /* shut */
        {TOUCH_NEAR}, /* opening */
        {TOUCH_NEAR, TOUCH_NEAR}, /* open */
        {TOUCH_NEAR, TOUCH_NEAR, TOUCH_NONE}, /* shutting */
    };
    static const int takes[] = {DOOR_TAKE_OPENING, DOOR_TAKE_OPENING,
                                DOOR_TAKE_SHUTTING, DOOR_TAKE_OPENING};
    int way, i;

    for (way = 0; way < 4; way++) {
        begin();
        added = 0;
        for (i = 0; i < way; i++) {
            step_through(ways[way][i]);
        }
        CHECK_INT(THE_DOOR->mode, way);
        world_log[0] = 0;
        step_through(TOUCH_IN);
        CHECK_INT(THE_DOOR->mode, takes[way]);
        CHECK(strstr(world_log, "hold 0;") != NULL);
        world_log[0] = 0;
        check_taken();
    }
}

TEST(the_front_hides_the_doorway)
{
    begin();
    touched[0].hit = touched[1].hit = &someone;
    CHECK_INT(door_touched(thing(0)->work), TOUCH_NEAR);
}
