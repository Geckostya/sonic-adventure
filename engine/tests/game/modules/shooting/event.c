/* modules/shooting/event.c: the scenes of the sky chase's two acts */
#include "check.h"

#include "shooting/event.c"

#include "src/object/objects.h"

static NJS_MOTION motions[3];
NJS_CACTION event1_camera = {.motion = &motions[0]};
NJS_CACTION event1_land_camera = {.motion = &motions[1]};
NJS_CACTION event2_camera = {.motion = &motions[2]};
static NJS_CACTION *playing;
static Float at; /* the frame it plays at */
static Float shown[8];

Bool camera_play_action(NJS_CACTION *action, Float frame)
{
    playing = action;
    at = frame;
    return TRUE;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    shown[draws % 8] = frame;
    note_draw(action);
}

static void begin(void (*step)(struct task *task))
{
    world_begin();
    WORK->mode = 0;
    motions[0].nbFrame = 70;
    motions[1].nbFrame = 5;
    motions[2].nbFrame = 70;
    SELF->step = step;
    SELF->step(SELF);
    CHECK_INT(draws, 0);
}

static void step(void)
{
    draws = 0;
    SELF->step(SELF);
}

TEST(act_1_plays_two_scenes)
{
    int i;

    begin(shooting_event1_step);
    for (i = 0; i < 70; i++) {
        CHECK_PTR(SELF->draw, event1_draw);
        step();
        CHECK_PTR(playing, &event1_camera);
        CHECK_FLOAT(at, (Float)i);
        CHECK_INT(draws, 4);
        CHECK_FLOAT(shown[0], (Float)i);
        CHECK_FLOAT(shown[3], (Float)i);
        CHECK_FLOAT(VARS(WORK)->timer, (i + 1) % 60 * 0.5F);
    }
    CHECK_PTR(drawn[0].what, &dat_0c9b932c);
    CHECK_PTR(drawn[1].what, &carrier_propellers_action);
    CHECK_PTR(drawn[2].what, &dat_0c994890);
    CHECK_PTR(drawn[3].what, &dat_0c9b653c);
    CHECK_VEC(drawn[2].at, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_VEC(drawn[3].at, 0.0F, -648.1F, -3698.0F, 1e-3F);
    for (i = 0; i < 10; i++) {
        CHECK_PTR(SELF->draw, event1_land_draw);
        CHECK_LOG("%s", "");
        step();
        CHECK_PTR(playing, &event1_land_camera);
        CHECK_FLOAT(at, i * 0.5F);
        CHECK_INT(draws, 2);
        CHECK_FLOAT(shown[1], i * 0.5F);
    }
    CHECK_LOG("kill;");
    CHECK_PTR(drawn[0].what, &dat_0c9ddb30);
    CHECK_PTR(drawn[1].what, &dat_0c9dee38);
    CHECK_POPPED();
    WORK->mode = EVENT_STILL;
    step();
    CHECK_INT(draws, 0);
}

TEST(act_2_plays_one)
{
    int i;

    begin(shooting_event2_step);
    for (i = 0; i < 70; i++) {
        CHECK_LOG("%s", "");
        step();
        CHECK_PTR(playing, &event2_camera);
        CHECK_FLOAT(at, (Float)i);
        CHECK_INT(draws, 3);
        CHECK_FLOAT(shown[0], 0.0F); /* the carrier keeps still */
        CHECK_FLOAT(shown[1], (Float)i);
        CHECK_FLOAT(shown[2], (Float)i);
        CHECK_FLOAT(VARS(WORK)->timer, (i + 1) % 60 * 0.5F);
    }
    CHECK_LOG("kill;");
    CHECK_PTR(drawn[0].what, &carrier_action);
    CHECK_PTR(drawn[1].what, &carrier_propellers_action);
    CHECK_PTR(drawn[2].what, &dat_0ca8584c);
    CHECK_VEC(drawn[0].at, 0.0F, 0.0F, 4001.0F, 1e-3F);
    CHECK_NEAR(njScalor(&drawn[1].x), 0.5F, 1e-5F);
    CHECK_NEAR(njScalor(&drawn[2].x), 1.0F, 1e-5F);
    CHECK_POPPED();
    SELF->destructor(SELF);
    WORK->mode = EVENT_STILL;
    step();
    CHECK_INT(draws, 0);
}
