/* modules/shooting/shooting.c: the sky chase's stage task, act by act */
#include "check.h"

#include "shooting/shooting.c"

#include "src/object/objects.h"

static NJS_POINT3 way[2];
static struct shooting_scene scenes[5];
static struct shooting_scene *scene_file = scenes;
static Angle view;
static int spacing, mode;

NJS_POINT3 act1_path[4], act2_path[4], act2_end_path[4];
int act1_path_count = 8700;
int act2_path_count = 9000;
int act2_end_path_count = 77;

void njClipZ(Float n, Float f)
{
    CHECK_FLOAT(n, -3.0F);
    CHECK_FLOAT(f, -65535.0F);
}

void njSetBackColor(Uint32 a, Uint32 b, Uint32 c)
{
    say("sky %x;", (unsigned)b);
}

void camera_set_perspective(Angle ang)
{
    view = ang;
}

void camera_set_mode(Sint16 to, Uint8 adjust)
{
    CHECK_INT(adjust, CAMERA_ADJUST_NONE);
    mode = to;
}

void camera_start_swing(struct task_work *work, Float height, Float distance,
                        int steps)
{
    CHECK_PTR(work, player_work[0]);
    say("circle %g %g %d;", height, distance, steps);
}

void shooting_camera_swing_start(struct task_work *work, Float height,
                                 Float distance, int steps)
{
    CHECK_PTR(work, player_work[0]);
    say("swing %g %g %d;", height, distance, steps);
}

void shooting_camera_set_spacing(int to)
{
    spacing = to;
}

void stream_reset(void)
{
    say("quiet;");
}

void stream_request_and_save_music(int music)
{
    CHECK_INT(music, MUSIC_SCRAMBLE);
    say("music;");
}

void stream_request_voice(int voice)
{
    say("voice %x;", voice);
}

void pause_enable(void)
{
    say("pause on;");
}

void pause_disable(void)
{
    say("pause off;");
}

#define STEP_OF(i) (MADE(i)->task.step)
#define ACT1 shooting_act1_step
#define ACT2 shooting_act2_step

static void step(void)
{
    world_log[0] = 0;
    SELF->step(SELF);
    /* the mode the others see is the one it ends on */
    CHECK_INT(shooting_stage_mode, WORK->mode);
}

static void begin(void (*act)(struct task *task))
{
    int i;

    world_begin();
    memset(&units[1], 0, sizeof units - sizeof units[0]);
    made = 1;
    for (i = 0; i < 4; i++) {
        scenes[i].kind = i == 1 ? SCENE_ZAKO : i == 2 ? SCENE_RENZAKO : 9;
        scenes[i].path = i < 3 ? way : NULL;
    }
    shooting_scene_file = &scene_file;
    memset(shooting_actors, 0xa5, sizeof shooting_actors);
    shooting_lives = 3.0F;
    shooting_request = 0;
    carrier_arrived = 0;
    shooting_path_index = 99;
    shooting_path_running = FALSE;
    WORK->mode = SHOOTING_INIT;
    WORK->timer = 0;
    SELF->step = act;
    step();
    CHECK_INT(WORK->mode, SHOOTING_FLY);
    CHECK_INT(made, 8);
}

/* as it flies at a point, and what it then says */
static void at(int point)
{
    WORK->mode = SHOOTING_FLY;
    shooting_path_index = point;
    step();
}

TEST(each_act_sets_the_chase_up)
{
    int act;

    for (act = 0; act < 2; act++) {
        begin(act ? ACT2 : ACT1);
        CHECK_LOG("quiet;music;sky %x;", act ? 0 : 0x103042);
        CHECK_PTR(shooting_path, act ? act2_path : act1_path);
        CHECK_INT(shooting_path_count, act ? 9000 : 8700);
        CHECK_INT(shooting_path_index, 0);
        CHECK_INT(shooting_path_running, TRUE);
        CHECK_INT(shooting_act, act);
        CHECK_INT(shooting_course_part, act);
        CHECK_INT(dat_0cad53d8, 3 + act);
        CHECK_INT(dat_0cad53fc, -1);
        CHECK_INT(dat_0cad5400, 0xff07);
        CHECK_INT(view, SHOOTING_FOV);
        CHECK_INT(spacing, 0);
        CHECK_INT(mode, CAMERA_MODE_BACK2);
        CHECK_PTR(STEP_OF(3), shooting_scenery_step);
        CHECK_PTR(STEP_OF(4), shooting_streaks_step);
        CHECK_PTR(STEP_OF(5), shooting_hud_step);
        CHECK_PTR(STEP_OF(6), carrier_step);
        CHECK(SELF->destructor != NULL);
        SELF->destructor(SELF); /* does nothing */
        step();
        CHECK_INT(shooting_path_index, 1);
        shooting_path_running = FALSE;
        step();
        CHECK_INT(shooting_path_index, 1);
        CHECK_INT(made, 8);
    }
}

TEST(each_scene_has_its_actor)
{
    int i;

    begin(ACT1);
    CHECK_PTR(shooting_scenes, scenes);
    /* a kind it doesn't know makes a zako */
    CHECK_PTR(STEP_OF(0), scene_zako_step);
    CHECK_PTR(STEP_OF(1), scene_zako_step);
    CHECK_PTR(STEP_OF(2), scene_renzako_step);
    for (i = 0; i < 3; i++) {
        CHECK_PTR(shooting_actors[i].task, &MADE(i)->task);
        CHECK_INT(shooting_actors[i].active, 0);
        CHECK_INT(SCENE_VARS(&MADE(i)->body.work)->scene, i);
        CHECK_VEC(MADE(i)->body.work.pos, 0.0F, 0.0F, 0.0F, 0.0F);
    }
    CHECK_PTR(shooting_actors[3].task, NULL);
    CHECK_INT(shooting_actors[3].active, 0);
}

TEST(actors_fill_their_list_but_for_its_end)
{
    int i;

    memset(shooting_actors, 0xa5, sizeof shooting_actors);
    shooting_actor_count = 5;
    shooting_actors_clear();
    CHECK_INT(shooting_actor_count, 0);
    CHECK_PTR(shooting_actors[0].task, NULL);
    for (i = 0; i < 515; i++) {
        shooting_actors_add(&units[i % 7].task);
        if (i < 511) {
            CHECK_PTR(shooting_actors[i].task, &units[i % 7].task);
            CHECK_PTR(shooting_actors[i + 1].task, NULL);
        }
        CHECK_INT(shooting_actor_count, i < 511 ? i + 1 : 511);
    }
    CHECK_PTR(shooting_actors[511].task, NULL);
}

TEST(act_1_swings_the_camera_and_then_its_event_plays)
{
    int i;

    begin(ACT1);
    at(8439);
    CHECK_LOG("%s", "");
    step();
    CHECK_LOG("swing 5 30 240;voice 405;");
    CHECK_INT(mode, CAMERA_MODE_BACK);
    step();
    CHECK_LOG("%s", "");
    at(8500);
    CHECK_LOG("voice 406;");
    at(8598);
    CHECK_INT(WORK->mode, SHOOTING_FLY);
    CHECK_INT(made, 8);
    step(); /* 100 points short of the end */
    CHECK_INT(shooting_path_index, 8600);
    CHECK_LOG("pause off;voice bd;");
    CHECK_INT(WORK->mode, SHOOTING_EVENT1);
    CHECK_PTR(STEP_OF(7), shooting_event1_step);
    for (i = 1; i < 900; i++) {
        step();
        CHECK_LOG("pause off;");
        CHECK_INT(WORK->mode, SHOOTING_EVENT1);
    }
    CHECK_INT(made, 9);
    step();
    CHECK_INT(WORK->mode, SHOOTING_SCORE);
    CHECK_PTR(STEP_OF(8), score_step);
    step();
    CHECK_LOG("pause off;");
    CHECK_INT(WORK->mode, SHOOTING_SCORE);
    CHECK_INT(made, 10);
    CHECK_INT(shooting_path_index, 8600);
}

TEST(act_1_ends_when_the_tornado_falls)
{
    begin(ACT1);
    shooting_lives = 0.5F;
    at(100);
    CHECK_INT(WORK->mode, SHOOTING_FLY);
    shooting_lives = 0.0F;
    step();
    CHECK_INT(WORK->mode, SHOOTING_FALL);
    shooting_path_index = 5498;
    step();
    CHECK_INT(WORK->mode, SHOOTING_FALL);
    shooting_path_running = FALSE;
    step();
    CHECK_INT(shooting_path_index, 5499);
    shooting_path_running = TRUE;
    step();
    CHECK_INT(WORK->mode, SHOOTING_DOWN);
    step();
    CHECK_INT(WORK->mode, SHOOTING_DOWN);
    CHECK_INT(shooting_path_index, 5500);
    CHECK_LOG("%s", "");
    /* shot down past point 5500, it is down a step later */
    at(7000);
    CHECK_INT(WORK->mode, SHOOTING_FALL);
    step();
    CHECK_INT(WORK->mode, SHOOTING_DOWN);
    /* at the event's point the event wins */
    at(8599);
    CHECK_INT(WORK->mode, SHOOTING_EVENT1);
}

TEST(act_1_takes_requests)
{
    begin(ACT1);
    shooting_request = REQUEST_EVENT2; /* the other act's: it's dropped */
    at(100);
    CHECK_INT(WORK->mode, SHOOTING_FLY);
    CHECK_INT(shooting_request, 0);
    shooting_request = REQUEST_CLEAR;
    step();
    CHECK_INT(WORK->mode, SHOOTING_CLEAR);
    CHECK_INT(shooting_request, 0);
    step();
    CHECK_INT(WORK->mode, SHOOTING_CLEAR);
    shooting_lives = 0.0F;
    step();
    CHECK_INT(WORK->mode, SHOOTING_FALL);
    shooting_request = REQUEST_EVENT1; /* it even saves a falling tornado */
    at(100);
    CHECK_LOG("voice bd;");
    CHECK_INT(WORK->mode, SHOOTING_EVENT1);
    CHECK_INT(WORK->timer, 900);
    CHECK_PTR(STEP_OF(7), shooting_event1_step);
    WORK->mode = SHOOTING_AFTER;
    step();
    CHECK_PTR(STEP_OF(8), score_step);
    CHECK_INT(WORK->mode, SHOOTING_SCORE);
    WORK->mode = SHOOTING_END;
    step();
    CHECK_LOG("destroy;");
}

TEST(act_2_talks_along_the_way)
{
    static const struct {
        int point, voice;
    } talks[] = {{5000, 0x430}, {5190, 0x431}, {5300, 0x432}, {5480, 0x390}};
    int i;

    begin(ACT2);
    for (i = 0; i < 4; i++) {
        at(talks[i].point - 1);
        CHECK_LOG("%s", "");
        step();
        CHECK_LOG("voice %x;", talks[i].voice);
        step();
        CHECK_LOG("%s", "");
    }
}

TEST(act_2_s_event_stands_half_way)
{
    int i;

    begin(ACT2);
    at(5498);
    CHECK_INT(WORK->mode, SHOOTING_FLY);
    step();
    CHECK_INT(WORK->mode, SHOOTING_EVENT2);
    CHECK_PTR(STEP_OF(7), shooting_event2_step);
    CHECK_LOG("%s", "");
    for (i = 1; i <= 700; i++) {
        step();
        CHECK_LOG("pause off;");
        CHECK_INT(WORK->mode, i < 700 ? SHOOTING_EVENT2 : SHOOTING_AFTER);
    }
    view = 0;
    shooting_path_index = 1;
    step();
    CHECK_LOG("pause on;");
    CHECK_INT(WORK->mode, SHOOTING_SECOND);
    CHECK_INT(view, SHOOTING_FOV);
    CHECK_INT(spacing, 1);
    CHECK_INT(shooting_course_part, 2);
    CHECK_INT(shooting_path_index, 5500);
    CHECK_INT(made, 9);
}

TEST(act_2_ends_with_the_carrier)
{
    begin(ACT2);
    WORK->mode = SHOOTING_SECOND;
    shooting_path_index = 8998;
    spacing = 1;
    step();
    CHECK_INT(WORK->mode, SHOOTING_SECOND);
    CHECK_INT(carrier_arrived, 0);
    step();
    CHECK_INT(WORK->mode, SHOOTING_CLEAR);
    CHECK_INT(carrier_arrived, 1);
    CHECK_PTR(shooting_path, act2_end_path);
    CHECK_INT(shooting_path_count, 77);
    CHECK_INT(shooting_path_index, 15);
    CHECK_INT(spacing, 0);
    shooting_lives = 0.0F; /* the stage doesn't look at the lives here */
    step();
    CHECK_INT(view, DEFAULT_FOV);
    CHECK_INT(WORK->mode, SHOOTING_CLEAR);
    CHECK_INT(shooting_path_index, 15);
    carrier_arrived = -1;
    step();
    CHECK_LOG("circle 5 50 240;");
    CHECK_INT(mode, CAMERA_MODE_CHAOS_STINIT);
    CHECK_PTR(STEP_OF(7), score_step);
    CHECK_INT(WORK->mode, SHOOTING_SCORE);
    step();
    CHECK_LOG("pause off;");
    WORK->mode = SHOOTING_END;
    step();
    CHECK_LOG("destroy;");
}

TEST(act_2_ends_when_the_tornado_falls)
{
    static const int flying[2] = {SHOOTING_FLY, SHOOTING_SECOND};
    int i;

    begin(ACT2);
    for (i = 0; i < 2; i++) {
        shooting_path_index = 100;
        WORK->mode = flying[i];
        shooting_lives = 0.5F;
        step();
        CHECK_INT(WORK->mode, flying[i]);
        shooting_lives = 0.0F;
        step(); /* down at once, with no fall */
        CHECK_INT(WORK->mode, SHOOTING_DOWN);
        step();
        CHECK_INT(WORK->mode, SHOOTING_DOWN);
        CHECK_INT(shooting_path_index, 102);
    }
    WORK->mode = SHOOTING_FALL; /* nothing in act 2 enters it */
    shooting_path_index = 5498;
    step();
    CHECK_INT(WORK->mode, SHOOTING_FALL);
    step();
    CHECK_INT(WORK->mode, SHOOTING_DOWN);
}

TEST(act_2_takes_a_request)
{
    static const int flying[2] = {SHOOTING_FLY, SHOOTING_SECOND};
    int i;

    for (i = 0; i < 2; i++) {
        begin(ACT2);
        WORK->mode = flying[i];
        shooting_request = REQUEST_CLEAR; /* act 1's: it's dropped */
        step();
        CHECK_INT(WORK->mode, flying[i]);
        CHECK_INT(shooting_request, 0);
        shooting_request = REQUEST_EVENT2;
        step();
        CHECK_INT(WORK->mode, SHOOTING_EVENT2);
        CHECK_INT(WORK->timer, 700);
        CHECK_INT(shooting_request, 0);
        CHECK_PTR(STEP_OF(7), shooting_event2_step);
        CHECK_LOG("%s", i ? "" : "voice 390;");
    }
}

TEST(an_event_plays_in_three_modes)
{
    int i;

    for (i = 0; i <= SHOOTING_END; i++) {
        shooting_stage_mode = i;
        CHECK_INT(shooting_event_playing(), i == SHOOTING_SCORE ||
                                                i == SHOOTING_EVENT1 ||
                                                i == SHOOTING_EVENT2);
    }
}

TEST(the_acts_place_these_kinds)
{
    int i;

    CHECK_INT(shooting_object_list.count, 20);
    for (i = 0; i < 20; i++) {
        CHECK(shooting_object_list.kinds[i].step != NULL);
    }
    CHECK_PTR(shooting_object_list.kinds[0].step, ring_step);
    CHECK_PTR(shooting_object_list.kinds[19].step, reticle_step);
}
