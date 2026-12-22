/* modules/shooting/streaks.c: the wisps that rush at the camera */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "shooting/streaks.c"
#undef rand

#include "src/object/objects.h"

static struct task_work camera;
struct task_work *camera_work = &camera;
static Bool event;

Bool shooting_event_playing(void)
{
    return event;
}

#define STREAK (&MADE(0)->task)

static void begin(void)
{
    world_begin();
    made = 1;
    WORK->mode = 0;
    place(&camera.pos, 100.0F, 200.0F, 300.0F);
    place(&PLAYER(0)->pos, 1.0F, 2.0F, 3.0F);
    memset(&PLAYER(0)->ang, 0, sizeof PLAYER(0)->ang);
    shooting_streaks_step(SELF);
    CHECK_INT(WORK->mode, STREAKS_RUN);
    SELF->destructor(SELF);
    world_log[0] = 0;
}

TEST(one_step_in_five_starts_one)
{
    int i;

    begin();
    for (i = 0; i < 100; i++) {
        made = 1;
        DICE((i + 0.5) / 100.0);
        shooting_streaks_step(SELF);
        CHECK_INT(made, i < 20 ? 2 : 1);
        CHECK_LOG("step children;");
    }
    DICE(0.0);
    no_tasks = TRUE;
    shooting_streaks_step(SELF);
}

TEST(it_starts_far_ahead)
{
    begin();
    DICE(0.1, 0.25, 0.75, 0.5, 0.4, 0.99);
    shooting_streaks_step(SELF);
    CHECK_VEC(STREAK->work->pos, -500.0F, 500.0F, 2000.0F, 0.1F);
    CHECK_NEAR(STREAK->work->scl.x, 0.6F, 1e-4F);
    CHECK_NEAR(STREAK->work->scl.z, 50.0F, 0.01F);
    CHECK_INT(VARS(STREAK->work)->steps, 30);
    CHECK_INT(VARS(STREAK->work)->kind, 2);
    CHECK_FLOAT(VARS(STREAK->work)->fade, -1.0F);
    CHECK_INT(STREAK->work->ang.x, 0xc000);
}

TEST(it_rushes_past_and_goes)
{
    int i;

    begin();
    DICE(0.1, 0.5, 0.5, 0.9, 0.0, 0.0); /* the slowest, 30 a step */
    shooting_streaks_step(SELF);
    CHECK_INT(VARS(STREAK->work)->steps, 43);
    for (i = 1; i <= 42; i++) {
        STREAK->step(STREAK);
        CHECK_NEAR(STREAK->work->pos.z, 2000.0F - (30.0F * i), 0.01F);
        CHECK_NEAR(VARS(STREAK->work)->fade, -1.0F + (0.01F * i), 1e-4F);
    }
    CHECK_INT(draws, 42);
    world_log[0] = 0;
    STREAK->step(STREAK);
    CHECK_LOG("destroy;");
    CHECK_INT(draws, 42);
    /* one that lived on would stop at 0 */
    VARS(STREAK->work)->steps = 200;
    for (i = 0; i < 100; i++) {
        STREAK->step(STREAK);
    }
    CHECK_NEAR(VARS(STREAK->work)->fade, 0.0F, 0.011F);
    STREAK->destructor(STREAK);
}

TEST(it_flies_from_the_camera_or_in_an_event_the_player)
{
    begin();
    DICE(0.1, 0.5, 0.5, 0.4, 0.4, 0.4);
    shooting_streaks_step(SELF);
    place(&STREAK->work->pos, 0.0F, 0.0F, 1000.0F);
    PLAYER(0)->ang.y = 0x4000;
    STREAK->draw(STREAK);
    CHECK_VEC(drawn[0].at, 1100.0F, 200.0F, 300.0F, 0.01F);
    CHECK_NEAR(njScalor(&drawn[0].x), 0.5F, 1e-4F);
    CHECK_PTR(drawn[0].what, &act1_wisp_1_object);
    event = TRUE;
    shooting_act = 1;
    STREAK->draw(STREAK);
    CHECK_VEC(drawn[1].at, 1001.0F, 2.0F, 3.0F, 0.01F);
    CHECK_PTR(drawn[1].what, &act2_wisp_1_object);
    frame_step = 1;
    STREAK->draw(STREAK);
    CHECK_INT(draws, 2);
    CHECK_POPPED();
}
