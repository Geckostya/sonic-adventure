/* modules/shooting/camera.c: the cameras of the sky chase */
#include "check.h"

#include "shooting/camera.c"

#include "src/object/objects.h"

static struct camera_state state;
struct camera_state *const camera_state = &state;
static NJS_POINT3 path[200];

void camera_set_mode(Sint16 mode, Uint8 adjust)
{
    CHECK_INT(adjust, CAMERA_ADJUST_SLOW);
    say("mode %d;", mode);
}

/* a path along z, 10 to a point, of 100 points */
static void begin(int point)
{
    int i;

    world_begin();
    for (i = 0; i < 200; i++) {
        place(&path[i], 0.0F, 5.0F, 10.0F * i);
    }
    shooting_path = path;
    shooting_path_count = 100;
    shooting_path_index = point;
    memset(&shooting_flight, 0, sizeof shooting_flight);
    memset(&state, 0, sizeof state);
    place(&PLAYER(0)->pos, 1.0F, 2.0F, 3.0F);
    memset(&PLAYER(0)->ang, 0, sizeof PLAYER(0)->ang);
}

TEST(it_watches_from_where_it_started)
{
    begin(50);
    shooting_camera_start();
    CHECK_LOG("mode %d;", CAMERA_MODE_LEAVE);
    shooting_path_index = 90;
    shooting_camera_watch(NULL);
    CHECK_VEC(state.pos, 0.0F, 5.0F, 400.0F, 0.0F);
    CHECK_VEC(state.target, 1.0F, 2.0F, 3.0F, 0.0F);
}

TEST(it_looks_back)
{
    begin(50);
    shooting_camera_look_back(NULL);
    CHECK_VEC(state.pos, 0.0F, 5.0F, 570.0F, 0.0F);
    CHECK_VEC(state.target, 0.0F, 5.0F, 350.0F, 0.0F);
    CHECK_FLOAT(state.distance, 80.0F);
    shooting_path_index = 92;
    shooting_camera_look_back(NULL);
    CHECK_VEC(state.pos, 0.0F, 5.0F, 990.0F, 0.0F);
    shooting_path_index = 93; /* past the end it goes to the start */
    shooting_camera_look_back(NULL);
    CHECK_VEC(state.pos, 0.0F, 5.0F, 0.0F, 0.0F);
    CHECK_VEC(state.target, 0.0F, 5.0F, 780.0F, 0.0F);
    shooting_path_index = 115;
    shooting_camera_look_back(NULL);
    CHECK_VEC(state.target, 0.0F, 5.0F, 0.0F, 0.0F);
}

TEST(it_follows)
{
    begin(50);
    shooting_camera_ang_z = 0x123;
    shooting_camera_follow(NULL);
    CHECK_VEC(state.pos, 0.0F, 5.0F, 400.0F, 0.0F);
    CHECK_VEC(state.target, 0.0F, 5.0F, 650.0F, 0.0F);
    CHECK_FLOAT(state.distance, 80.0F);
    CHECK_INT(state.ang_z, 0x123);
    /* half the tornado's offset moves the target, turned as it is */
    place(&shooting_flight.offset, 0.0F, 8.0F, 40.0F);
    PLAYER(0)->ang.y = 0x4000;
    shooting_camera_follow(NULL);
    CHECK_VEC(state.target, 20.0F, 9.0F, 650.0F, 1e-3F);
    PLAYER(0)->ang.y = 0;
    shooting_flight.ang.y = 0x4000;
    shooting_camera_follow(NULL);
    CHECK_VEC(state.target, 20.0F, 9.0F, 650.0F, 1e-3F);
    CHECK_VEC(state.pos, 0.0F, 5.0F, 400.0F, 0.0F);
    shooting_camera_offset_x = 1.0F;
    shooting_camera_offset_y = 2.0F;
    shooting_camera_offset_z = 3.0F;
    shooting_camera_follow(NULL);
    CHECK_VEC(state.pos, 1.0F, 7.0F, 403.0F, 0.0F);
    CHECK_POPPED();
}

TEST(it_follows_at_the_path_s_ends)
{
    begin(9);
    shooting_camera_follow(NULL);
    CHECK_FLOAT(state.pos.z, 0.0F);
    shooting_path_index = 84;
    shooting_camera_follow(NULL);
    CHECK_FLOAT(state.target.z, 990.0F);
    shooting_path_index = 85;
    shooting_camera_follow(NULL);
    CHECK_FLOAT(state.target.z, 0.0F);
    CHECK_FLOAT(state.pos.z, 750.0F);
    shooting_path_index = 109;
    shooting_camera_follow(NULL);
    CHECK_FLOAT(state.pos.z, 990.0F);
    shooting_path_index = 110;
    shooting_camera_follow(NULL);
    CHECK_FLOAT(state.pos.z, 0.0F);
}

TEST(its_target_can_be_nearer)
{
    static const int ahead[4] = {100, 50, 50, 100};
    static const int spacing[4] = {0, 1, 2, 0};
    int i;

    begin(50);
    for (i = 0; i < 4; i++) {
        shooting_camera_set_spacing(spacing[i]);
        shooting_camera_follow(NULL);
        CHECK_FLOAT(state.target.z, 500.0F + ahead[i]);
        CHECK_FLOAT(state.pos.z, 400.0F);
    }
}

TEST(it_swings_half_round)
{
    int i, steps;

    begin(0);
    WORK->ang.y = 0x4000;
    shooting_camera_swing_start(WORK, 7.0F, 100.0F, 60);
    CHECK_INT(stub_calls("pad_disable"), 1);
    CHECK_VEC(state.target, 10.0F, 27.0F, 30.0F, 0.0F);
    CHECK_INT(state.ang_y, 0xc000);
    CHECK_INT(state.ang_x | state.ang_z, 0);
    /* before the work's face, at four times the distance */
    CHECK_VEC(state.pos, 10.0F - 400.0F, 27.0F, 30.0F, 0.05F);
    WORK->pos.x = 1010.0F;
    for (i = 1; i < 120; i++) {
        shooting_camera_swing(NULL);
        CHECK_VEC(state.pos, 1010.0F - 400.0F + (2.5F * i), 27.0F, 30.0F,
                  0.05F);
        CHECK_INT(swing_phase, SWING_CLOSING);
    }
    for (steps = 0; swing_phase == SWING_CLOSING; steps++) {
        shooting_camera_swing(NULL);
    }
    CHECK_NEAR(steps, 1, 1.0F);
    for (steps = 0; swing_phase == SWING_TURNING; steps++) {
        CHECK_INT(swing_done, FALSE);
        shooting_camera_swing(NULL);
        CHECK_NEAR(state.ang_y, 0xc000 + (546 * (steps + 1)), 0.0F);
    }
    CHECK_INT(steps, 61); /* the turn is cut to 546, so one more */
    CHECK_INT(swing_done, TRUE);
    CHECK_VEC(state.pos, 1110.0F, 27.0F, 30.0F, 6.0F);
    WORK->pos.x = 0.0F;
    WORK->pos.y = 100.0F;
    shooting_camera_swing(NULL); /* it stays with the work */
    CHECK_VEC(state.target, 0.0F, 107.0F, 30.0F, 0.0F);
    CHECK_INT(state.ang_y, 0xc000 + (546 * 61));
    CHECK_VEC(state.pos, 100.0F, 107.0F, 30.0F, 6.0F);
    CHECK_POPPED();
}
