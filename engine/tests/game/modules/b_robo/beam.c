/* modules/b_robo/beam.c: ZERO's laser: where it starts, how its aim drifts
 * after player 0, whether it reaches them, the trail it leaves, and the
 * scorches on the deck */
#include "check.h"

#include <math.h>
#include <ninja.h>
#include <string.h>

void draw_strip(NJS_POINT3COL *p, Int n, Uint32 attr);
#define njDrawTriangle3D draw_strip
#include "b_robo/beam.c"

#define OWN_TASK_KILL
#include "modules/b_chaos0/fight.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/reckon.h"

static NJS_POINT3 muzzle;
static NJS_VECTOR drive;
static Angle facing;
static Bool meets, leaves;
static NJS_POINT3 floor_at;
static Float cast_length;
static int lines, scorch_lines, strips, strip_count, strip_num, tried;

/* ---- the fakes ---------------------------------------------------------- */

Bool polygon_cast_ray(struct ray_query *query)
{
    CHECK_FLOAT(query->origin.x, muzzle.x);
    CHECK_NEAR(njScalor(&query->dir), 1.0F, 1e-5F);
    cast_length = query->length;
    query->hit = floor_at;
    return meets;
}

void njDrawLine3D(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_INT(n, 1);
    CHECK_INT((int)attr, NJD_TRANSPARENT);
    if (p == &scorch_line) {
        scorch_lines++;
    } else {
        CHECK_PTR(p, &beam_line);
        lines++;
    }
}

void draw_strip(NJS_POINT3COL *p, Int n, Uint32 attr)
{
    CHECK_PTR(p, &sweep_strip);
    CHECK_INT((int)attr, NJD_TRANSPARENT | NJD_FILL | NJD_DRAW_CONNECTED);
    strip_count = n;
    strip_num = p->num;
    strips++;
}

void njColorBlendingMode(Int target, Int mode)
{
    (void)target;
    (void)mode;
}

void present_untimed(int begin)
{
    CHECK(begin == TRUE || begin == FALSE);
}

Bool placement_try_leave(struct task *task)
{
    CHECK(task != NULL);
    tried++;
    return leaves;
}

/* ---- the setting -------------------------------------------------------- */

/* the laser's origin is 20 over the world's middle. it faces -x */
static void begin(void)
{
    fight_begin();
    children_begin();
    memset(&muzzle, 0, sizeof muzzle);
    memset(&drive, 0, sizeof drive);
    memset(&floor_at, 0, sizeof floor_at);
    muzzle.y = 20.0F;
    facing = 0;
    meets = leaves = FALSE;
    frame_step = 0;
    frame_redrawing = frame_later_draws = 0;
    beam_flags = 0;
    lines = scorch_lines = strips = strip_count = strip_num = tried = 0;
    roll_all(0.0F);
    erobo_beam_init(&muzzle, &drive, &facing);
}

static void step(int count)
{
    while (count-- > 0) {
        erobo_beam_step();
    }
}

static void fire(void)
{
    erobo_beam_set_mode(EROBO_BEAM_FIRE);
    step(1);
}

/* ---- the modes ---------------------------------------------------------- */

TEST(a_reset_laser_idles)
{
    begin();
    CHECK_PTR(beam_origin, &muzzle);
    CHECK_INT((int)sweep_colors[17].color, SWEEP_COLOR);
    step(1);
    CHECK_INT(beam_mode, EROBO_BEAM_IDLE);
    step(5);
    CHECK_INT(beam_mode, EROBO_BEAM_IDLE);
    erobo_beam_draw();
    CHECK_INT(lines + strips, 0);
    erobo_beam_detach();
    CHECK_PTR(beam_origin, NULL);
    step(1); /* idle, it needs none */
}

TEST(a_shot_starts_short_ahead_of_its_origin)
{
    static const struct {
        int facing;
        Float x, z;
    } cases[] = {{0, -2.0F, 0.0F},
                 {0x4000, 0.0F, -2.0F},
                 {0x8000, 2.0F, 0.0F},
                 {0xc000, 0.0F, 2.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin();
        facing = cases[i].facing;
        beam_segments[8].hit = TRUE;
        beam_flags = BEAM_REACHED | BEAM_BLOCKED;
        beam_drift.x = 1.0F;
        fire();
        CHECK_INT(beam_mode, EROBO_BEAM_ON);
        CHECK_NEAR(beam_aim.x, cases[i].x, 1e-3F);
        CHECK_NEAR(beam_aim.z, cases[i].z, 1e-3F);
        CHECK_FLOAT(beam_aim.y, 20.0F);
        CHECK_FLOAT(cast_length, 1.0F);
        CHECK_NEAR(beam_segments[0].to.x, cases[i].x * 0.5F, 1e-3F);
        CHECK_NEAR(beam_segments[0].to.z, cases[i].z * 0.5F, 1e-3F);
        CHECK_INT(beam_segments[8].hit, FALSE);
        CHECK_INT(beam_flags, 0);
        CHECK_FLOAT(beam_drift.x, 0.0F);
        CHECK_INT(beam_drawn, 0);
    }
}

TEST(it_grows_to_its_length_and_keeps_its_last_nine_segments)
{
    begin();
    fire();
    step(7);
    CHECK_INT(beam_newest, 7);
    CHECK_INT(beam_drawn, 7);
    step(2);
    CHECK_INT(beam_newest, 0);
    CHECK_INT(beam_drawn, 8);
    CHECK_FLOAT(cast_length, 10.0F);
    step(140);
    CHECK_FLOAT(cast_length, 150.0F);
    step(3);
    CHECK_FLOAT(cast_length, 150.0F);
}

TEST(a_stopped_laser_draws_its_trail_in)
{
    int i;

    begin();
    fire();
    step(3);
    erobo_beam_set_mode(EROBO_BEAM_STOP);
    for (i = 3; i > 0; i--) {
        CHECK_INT(beam_drawn, i);
        step(1);
        CHECK_INT(beam_mode, EROBO_BEAM_STOP);
    }
    step(1);
    CHECK_INT(beam_mode, EROBO_BEAM_IDLE);
    CHECK_INT(beam_drawn, 0);
}

/* ---- the aim ------------------------------------------------------------ */

TEST(the_drift_turns_to_player_0_now_and_then)
{
    static const struct {
        Float share;
        int wait;
    } cases[] = {{0.0F, 17}, {0.5F, 25}, {0.999F, 33}};
    int i;

    for (i = 0; i < 3; i++) {
        begin();
        fire();
        roll_all(cases[i].share);
        beam_aim.x = beam_aim.y = beam_aim.z = 0.0F;
        hero.pos.x = 3.0F;
        hero.pos.y = -5.0F; /* their middle is level with the aim */
        hero.pos.z = 4.0F;
        beam_track();
        CHECK_INT(beam_turn_timer, cases[i].wait);
        CHECK_NEAR(beam_drift.x, 0.6F, 1e-5F);
        CHECK_NEAR(beam_drift.y, 0.0F, 1e-5F);
        CHECK_NEAR(beam_drift.z, 0.8F, 1e-5F);
        CHECK_NEAR(beam_aim.z, 0.8F, 1e-5F);
        beam_track();
        CHECK_INT(beam_turn_timer, cases[i].wait - 1);
    }
}

TEST(an_aim_on_player_0_stops_drifting)
{
    static const struct {
        Float off;
        Bool drifts;
    } cases[] = {{0.09F, FALSE}, {0.11F, TRUE}};
    int i;

    for (i = 0; i < 2; i++) {
        begin();
        fire();
        beam_aim.x = beam_aim.y = beam_aim.z = 0.0F;
        hero.pos.x = cases[i].off;
        hero.pos.y = -5.0F;
        beam_turn_timer = 1;
        beam_drift.z = 0.5F;
        beam_track();
        CHECK_NEAR(beam_drift.x, cases[i].drifts ? 1.0F : 0.0F, 1e-4F);
        CHECK_FLOAT(beam_drift.z, 0.0F);
    }
}

TEST(between_turns_the_drift_leans_after_player_0)
{
    begin();
    fire();
    beam_aim.x = beam_aim.y = beam_aim.z = 0.0F;
    hero.pos.x = 100.0F;
    hero.pos.y = -100.0F;
    hero.pos.z = 0.0F; /* level, so it leans back */
    drive.y = 3.0F;
    beam_turn_timer = 100;
    beam_track();
    CHECK_NEAR(beam_drift.x, 0.01F, 1e-6F);
    CHECK_NEAR(beam_drift.y, -0.01F, 1e-6F);
    CHECK_NEAR(beam_drift.z, -0.01F, 1e-6F);
    CHECK_NEAR(beam_aim.y, 2.99F, 1e-5F); /* his own push too */
    beam_drift.x = 0.995F;
    beam_drift.y = -0.995F;
    beam_drift.z = -0.995F;
    beam_track();
    CHECK_FLOAT(beam_drift.x, 1.0F);
    CHECK_FLOAT(beam_drift.y, -1.0F);
}

/* ---- the reach ---------------------------------------------------------- */

TEST(it_reaches_whom_it_passes_near)
{
    static const struct {
        Float x, y;
        Bool reached;
    } cases[] = {{48.0F, 3.9F, TRUE},   {48.0F, 4.1F, FALSE},
                 {48.0F, -4.1F, FALSE}, {-3.9F, 0.0F, TRUE},
                 {-4.1F, 0.0F, FALSE},  {99.9F, 0.0F, TRUE},
                 {100.1F, 0.0F, FALSE}};
    int i;

    for (i = 0; i < 7; i++) {
        begin();
        muzzle.y = 0.0F;
        beam_aim = muzzle;
        beam_aim.x = 100.0F; /* it tests as far as its aim */
        beam_dir.x = 1.0F;
        beam_dir.y = beam_dir.z = 0.0F;
        hero.pos.x = cases[i].x;
        hero.pos.y = cases[i].y - 5.0F;
        CHECK_INT(erobo_beam_reached(), cases[i].reached);
        hero.pos.z = 1000.0F;
        CHECK_INT(erobo_beam_reached(), cases[i].reached); /* and stays so */
    }
    begin();
    beam_aim = muzzle; /* no length reaches nobody */
    hero.pos = muzzle;
    hero.pos.y -= 5.0F;
    CHECK(!erobo_beam_reached());
}

TEST(a_blocked_laser_reaches_nobody_until_it_fires_again)
{
    begin();
    fire();
    hero.pos = muzzle;
    hero.pos.y -= 5.0F;
    beam_flags = BEAM_REACHED;
    erobo_beam_block();
    CHECK(!erobo_beam_reached());
    fire();
    CHECK(erobo_beam_reached());
}

/* ---- the segments ------------------------------------------------------- */

TEST(only_a_deck_hit_shortens_it_and_two_scorch)
{
    begin();
    meets = TRUE;
    floor_at.x = -7.0F;
    floor_at.y = DECK_FLOOR_Y;
    fire();
    CHECK_INT(beam_segments[0].hit, FALSE); /* never a shot's first */
    CHECK_NEAR(beam_segments[0].to.x, -1.0F, 1e-3F);
    step(1);
    CHECK_INT(beam_segments[1].hit, TRUE);
    CHECK_FLOAT(beam_segments[1].to.x, -7.0F);
    CHECK_INT(made, 0);
    floor_at.x = -8.0F;
    step(1);
    CHECK_INT(made, 1);
    CHECK_FLOAT(CHILD(0)->pos.x, -7.0F);
    CHECK_FLOAT(CHILD(0)->scl.x, -8.0F);
    CHECK_PTR(children[0].task.draw, scorch_draw);
    floor_at.y = DECK_FLOOR_Y + 0.5F; /* a wall, which it goes through */
    step(1);
    CHECK_INT(beam_segments[3].hit, FALSE);
    CHECK_NEAR(njDistanceP2P(&muzzle, &beam_segments[3].to), 4.0F, 1e-3F);
    floor_at.y = DECK_FLOOR_Y;
    step(1);
    CHECK_INT(made, 1);
    step(4); /* on round the ring */
    CHECK_INT(beam_newest, 8);
    CHECK_INT(made, 5);
    step(1);
    CHECK_INT(beam_newest, 0);
    CHECK_INT(made, 6);
    no_tasks = TRUE;
    step(1);
    CHECK_INT(made, 6);
}

/* ---- the drawing -------------------------------------------------------- */

TEST(it_draws_a_line_and_a_fading_strip)
{
    begin();
    fire();
    erobo_beam_draw();
    CHECK_INT(lines, 1);
    CHECK_INT(strips, 0);
    CHECK_FLOAT(beam_points[0].y, 20.0F);
    CHECK_NEAR(beam_points[1].x, -1.0F, 1e-3F);
    step(2);
    erobo_beam_draw();
    CHECK_INT(lines, 2);
    CHECK_INT(strips, 1);
    CHECK_INT(strip_count, 4);
    CHECK_INT(strip_num, 6);
    CHECK_FLOAT(sweep_points[1].x, beam_segments[2].to.x);
    CHECK_FLOAT(sweep_points[3].x, beam_segments[1].to.x);
    CHECK_FLOAT(sweep_points[5].x, beam_segments[0].to.x);
    /* a short trail is faint already */
    CHECK_INT(sweep_colors[1].argb.a, 25);
    CHECK_INT(sweep_colors[3].argb.a, 0);
    CHECK_INT(sweep_colors[0].argb.a, 0);
    step(8);
    CHECK_INT(beam_newest, 1);
    erobo_beam_draw();
    CHECK_INT(strip_count, 16);
    CHECK_INT(sweep_colors[1].argb.a, 175);
    CHECK_INT(sweep_colors[13].argb.a, 25);
    CHECK_INT(sweep_colors[17].argb.a, 0);
    CHECK_FLOAT(sweep_points[5].x, beam_segments[8].to.x);
    erobo_beam_set_mode(EROBO_BEAM_STOP);
    erobo_beam_draw();
    CHECK_INT(lines, 3); /* the strip alone */
    CHECK_INT(strips, 3);
    frame_step = 1;
    erobo_beam_draw();
    CHECK_INT(strips, 3);
}

/* ---- the scorch --------------------------------------------------------- */

TEST(a_scorch_fades_in_forty_five_steps)
{
    NJS_POINT3 from = {1.0F, 2.0F, 3.0F}, to = {4.0F, 5.0F, 6.0F};
    int i;

    begin();
    scorch_create(&from, &to);
    children[0].task.draw(&children[0].task);
    CHECK_INT(scorch_colors[0].argb.a, 255);
    CHECK_NEAR(scorch_colors[1].argb.a, 249, 1.0F);
    CHECK_FLOAT(scorch_points[0].z, 3.0F);
    CHECK_FLOAT(scorch_points[1].x, 4.0F);
    CHECK_INT(tried, 1);
    for (i = 1; i < 45; i++) {
        STEP_CHILD(0);
        CHECK_INT(killed, 0);
        CHECK_INT(scorch_lines, 1 + i);
        CHECK_INT(tried, 1 + (2 * i)); /* its draw and its step both try */
    }
    CHECK_NEAR(scorch_colors[0].argb.a, 5, 1.0F);
    CHECK_NEAR(scorch_colors[1].argb.a, 0, 1.0F);
    STEP_CHILD(0);
    CHECK_INT(killed, 1);
    CHECK_INT(scorch_lines, 45);
}

TEST(a_scorch_draws_once_a_picture)
{
    static const struct {
        int step, redrawing, later;
        Bool draws;
    } cases[] = {{0, 0, 0, TRUE},  {1, 0, 0, FALSE}, {1, 0, 1, TRUE},
                 {2, 0, 1, FALSE}, {0, 1, 0, TRUE},  {0, 1, 1, FALSE}};
    NJS_POINT3 point = {0.0F, 0.0F, 0.0F};
    int i;

    for (i = 0; i < 6; i++) {
        begin();
        scorch_create(&point, &point);
        frame_step = cases[i].step;
        frame_redrawing = cases[i].redrawing;
        frame_later_draws = cases[i].later;
        scorch_draw(&children[0].task);
        CHECK_INT(scorch_lines, cases[i].draws);
        CHECK_INT(tried, cases[i].draws && cases[i].step == 0);
    }
}
