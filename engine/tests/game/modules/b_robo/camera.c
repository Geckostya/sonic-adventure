/* modules/b_robo/camera.c: the camera of ZERO's fight: how fast each mode
 * turns to him, how far off and how high it stands, and its circle at the
 * end */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <string.h>

#include "b_robo/camera.c"

#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/reckon.h"

#define DEG(n) ((int)((n) * 182.0444F))

static struct camera_state state;
struct camera_state *const camera_state = &state;
static struct camera_view view;
static struct task_motion hero_motion;
static NJS_MATRIX stack[16];
static NJS_POINT3 zero;
static int amy, overrides;

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK_PTR(step, view_step);
    CHECK_INT(adjust, 0);
    CHECK_INT(type, CAMERA_LOOK_AT);
    overrides++;
}

int amy_get_action(int player)
{
    CHECK_INT(player, 0);
    return amy;
}

/* player 0 stands on the deck, and ZERO 100 off along x */
static void begin(int mode)
{
    fight_begin();
    memset(&state, 0, sizeof state);
    memset(&hero_motion, 0, sizeof hero_motion);
    njInitMatrix(stack, 16, 0);
    player_motion[0] = &hero_motion;
    hero.pos.x = 0.0F;
    hero.pos.y = DECK_FLOOR_Y;
    hero.pos.z = 30.0F; /* at which the camera stands at its nearest */
    zero.x = 100.0F;
    zero.y = 760.0F;
    zero.z = 30.0F;
    amy = overrides = 0;
    erobo_camera_start();
    erobo_camera_set_center(&zero);
    zero.z = 0.0F;
    view_heading = 0;
    erobo_camera_set_mode(mode);
}

static void step(int count)
{
    while (count-- > 0) {
        view_step(&view);
    }
}

TEST(it_starts_behind_player_0_facing_zero)
{
    begin(EROBO_CAMERA_SLOW);
    CHECK_INT(overrides, 1);
    zero.x = 0.0F;
    zero.z = 130.0F;
    erobo_camera_set_center(&zero);
    CHECK_INT(erobo_camera_get_heading(), 0x4000);
    CHECK_FLOAT(view_pos.z, 30.0F);
    zero.z = -1e4F;
    view_heading = 0;
    hero_motion.speed.x = 9.0F; /* too fast for the camera to turn */
    view_distance = 184.0F;
    step(1);
    CHECK_NEAR(state.target.x, 40.0F, 1e-3F);
    CHECK_NEAR(state.target.y, DECK_FLOOR_Y, 1e-3F);
    CHECK_NEAR(state.target.z, 30.0F, 1e-3F);
    CHECK_NEAR(state.pos.x, -184.0F, 1e-3F); /* 40, and 16 a unit of speed */
    CHECK_NEAR(state.pos.y, DECK_FLOOR_Y + 29.0F, 1e-3F);
}

TEST(each_mode_turns_at_its_own_pace)
{
    static const struct {
        int mode;
        Float speed;
        int to, turn; /* the way to him, and the step's turn */
    } cases[] = {
        {EROBO_CAMERA_TURN, 0.0F, 0x1000, 204},
        {EROBO_CAMERA_TURN, 0.0F, 0x4000, 546},
        {EROBO_CAMERA_TURN, 0.0F, -0x4000, -546},
        {EROBO_CAMERA_FAR, 9.0F, 0x4000, 546},
        {EROBO_CAMERA_SPEED, 0.0F, 0x4000, 364},
        {EROBO_CAMERA_SPEED, 0.5F, -0x4000, -273},
        {EROBO_CAMERA_SPEED, 9.0F, 0x4000, 182},
        {EROBO_CAMERA_SPEED, 0.0F, 0x1000, 204},
        {EROBO_CAMERA_SLOW, 0.0F, 0x4000, 273},
        {EROBO_CAMERA_SLOW, 0.0F, 0x400, 102},
        {EROBO_CAMERA_SLOW, 1.0F, -0x4000, -91},
        {EROBO_CAMERA_SLOW, 1.5F, 0x4000, 0},
        {EROBO_CAMERA_SLOW, 1.6F, 0x4000, 0},
    };
    int i;

    for (i = 0; i < 13; i++) {
        Float to = (Float)cases[i].to * 3.14159265F / 32768.0F;

        begin(cases[i].mode);
        zero.x = 100.0F * cosf(to);
        zero.z = 30.0F + (100.0F * sinf(to));
        hero_motion.speed.z = cases[i].speed;
        hero_motion.speed.y = 50.0F; /* only across counts */
        step(1);
        CHECK_NEAR(view_heading, cases[i].turn, 1.0F);
        CHECK_NEAR(erobo_camera_center_gap(), abs(cases[i].to - view_heading),
                   2.0F);
    }
}

TEST(a_coasting_camera_keeps_most_of_its_turn)
{
    begin(EROBO_CAMERA_COAST);
    view_turn = 100;
    step(1);
    CHECK_INT(view_heading, 98);
    step(1);
    CHECK_INT(view_heading, 98 + 96);
    step(100);
    CHECK_INT(view_turn, 0); /* whole angles run out */
}

TEST(it_stands_further_off_as_zero_lies_beyond)
{
    static const struct {
        Float dz, far;
    } cases[] = {{40.0F, 40.0F}, {30.0F, 40.0F},  {29.0F, 78.0F},
                 {20.0F, 60.0F}, {10.0F, 40.0F},  {9.0F, 40.1F},
                 {0.0F, 41.0F},  {-100.0F, 51.0F}};
    int i;

    for (i = 0; i < 8; i++) {
        begin(EROBO_CAMERA_COAST);
        zero.z = hero.pos.z - cases[i].dz;
        view_distance = 0.0F;
        step(1);
        CHECK_NEAR(view_distance, cases[i].far * 0.04F, 1e-4F);
        CHECK_NEAR(state.pos.x, -view_distance, 1e-3F);
    }
}

TEST(it_rises_with_player_0_and_stays_far_in_its_far_mode)
{
    static const struct {
        int mode;
        Float up, speed, far, high;
    } cases[] = {{EROBO_CAMERA_COAST, 0.0F, 0.0F, 40.0F, 29.0F},
                 {EROBO_CAMERA_COAST, 21.0F, 0.5F, 48.0F, 50.0F},
                 {EROBO_CAMERA_FAR, 0.0F, 1.0F, 60.0F, 60.0F},
                 {EROBO_CAMERA_FAR, 40.0F, 2.0F, 72.0F, 69.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(cases[i].mode);
        hero.pos.y += cases[i].up;
        hero_motion.speed.x = cases[i].speed;
        view_distance = view_height = 0.0F;
        step(1);
        CHECK_NEAR(view_distance, cases[i].far * 0.04F, 1e-3F);
        CHECK_NEAR(view_height, cases[i].high * 0.02F, 1e-3F);
    }
}

TEST(amys_hammer_jump_lifts_it_until_she_lands)
{
    begin(EROBO_CAMERA_COAST);
    amy = AMY_HAMMER_JUMPING;
    view_distance = view_height = 0.0F;
    step(1);
    CHECK_INT(view_lifted, TRUE);
    CHECK_NEAR(view_height, 0.58F, 1e-3F); /* from the next step on */
    view_distance = view_height = 0.0F;
    step(1);
    CHECK_NEAR(view_height, 11.7F, 1e-3F);
    CHECK_NEAR(view_distance, 1.8F, 1e-3F);
    amy = 0;
    step(1);
    CHECK_INT(view_lifted, TRUE);
    hero.flags |= PLAYER_ON_GROUND;
    view_height = 0.0F;
    step(1);
    CHECK_INT(view_lifted, FALSE);
    CHECK_NEAR(view_height, 11.7F, 1e-3F);
    view_height = 0.0F;
    step(1);
    CHECK_NEAR(view_height, 0.58F, 1e-3F);
}

TEST(a_lift_asked_of_it_comes_to_nothing)
{
    begin(EROBO_CAMERA_COAST);
    erobo_camera_set_lift(50.0F); /* the next step sets it back first */
    step(5);
    CHECK_NEAR(state.target.y, DECK_FLOOR_Y, 1e-3F);
    view_lift = 10.0F;
    step(1);
    CHECK_NEAR(state.target.y, DECK_FLOOR_Y + 9.8F, 1e-3F);
}

TEST(it_circles_zero_and_slows)
{
    int i;

    begin(EROBO_CAMERA_COAST);
    view_reach = 9.0F;
    erobo_camera_set_mode(EROBO_CAMERA_CIRCLE);
    view_distance = 40.0F;
    CHECK_FLOAT(view_reach, 0.0F);
    step(1);
    CHECK_INT(view_heading, 127);
    CHECK_FLOAT(state.target.x, 100.0F);
    CHECK_FLOAT(state.target.y, 760.0F);
    CHECK_FLOAT(state.pos.y, 765.0F);
    CHECK_NEAR(state.pos.x, 140.0F, 1e-2F);
    CHECK_NEAR(state.pos.z, 0.487F, 1e-2F);
    CHECK_NEAR(view_distance, 40.6F, 1e-3F);
    erobo_camera_set_reach(40.0F);
    step(1);
    CHECK_NEAR(view_distance, 40.6F + (59.4F * 0.03F), 1e-3F);
    CHECK_INT(view_heading, 254);
    erobo_camera_set_mode(EROBO_CAMERA_CIRCLE_OUT);
    CHECK_FLOAT(view_reach, 40.0F);
    step(1);
    CHECK_INT(view_heading, 381);
    CHECK_NEAR(view_circle_speed, 0.686F, 1e-5F);
    for (i = 0; i < 400; i++) {
        step(1);
    }
    CHECK(view_circle_speed < 0.001F);
    CHECK_NEAR(view_distance, 100.0F, 0.01F);
}
