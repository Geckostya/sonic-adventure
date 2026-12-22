/* modules/stg09/rides.c: the second pinball table's four rides */
#include "check.h"

#include "stg09/rides.c"

#define OWN_STEP_CHILDREN
#include "src/object/objects.h"

static struct task_work camera;
struct task_work *camera_work = &camera;
static int act;
static Float sampled[3]; /* the last distances asked of the path */
static int samples;
static struct path *sampled_path;
static const NJS_ACTION *acted;
static Float acted_frame;

void casino_set_texture(int textures)
{
    CHECK_INT(textures, CASINO_TEXTURES_ACTS_34);
}

Uint16 stage_get_stage_act(void)
{
    return STAGE_ACT(STAGE_CASINO, act);
}

void pinball_give_rings(Uint8 rings)
{
    say("rings %d;", rings);
}

void object_clear_touch(struct task_work *work, struct task_motion *motion)
{
    CHECK_PTR(motion, NULL);
    work->collision->flags &= ~COLLISION_HIT;
}

void camera_override_mode(Sint16 mode, Uint8 adjust)
{
    CHECK_INT(mode, CAMERA_MODE_RUIN_WAKA1);
    say("camera %d;", adjust);
}

void camera_restore(void)
{
    say("camera back;");
}

/* a path that runs along x, 1000 up and 7 out */
Bool path_sample(struct path *path, struct path_sample *sample)
{
    sampled_path = path;
    sampled[samples++ % 3] = sample->distance;
    place(&sample->pos, sample->distance, 1000.0F, 7.0F);
    place(&sample->pos_copy, sample->distance, 1000.0F, 7.0F);
    return TRUE;
}

void draw_action(NJS_ACTION *action, Float frame)
{
    acted = action;
    acted_frame = frame;
    note_draw(action);
}

#define SWITCH(i) (&MADE(i)->task)

static void begin(void)
{
    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    memset(&camera, 0, sizeof camera);
    act = 3;
    casino_flags = 0;
    pinball_ideas = 1;
    pinball_idea_draws = 0;
    pinball_ride_touches = 0;
    memset(&WORK->ang, 0, sizeof WORK->ang);
    place(&WORK->scl, 0.0F, 0.0F, 0.0F);
    WORK->flags = 0;
    WORK->mode = WORK->submode = 9;
    acted = NULL;
    draws = 0;
    SELF->child = NULL; /* a run before may have left its own */
    ride_step(SELF);
    CHECK_INT(WORK->mode, RIDE_WAITING);
    CHECK_INT(WORK->submode, RIDE_DRAWS_NONE);
    CHECK_INT(made, 5);
}

void task_step_children(struct task *task)
{
    struct task *child;

    CHECK_PTR(task, SELF);
    for (child = task->child; child != NULL; child = child->next) {
        child->step(child);
    }
}

static void ride(int which)
{
    WORK->tick = 0;
    SELF->step(SELF);
    CHECK_INT(WORK->tick, RIDE_NONE);
    CHECK_INT(WORK->mode, RIDE_WAITING);
    CHECK_INT(draws, 0);
    CHECK_LOG("%s", "");
    VARS(WORK)->distance = 77.0F;
    touch(SWITCH(which)->work->collision, &players[0].task);
    SELF->step(SELF);
    CHECK_INT(WORK->tick, which);
    CHECK_INT(WORK->mode, RIDE_RIDING);
    CHECK_FLOAT(VARS(WORK)->distance, 0.0F);
    samples = 0;
}

/* one step from distance */
static void ride_from(Float distance)
{
    VARS(WORK)->distance = distance;
    world_log[0] = 0;
    samples = 0;
    SELF->step(SELF);
}

TEST(a_switch_names_its_ride)
{
    int i;

    begin();
    for (i = 0; i < 4; i++) {
        CHECK_PTR(SWITCH(i)->step, ride_switch_run);
        CHECK_VEC(SWITCH(i)->work->pos, ride_switch_places[i].x,
                  ride_switch_places[i].y, ride_switch_places[i].z, 0.0F);
        CHECK_FLOAT(MADE(i)->shapes[0].radius, ride_shapes[i].radius);
        WORK->tick = RIDE_NONE;
        SWITCH(i)->step(SWITCH(i));
        CHECK_INT(WORK->tick, RIDE_NONE);
        touch(SWITCH(i)->work->collision, &players[0].task);
        SWITCH(i)->step(SWITCH(i));
        CHECK_INT(WORK->tick, i);
        CHECK_INT(SWITCH(i)->work->collision->flags & COLLISION_HIT, 0);
    }
    CHECK_INT(casino_flags, 0);
    CHECK_LOG("%s", "");
    CHECK_INT(registers, 8);
    SELF->destructor(SELF);
}

TEST(the_third_switch_hands_over_an_idea)
{
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        pinball_idea_draws = 3;
        pinball_ideas = 4;
        touch(SWITCH(i)->work->collision, &players[0].task);
        SWITCH(i)->step(SWITCH(i));
        CHECK_INT(casino_flags, i == 2 ? CASINO_IDEA_CARRIED : 0);
    }
    begin();
    pinball_idea_draws = 2;
    touch(SWITCH(2)->work->collision, &players[0].task);
    SWITCH(2)->step(SWITCH(2));
    CHECK_INT(casino_flags, 0);
    pinball_idea_draws = 3;
    pinball_ideas = 5;
    touch(SWITCH(2)->work->collision, &players[0].task);
    SWITCH(2)->step(SWITCH(2));
    CHECK_INT(casino_flags, 0);
}

TEST(the_fourth_switch_pays_in_its_countdown)
{
    begin();
    casino_flags = CASINO_COUNTDOWN_ACT3_1;
    touch(SWITCH(2)->work->collision, &players[0].task);
    SWITCH(2)->step(SWITCH(2));
    CHECK_LOG("%s", "");
    touch(SWITCH(3)->work->collision, &players[0].task);
    SWITCH(3)->step(SWITCH(3));
    CHECK_LOG("rings 10;");
    touch(SWITCH(3)->work->collision, &players[0].task);
    SWITCH(3)->step(SWITCH(3));
    CHECK_LOG("rings 20;");
    CHECK_INT(pinball_ride_touches, 2);
    pinball_ride_touches = 25; /* the rings are a byte: 260 */
    touch(SWITCH(3)->work->collision, &players[0].task);
    SWITCH(3)->step(SWITCH(3));
    CHECK_LOG("rings 4;");
}

TEST(how_each_ride_starts)
{
    static const struct {
        const char *log;
        struct path *path;
        Float length;
        int draws;
    } rides[4] = {
        {"mode 0 %d;", &ride_path_0, 1.0F, RIDE_DRAWS_START},
        {"mode 0 %d;camera 0;sound 250;", &ride_path_1, 7708.0F,
         RIDE_DRAWS_START},
        {"mode 0 %d;camera 0;sound 240;", &ride_path_2, 7652.0F,
         RIDE_DRAWS_AHEAD},
        {"mode 0 %d;camera 16;", &ride_path_3, 367.0F, RIDE_DRAWS_NONE},
    };
    char log[64];
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        ride(i);
        snprintf(log, sizeof log, rides[i].log, PLAYER_MODE_BALL);
        CHECK_LOG("%s", log);
        CHECK_PTR(VARS(WORK)->path, rides[i].path);
        CHECK_FLOAT(WORK->scl.x, rides[i].length);
        CHECK_INT(WORK->submode, rides[i].draws);
        if (i < 2) {
            CHECK_VEC(WORK->pos, -67.0F, 446.0F, -2924.0F, 0.0F);
        } else {
            CHECK_VEC(WORK->pos, 10.0F, 20.0F, 30.0F, 0.0F);
        }
    }
}

TEST(a_ride_carries_player_0_and_the_camera)
{
    static const Float speeds[4] = {0.0F, 5.0F, 7.0F, 3.0F};
    int i;

    for (i = 1; i < 4; i++) {
        begin();
        ride(i);
        ride_from(10.0F);
        CHECK_PTR(sampled_path, VARS(WORK)->path);
        CHECK_FLOAT(sampled[0], 10.0F);
        CHECK_FLOAT(sampled[1], 0.0F); /* the camera waits at the start */
        CHECK_VEC(PLAYER(0)->pos, 10.0F, 1000.0F, 7.0F, 0.0F);
        CHECK_FLOAT(VARS(WORK)->distance, 10.0F + speeds[i]);
        ride_from(100.0F);
        CHECK_VEC(camera.scl, 70.0F, 1000.0F, 7.0F, 0.0F);
        CHECK_VEC(CAMERA_VARS(&camera)->target, 100.0F, 1005.0F, 7.0F, 0.0F);
        CHECK_INT(samples, i == 2 ? 3 : 2);
        CHECK_LOG("%s", "");
    }
}

TEST(each_ride_ends_at_its_length)
{
    static const Float lengths[4] = {1.0F, 7708.0F, 7652.0F, 367.0F};
    static const Float speeds[4] = {13.0F, 5.0F, 7.0F, 3.0F};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        ride(i);
        casino_flags = CASINO_BANJU_DOOR_OPEN;
        if (i != 0) {
            ride_from(lengths[i] - speeds[i] - 0.5F);
            CHECK_INT(WORK->mode, RIDE_RIDING);
        }
        made = 5;
        WORK->flags = 0;
        ride_from(lengths[i] - speeds[i]);
        CHECK_LOG("place 0;mode 0 %d;%s", PLAYER_MODE_SLOPE_ROLL,
                  i ? "camera back;" : "");
        CHECK_VEC(PLAYER(0)->pos, ride_ends[i].x, ride_ends[i].y,
                  ride_ends[i].z, 0.0F);
        CHECK_INT(WORK->mode, RIDE_WAITING);
        CHECK_INT(casino_flags, i == 1 ? 0 : CASINO_BANJU_DOOR_OPEN);
        CHECK_INT(made, 6);
        CHECK_PTR(MADE(4)->task.step, ride_end_run);
        CHECK_INT(MADE(4)->body.work.tick, i);
        CHECK_INT(MADE(4)->level, 3);
    }
}

TEST(his_fall_keeps_to_the_end_until_he_lands)
{
    struct task *fall;
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        fall = task_create(TASK_WORK, 3, ride_end_run);
        fall->work->tick = i;
        PLAYER(0)->flags = 0;
        PLAYER(0)->pos.y = 123.0F;
        fall->step(fall);
        CHECK_LOG("place 0;");
        CHECK_VEC(PLAYER(0)->pos, ride_ends[i].x, 123.0F, ride_ends[i].z, 0.0F);
        PLAYER(0)->flags = PLAYER_ON_LAND;
        fall->step(fall);
        CHECK_LOG("kill;");
        PLAYER(0)->flags = 0;
        act = 2;
        fall->step(fall);
        CHECK_LOG("kill;");
    }
}

TEST(the_second_ride_frees_the_camera_midway)
{
    begin();
    ride(1);
    ride_from(2195.0F); /* to 2200, not past it */
    CHECK_LOG("%s", "");
    ride_from(2196.0F);
    CHECK_LOG("camera back;");
    CHECK_INT((Uint16)WORK->flags, RIDE_CAMERA_FREE);
    ride_from(2201.0F);
    ride_from(5195.0F);
    CHECK_LOG("%s", "");
    ride_from(5196.0F);
    CHECK_LOG("camera 16;");
    CHECK_INT(WORK->flags, 0);
    ride_from(5201.0F); /* and not again */
    CHECK_LOG("%s", "");
    ride_from(5195.0F); /* 5200 itself is past the stretch */
    CHECK_LOG("%s", "");
    /* no other ride does */
    begin();
    ride(2);
    ride_from(3000.0F);
    CHECK_LOG("%s", "");
}

TEST(the_second_ride_places_the_idea)
{
    begin();
    ride(1);
    casino_flags = CASINO_IDEA_CARRIED | CASINO_BANJU_DOOR_OPEN;
    pinball_idea_draws = 3;
    pinball_ideas = 2;
    WORK->flags = RIDE_CAMERA_FREE;
    ride_from(3595.0F);
    CHECK_LOG("%s", "");
    ride_from(3596.0F);
    CHECK_LOG("sound 241;");
    CHECK_INT(casino_flags, CASINO_BANJU_DOOR_OPEN);
    CHECK_INT(pinball_ideas, 3);
    CHECK_INT(pinball_idea_draws, 0);
    ride_from(3601.0F);
    CHECK_LOG("%s", "");
    /* the last pays 300 */
    casino_flags = CASINO_IDEA_CARRIED;
    pinball_ideas = 4;
    ride_from(3700.0F);
    CHECK_LOG("sound 241;rings 50;rings 50;rings 50;rings 50;rings 50;"
              "rings 50;");
    CHECK_INT(pinball_ideas, 5);
    /* and they start over as that ride ends, not as another does */
    ride_from(7703.0F);
    CHECK_LOG("camera 16;place 0;mode 0 %d;camera back;",
              PLAYER_MODE_SLOPE_ROLL);
    CHECK_INT(pinball_ideas, 1);
    begin();
    pinball_ideas = 5;
    ride(2);
    ride_from(7650.0F);
    CHECK_INT(WORK->mode, RIDE_WAITING);
    CHECK_INT(pinball_ideas, 5);
}

TEST(what_flies_ahead_on_the_third)
{
    begin();
    ride(2);
    WORK->ang.y = 0x4000;
    ride_from(100.0F);
    CHECK_PTR(acted, &ride_ahead_action);
    CHECK_VEC(WORK->pos, 128.0F, 1000.0F, 7.0F, 0.0F);
    CHECK_VEC(drawn[draws - 1].at, 128.0F, 1000.0F, 7.0F, 0.0F);
    CHECK_VEC(drawn[draws - 1].x, 0.0F, 0.0F, 1.0F, 1e-5F);
    WORK->ang.z = 0x4000; /* y, then z */
    SELF->draw(SELF);
    CHECK_VEC(drawn[draws - 1].y, -1.0F, 0.0F, 0.0F, 1e-5F);
    WORK->scl.y = 119.0F;
    ride_from(100.0F);
    CHECK_NEAR(acted_frame, 119.3F, 1e-3F);
    WORK->scl.y = 119.8F;
    ride_from(100.0F);
    CHECK_FLOAT(acted_frame, 0.0F);
    ride_from(7623.0F);
    CHECK_INT(WORK->submode, RIDE_DRAWS_AHEAD);
    draws = 0;
    ride_from(7624.0F); /* it has reached the end */
    CHECK_INT(WORK->submode, RIDE_DRAWS_NONE);
    CHECK_INT(draws, 0);
    CHECK_FLOAT(WORK->pos.x, 7651.0F);
    CHECK_POPPED();
}

TEST(what_plays_at_the_start)
{
    begin();
    ride(1);
    CHECK_PTR(acted, &ride_start_action);
    CHECK_NEAR(acted_frame, 0.3F, 1e-5F);
    CHECK_VEC(drawn[0].at, -67.0F, 446.0F, -2924.0F, 0.0F);
    CHECK_VEC(drawn[0].x, -5.0F, 0.0F, 0.0F, 1e-4F);
    CHECK_VEC(drawn[0].y, 0.0F, 5.0F, 0.0F, 1e-4F);
    WORK->scl.y = 99.0F;
    ride_from(100.0F);
    CHECK_NEAR(acted_frame, 99.3F, 1e-3F);
    WORK->scl.y = 99.8F;
    ride_from(100.0F);
    CHECK_FLOAT(acted_frame, 0.0F);
    /* it plays on after the ride */
    ride_from(7705.0F);
    CHECK_INT(WORK->mode, RIDE_WAITING);
    acted = NULL;
    SELF->step(SELF);
    CHECK_PTR(acted, &ride_start_action);
}
