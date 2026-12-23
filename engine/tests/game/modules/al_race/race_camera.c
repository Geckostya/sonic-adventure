/* modules/al_race/race_camera.c: the race's camera, mode by mode */
#include "check.h"

#include "al_race/race_camera.c"

#include "src/object/objects.h"

static struct race_game game;
static struct race_camera *const camera = &game.camera;
static struct camera_state state;
struct camera_state *const camera_state = &state;
static struct race_segment segments[17];
static NJS_POINT3 targets[20];
const struct race_course race_course = {5, NULL, NULL, segments, targets};
static struct task_work chao[2];
static PDS_PERIPHERAL pad;
static void (*override)(struct camera_view *view);
static int overrides, kind;
static struct sides_query found;
static Bool any_found;
static Float sampled;
static Bool on_path;

int racer_has_chao(struct racer *racer)
{
    return racer->work != NULL;
}

int racer_path_index(struct racer *racer)
{
    return racer->path_index;
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 as)
{
    CHECK_INT(adjust, 0);
    override = step;
    kind = as;
    overrides++;
}

void camera_restore(void)
{
    say("restore;");
}

Bool path_sample(struct path *path, struct path_sample *sample)
{
    sampled = sample->distance;
    place(&sample->pos, 7.0F, 8.0F, 9.0F);
    return on_path;
}

Bool polygon_find_sides(struct sides_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    memcpy(query->sides, found.sides, sizeof found.sides);
    return any_found;
}

/* a course whose points lie apart, and two racers with a Chao each */
static void begin(int mode)
{
    int i;

    world_begin();
    memset(&game, 0, sizeof game);
    memset(chao, 0, sizeof chao);
    memset(&camera_place, 0, sizeof camera_place);
    for (i = 0; i < 20; i++) {
        place(&targets[i], 1000.0F + i, 50.0F, 0.0F);
    }
    for (i = 0; i < 17; i++) {
        place(&segments[i].camera, 0.0F, 70.0F, 2000.0F + i);
    }
    for (i = 0; i < 2; i++) {
        game.racers[i].work = &chao[i];
        game.racers[i].path_index = 2;
    }
    place(&chao[0].pos, 100.0F, 0.0F, 0.0F);
    place(&chao[1].pos, 110.0F, 0.0F, 0.0F);
    per_info[0] = &pad;
    pad.on = 0;
    camera->mode = mode;
}

static void step(int count)
{
    while (count--) {
        race_camera_step(camera, &game);
    }
}

/* where the camera is drawn to: step once from rest at the origin, and take
 * the aim out of the one step's ease */
static NJS_POINT3 aim(void)
{
    NJS_POINT3 to;

    place(&camera_place.pos, 0.0F, 0.0F, 0.0F);
    place(&camera->speed, 0.0F, 0.0F, 0.0F);
    step(1);
    place(&to, camera_place.pos.x / 0.008F, camera_place.pos.y / 0.008F,
          camera_place.pos.z / 0.008F);
    return to;
}

TEST(a_camera_with_no_mode_places_nothing)
{
    static const int idle[3] = {RACE_CAMERA_NONE, RACE_CAMERA_NONE_2,
                                RACE_CAMERA_EDITOR};
    int i;

    for (i = 0; i < 3; i++) {
        begin(idle[i]);
        camera->flags = RACE_CAMERA_HEADING | RACE_CAMERA_OVERRIDE;
        step(1);
        CHECK_INT(overrides, 0);
        CHECK_INT(camera->flags, RACE_CAMERA_OVERRIDE);
        CHECK_INT(camera->previous, idle[i]);
        CHECK_INT(race_camera_get_mode(camera), idle[i]);
    }
    race_camera_reset(camera);
    CHECK_INT(camera->mode, RACE_CAMERA_NONE);
    CHECK_INT(camera->previous, RACE_CAMERA_NONE);
    CHECK_LOG("%s", "");
}

TEST(a_release_restores_only_an_override)
{
    begin(RACE_CAMERA_FRONT);
    race_camera_release(camera);
    CHECK_LOG("%s", "");
    step(1);
    fun_0cb88d2a(camera);
    CHECK_LOG("restore;");
    CHECK_INT(camera->flags, 0);
    CHECK_INT(camera->mode, RACE_CAMERA_FRONT);
    camera->flags = RACE_CAMERA_OVERRIDE;
    fun_0cb88d14(camera);
    CHECK_LOG("restore;");
    CHECK_INT(camera->mode, RACE_CAMERA_WATCH);
    CHECK_INT(camera->phase, 0);
}

TEST(the_set_editor_takes_the_camera_for_good)
{
    begin(RACE_CAMERA_FRONT);
    step(1);
    edit_mode = 1;
    step(1);
    CHECK_LOG("restore;");
    CHECK_INT(camera->mode, RACE_CAMERA_EDITOR);
    CHECK_INT(camera->phase, 0);
    step(1);
    CHECK_LOG("%s", "");
    edit_mode = 0;
    step(1);
    CHECK_INT(camera->mode, RACE_CAMERA_EDITOR);
}

TEST(the_camera_takes_its_place)
{
    place(&camera_place.pos, 1.0F, 2.0F, 3.0F);
    place(&camera_place.target, 4.0F, 5.0F, 6.0F);
    camera_place.ang.x = 7;
    camera_place.ang.y = 8;
    camera_place.ang.z = 9;
    camera_place.distance = 10.0F;
    race_camera_at_angles(NULL);
    CHECK_VEC(state.pos, 1.0F, 2.0F, 3.0F, 0.0F);
    CHECK_INT(state.ang_x, 7);
    CHECK_INT(state.ang_y, 8);
    CHECK_INT(state.ang_z, 9);
    CHECK_VEC(state.target, 0.0F, 0.0F, 0.0F, 0.0F);
    race_camera_look_at(NULL);
    CHECK_VEC(state.target, 4.0F, 5.0F, 6.0F, 0.0F);
    CHECK_INT(state.ang_z, 0);
    memset(&state, 0, sizeof state);
    fun_0cb889fa(NULL);
    CHECK_VEC(state.pos, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_VEC(state.target, 4.0F, 5.0F, 6.0F, 0.0F);
    CHECK_INT(state.ang_z, 9);
    CHECK_FLOAT(state.distance, 10.0F);
}

TEST(a_fixed_view_goes_by_the_race_s_kind)
{
    static const int views[7] = {1, 1, 2, 3, 1, 3, 3};
    int i;

    for (i = 0; i < 7; i++) {
        begin(RACE_CAMERA_COURSE_FIXED);
        game.kind = i;
        step(1);
        CHECK_FLOAT(camera_place.pos.x, race_camera_views[views[i]].pos.x);
        CHECK_INT(camera_place.ang.y, race_camera_views[views[i]].ang.y);
    }
    CHECK_PTR(override, race_camera_at_angles);
    CHECK_INT(kind, CAMERA_AT_ANGLES);
    CHECK_INT(camera->flags, RACE_CAMERA_OVERRIDE);
    begin(RACE_CAMERA_HALL_FIXED);
    overrides = 0;
    step(1);
    CHECK_VEC(camera_place.pos, 2088.0F, 38.0F, 0.0F, 0.0F);
    camera_place.pos.x = 5.0F;
    step(2);
    CHECK_FLOAT(camera_place.pos.x, 5.0F);
    CHECK_INT(overrides, 1);
}

TEST(a_follow_stands_round_its_racer)
{
    begin(RACE_CAMERA_BEHIND);
    step(1);
    CHECK_PTR(override, race_camera_look_at);
    CHECK_INT(kind, CAMERA_LOOK_AT);
    CHECK_VEC(camera_place.pos, 82.341F, 9.389F, 0.0F, 0.01F);
    CHECK_VEC(camera_place.target, 100.0F, 3.0F, 0.0F, 0.0F);
    begin(RACE_CAMERA_FRONT);
    chao[0].ang.y = 0x4000;
    step(1);
    CHECK_VEC(camera_place.pos, 100.0F, 9.389F, -17.659F, 0.01F);
    begin(RACE_CAMERA_FRONT_2);
    step(1);
    CHECK_VEC(camera_place.pos, 117.659F, 9.389F, 0.0F, 0.01F);
    step(5);
    CHECK_VEC(camera_place.pos, 117.659F, 9.389F, 0.0F, 0.01F);
    CHECK_INT(overrides, 3);
}

TEST(a_follow_s_side_goes_by_the_path)
{
    static const Float at[3][2] = {
        {-12.487F, -12.487F}, {-12.487F, 12.487F}, {-17.659F, 0.0F}};
    int i;

    for (i = 0; i < 3; i++) {
        begin(RACE_CAMERA_FOLLOW);
        game.racers[0].path_index = i;
        step(1);
        CHECK_NEAR(camera_place.pos.x, 100.0F + at[i][0], 0.01F);
        CHECK_NEAR(camera_place.pos.z, at[i][1], 0.01F);
    }
}

TEST(a_follow_turns_a_degree_a_step)
{
    begin(RACE_CAMERA_BEHIND);
    step(1);
    CHECK_INT(camera->state.follow.heading, NJM_DEG_ANG(180));
    race_camera_set_heading(camera, NJM_DEG_ANG(180) - 300);
    CHECK_INT(camera->flags & RACE_CAMERA_HEADING, RACE_CAMERA_HEADING);
    step(1);
    CHECK_INT(camera->state.follow.heading, NJM_DEG_ANG(180) - NJM_DEG_ANG(1));
    CHECK_INT(camera->flags & RACE_CAMERA_HEADING, 0);
    /* the next step turns back, and what is left within a degree is all
     * taken at once */
    step(1);
    CHECK_INT(camera->state.follow.heading, NJM_DEG_ANG(180));
    race_camera_set_heading(camera, NJM_DEG_ANG(180) + 100);
    step(1);
    CHECK_INT(camera->state.follow.heading, NJM_DEG_ANG(180) + 100);
    begin(RACE_CAMERA_FRONT);
    race_camera_set_heading(camera, 0x4000);
    step(1);
    CHECK_INT(camera->state.follow.heading, 0x4000);
}

TEST(a_follow_eases_from_a_watch)
{
    begin(RACE_CAMERA_BEHIND);
    camera->previous = RACE_CAMERA_WATCH;
    place(&camera_place.pos, 0.0F, 0.0F, 0.0F);
    step(1);
    CHECK_NEAR(camera_place.pos.x, 82.341F * 0.008F, 1e-3F);
    CHECK_NEAR(camera->speed.x, camera_place.pos.x, 1e-5F);
    step(1);
    CHECK_NEAR(camera_place.pos.x, 0.65873F + (0.65873F + 0.8168F) * 0.8F,
               2e-3F);
}

TEST(a_follow_with_no_chao_waits_at_the_origin)
{
    begin(RACE_CAMERA_BEHIND);
    game.racers[0].work = NULL;
    place(&camera_place.pos, 5.0F, 5.0F, 5.0F);
    step(3);
    CHECK_VEC(camera_place.pos, 0.0F, 0.0F, 0.0F, 0.0F);
    CHECK_INT(camera->phase, 1);
}

TEST(a_new_lane_moves_the_camera_only_when_far)
{
    /* near, and in the same segment */
    begin(RACE_CAMERA_BEHIND);
    step(1);
    game.lane = 1;
    step(1);
    CHECK(camera_place.pos.x < 90.0F);
    CHECK_INT(camera->state.follow.lane, 1);
    /* near, in another segment */
    game.lane = 0;
    game.racers[0].segment = 3;
    step(1);
    CHECK_VEC(camera_place.pos, 0.0F, 70.0F, 2003.0F, 0.0F);
    /* far, in the same */
    begin(RACE_CAMERA_BEHIND);
    step(1);
    chao[1].pos.x = 300.0F;
    game.racers[1].path_index = 0;
    game.lane = 1;
    step(1);
    CHECK_VEC(camera_place.pos, 1018.0F, 50.0F, 0.0F, 0.0F);
    game.racers[0].path_index = 1;
    game.lane = 0;
    step(1);
    CHECK_VEC(camera_place.pos, 1019.0F, 50.0F, 0.0F, 0.0F);
}

/* one wall at level on side, between a point at 0 and from */
static NJS_POINT3 walled(int side, Float level, Float x, Float z)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};
    NJS_POINT3 from;

    place(&from, x, 0.0F, z);
    memset(&found, 0, sizeof found);
    found.sides[side].found = TRUE;
    found.sides[side].level = level;
    world_count = 1;
    any_found = TRUE;
    camera->flags = RACE_CAMERA_WALLED;
    race_camera_avoid_walls(camera, &pos, &from);
    return pos;
}

TEST(a_wall_between_stops_the_camera)
{
    CHECK_FLOAT(walled(SIDE_PLUS_X, 10.0F, 20.0F, 0.0F).x, 11.5F);
    CHECK_INT(camera->flags, RACE_CAMERA_WALLED);
    CHECK_FLOAT(walled(SIDE_MINUS_X, -10.0F, -20.0F, 0.0F).x, -11.5F);
    CHECK_FLOAT(walled(SIDE_PLUS_Z, 10.0F, 0.0F, 20.0F).z, 11.5F);
    CHECK_FLOAT(walled(SIDE_MINUS_Z, -10.0F, 0.0F, -20.0F).z, -11.5F);
    CHECK_INT(camera->flags, RACE_CAMERA_WALLED);
    /* a wall past from, or on the other side, is no hindrance */
    CHECK_FLOAT(walled(SIDE_PLUS_X, 21.0F, 20.0F, 0.0F).x, 0.0F);
    CHECK_INT(camera->flags, 0);
    CHECK_FLOAT(walled(SIDE_MINUS_X, -10.0F, 20.0F, 0.0F).x, 0.0F);
    CHECK_FLOAT(walled(SIDE_MINUS_X, -21.0F, -20.0F, 0.0F).x, 0.0F);
    CHECK_FLOAT(walled(SIDE_PLUS_Z, 20.0F, 0.0F, 20.0F).z, 0.0F);
    CHECK_FLOAT(walled(SIDE_MINUS_Z, -20.0F, 0.0F, -20.0F).z, 0.0F);
    CHECK_INT(camera->flags, 0);
}

TEST(a_floor_above_the_camera_never_lifts_it)
{
    NJS_POINT3 pos = {0.0F, 0.0F, 0.0F};

    /* the test wants a normal steeper than 4551 */
    walled(SIDE_ABOVE, 5.0F, 0.0F, 0.0F);
    found.sides[SIDE_ABOVE].normal.y = 1.0F;
    race_camera_avoid_walls(camera, &pos, &pos);
    CHECK_FLOAT(camera_place.pos.y, 0.0F);
    found.sides[SIDE_ABOVE].normal.y = -1.0F;
    race_camera_avoid_walls(camera, &pos, &pos);
    CHECK_FLOAT(camera_place.pos.y, 0.0F);
    CHECK_INT(camera->flags, 0);
}

TEST(a_walled_follow_turns_behind)
{
    begin(RACE_CAMERA_FRONT);
    found.sides[SIDE_MINUS_X].found = TRUE;
    found.sides[SIDE_MINUS_X].level = 110.0F;
    any_found = TRUE;
    world_count = 1;
    step(1);
    CHECK_INT(camera->flags, RACE_CAMERA_OVERRIDE | RACE_CAMERA_WALLED);
    CHECK_NEAR(camera_place.pos.x, 117.659F - 9.159F * 0.008F, 2e-3F);
    CHECK_INT(camera->state.follow.heading, 0);
    step(1);
    CHECK_INT(camera->state.follow.heading, NJM_DEG_ANG(1));
    any_found = FALSE;
    step(1);
    CHECK_INT(camera->flags, RACE_CAMERA_OVERRIDE);
    step(1);
    CHECK_INT(camera->state.follow.heading, NJM_DEG_ANG(1));
    step(1);
    CHECK_INT(camera->state.follow.heading, 0);
}

TEST(a_watch_stands_at_the_course_s_points)
{
    begin(RACE_CAMERA_WATCH);
    game.racers[0].segment = 4;
    step(1);
    CHECK_PTR(override, race_camera_look_at);
    CHECK_VEC(camera_place.pos, 0.0F, 70.0F, 2004.0F, 0.0F);
    CHECK_VEC(camera_place.target, 100.0F, 0.0F, 0.0F, 0.0F);
    game.racers[0].path_index = 0;
    step(1);
    CHECK_FLOAT(camera_place.pos.x, 1018.0F);
    chao[0].pos.y = 20.0F;
    step(1);
    CHECK_FLOAT(camera_place.pos.z, 2004.0F);
    game.racers[0].path_index = 1;
    step(1);
    CHECK_FLOAT(camera_place.pos.x, 1019.0F);
}

TEST(a_watch_eases_within_a_segment)
{
    begin(RACE_CAMERA_WATCH);
    step(1);
    chao[0].pos.x = 200.0F;
    step(1);
    CHECK_NEAR(camera_place.target.x, 100.8F, 1e-3F);
    game.racers[0].segment = 1;
    step(1);
    CHECK_FLOAT(camera_place.target.x, 200.0F);
    fun_0cb89620(&chao[1].pos);
    CHECK_FLOAT(camera_place.target.x, 110.0F);
}

TEST(a_watch_with_no_chao_looks_along_the_path)
{
    begin(RACE_CAMERA_WATCH);
    game.racers[0].work = NULL;
    game.racers[0].distance = 55.0F;
    game.racers[0].segment = 2;
    on_path = TRUE;
    step(1);
    CHECK_FLOAT(sampled, 55.0F);
    CHECK_VEC(camera_place.target, 7.0F, 8.0F, 9.0F, 0.0F);
    game.racers[0].segment = 3;
    on_path = FALSE;
    step(1);
    CHECK_VEC(camera_place.target, 0.0F, 0.0F, 0.0F, 0.0F);
}

TEST(an_orbit_goes_round_its_point)
{
    struct race_camera_orbit orbit = {2.0F, 3.0F, 0, 0x4000, &targets[0]};

    begin(RACE_CAMERA_WATCH);
    race_camera_orbit(camera, &game, &orbit);
    CHECK_VEC(camera_place.pos, 1000.0F, 50.0F, 3.0F, 1e-3F);
    race_camera_orbit(camera, &game, &orbit);
    CHECK_VEC(camera_place.pos, 998.0F, 50.0F, 0.0F, 1e-3F);
    orbit.radius_z = 0.0F;
    race_camera_orbit(camera, &game, &orbit);
    race_camera_orbit(camera, &game, &orbit);
    CHECK_VEC(camera_place.pos, 1002.0F, 50.0F, 0.0F, 1e-3F);
}

/* the hall, with player 0 at x, z of its middle, and the camera placed */
static void hall(Float x, Float z)
{
    begin(RACE_CAMERA_HALL);
    place(&PLAYER(0)->pos, 2018.0F + x, 10.0F, z);
    player_work[0] = PLAYER(0);
    camera->angle = 99;
    camera->state.hall.at_edge = 1;
    step(1);
}

TEST(the_hall_s_camera_starts_beside_the_player)
{
    hall(0.0F, 0.0F);
    CHECK_VEC(camera_place.pos, 2058.0F, 32.0F, 0.0F, 1e-3F);
    CHECK_VEC(camera_place.target, 2018.0F, 17.0F, 0.0F, 0.0F);
    CHECK_INT(camera->state.hall.at_edge, 0);
    CHECK_INT(camera->angle, 0);
    CHECK_INT(overrides, 1);
    step(1);
    CHECK_VEC(camera_place.pos, 2058.0F, 32.0F, 0.0F, 1e-3F);
    player_work[0] = NULL;
    step(1);
    CHECK_LOG("restore;");
    CHECK_INT(camera->mode, RACE_CAMERA_NONE);
    CHECK_INT(camera->phase, 0);
}

TEST(the_triggers_turn_the_hall_s_camera)
{
    hall(0.0F, 0.0F);
    pad.on = PDD_DGT_TR;
    step(1);
    CHECK_INT(camera->angle, (int)(NJM_DEG_ANG(2) * HALL_TURN));
    pad.on = PDD_DGT_TL;
    step(1);
    CHECK(camera->angle >= -1 && camera->angle <= 1);
    pad.on = PDD_DGT_TL | PDD_DGT_TR;
    camera->angle = 0;
    step(1);
    CHECK_INT(camera->angle, 0);
    pad.on = PDD_DGT_TR;
    camera->state.hall.at_edge = 1;
    step(1);
    CHECK_INT(camera->angle, 0);
    CHECK_INT(camera->state.hall.at_edge, 0);
    step(1);
    CHECK(camera->angle > 0);
}

TEST(the_hall_s_edge_holds_the_camera)
{
    hall(60.0F, 30.0F);
    place(&camera_place.pos, 2050.0F, 33.0F, 0.0F);
    place(&camera->speed, 1.0F, 1.0F, 1.0F);
    step(1);
    CHECK_INT(camera->state.hall.at_edge, 1);
    CHECK_VEC(camera_place.pos, 2050.0F, 33.0F, 0.0F, 0.0F);
    CHECK(camera->angle < -1200 && camera->angle > -1400);
    /* the ellipse is narrower along z */
    hall(0.0F, 0.0F);
    camera->angle = 0x4000;
    PLAYER(0)->pos.z = -5.0F;
    step(1);
    CHECK_INT(camera->state.hall.at_edge, 0);
    PLAYER(0)->pos.z = -9.0F;
    camera->angle = 0x4000;
    step(1);
    CHECK_INT(camera->state.hall.at_edge, 1);
}

TEST(the_hall_keeps_the_camera_s_height)
{
    hall(0.0F, 0.0F);
    camera_place.pos.y = 60.0F;
    camera->speed.y = 3.0F;
    step(1);
    CHECK_FLOAT(camera_place.pos.y, 48.0F);
    CHECK_FLOAT(camera->speed.y, 0.0F);
    camera_place.pos.y = 4.0F;
    step(1);
    CHECK_FLOAT(camera_place.pos.y, 5.0F);
}

TEST(a_hall_camera_on_the_player_moves_off)
{
    hall(0.0F, 0.0F);
    camera_place.pos = camera_place.target;
    camera->angle = 500;
    step(1);
    CHECK_INT(camera->angle, 0);
    CHECK_NEAR(camera_place.pos.x, 2018.0F + 52.0F * 0.008F, 2e-3F);
    CHECK_NEAR(camera_place.pos.y, 17.0F + 16.0F * 0.008F, 2e-3F);
    hall(10.0F, 0.0F);
    camera_place.pos = camera_place.target;
    step(1);
    CHECK_NEAR(njAbs(camera->angle), 32768.0F, 2.0F);
    CHECK_NEAR(camera_place.pos.x, 2028.0F - 10.0F * 0.008F, 2e-3F);
}

TEST(an_ahead_camera_looks_back)
{
    NJS_POINT3 to;

    begin(RACE_CAMERA_AHEAD);
    game.racers[0].work = NULL;
    step(1);
    CHECK_INT(overrides, 0);
    game.racers[0].work = &chao[0];
    step(1);
    CHECK_INT(overrides, 1);
    CHECK_VEC(camera_place.pos, 119.021F, 6.18F, 0.0F, 0.01F);
    CHECK_VEC(camera_place.target, 100.0F, 3.0F, 0.0F, 1e-4F);
    chao[0].ang.y = 0x4000;
    to = aim();
    CHECK_VEC(to, 100.0F, 6.18F, -19.021F, 0.02F);
}

TEST(a_finish_holds_moves_and_circles)
{
    NJS_POINT3 to;

    begin(RACE_CAMERA_FINISH);
    place(&targets[16], 0.0F, 10.0F, 0.0F);
    place(&targets[17], 100.0F, 20.0F, 0.0F);
    game.standings.lanes[0] = 1;
    game.racers[1].work = NULL;
    step(1);
    CHECK_INT(overrides, 0);
    game.racers[1].work = &chao[1];
    step(36);
    CHECK_VEC(camera_place.pos, 0.0F, 10.0F, 0.0F, 1e-3F);
    CHECK_VEC(camera_place.target, 110.0F, 0.0F, 0.0F, 1e-3F);
    CHECK_INT(camera->state.finish.phase, FINISH_HOLD);
    step(1);
    CHECK_INT(camera->state.finish.phase, FINISH_HOLD_2);
    CHECK_FLOAT(camera->state.finish.timer, 0.0F);
    step(37);
    CHECK_INT(camera->state.finish.phase, FINISH_MOVE);
    camera->state.finish.timer = 0.5F;
    to = aim();
    CHECK_VEC(to, 50.43F, 15.04F, 0.0F, 0.02F);
    camera->state.finish.timer = 0.999F;
    step(1);
    CHECK_INT(camera->state.finish.phase, FINISH_CIRCLE);
    to = aim();
    CHECK_VEC(to, 100.0F, 20.0F, 0.0F, 0.02F);
    CHECK_INT(camera->state.finish.heading, NJM_DEG_ANG(1));
    camera->state.finish.heading = 0x4000;
    to = aim();
    CHECK_VEC(to, 94.0F, 20.0F, 6.0F, 0.02F);
}

TEST(a_free_camera_flies)
{
    begin(RACE_CAMERA_FREE);
    camera_place.ang.x = 5;
    step(1);
    CHECK_VEC(camera_place.pos, 2110.0F, 10.0F, 0.0F, 0.0F);
    CHECK_INT(camera_place.ang.x, 0);
    CHECK_LOG("print 2 FREE;");
    pad.x1 = 21;
    pad.y1 = -21;
    pad.on = PDD_DGT_TL;
    step(1);
    CHECK_VEC(camera_place.pos, 2111.0F, 11.0F, -1.0F, 1e-4F);
    pad.x1 = -20;
    pad.y1 = 20;
    pad.on = PDD_DGT_TR | PDD_DGT_TB;
    step(1);
    CHECK_VEC(camera_place.pos, 2111.0F, 9.0F, -1.0F, 1e-4F);
    pad.on = PDD_DGT_TB;
    pad.x1 = -21;
    pad.y1 = 21;
    step(1);
    CHECK_VEC(camera_place.pos, 2109.0F, 9.0F, 1.0F, 1e-4F);
    /* it moves along its own axes */
    camera_place.ang.y = 0x4000;
    pad.on = 0;
    pad.x1 = 127;
    pad.y1 = 0;
    step(1);
    CHECK_VEC(camera_place.pos, 2109.0F, 9.0F, 0.0F, 1e-3F);
}

TEST(a_free_camera_turns_by_the_d_pad)
{
    begin(RACE_CAMERA_FREE);
    pad.x1 = pad.y1 = 0;
    step(1);
    pad.on = PDD_DGT_KR | PDD_DGT_KU;
    step(1);
    CHECK_INT(camera_place.ang.y, -NJM_DEG_ANG(1.5));
    CHECK_INT(camera_place.ang.x, NJM_DEG_ANG(1.5));
    pad.on = PDD_DGT_KL | PDD_DGT_KD | PDD_DGT_TB;
    step(1);
    CHECK_INT(camera_place.ang.y, NJM_DEG_ANG(2.5) - NJM_DEG_ANG(1.5));
    CHECK_INT(camera_place.ang.x, NJM_DEG_ANG(1.5) - NJM_DEG_ANG(2.5));
    step(60);
    CHECK_INT(camera_place.ang.x, -NJM_DEG_ANG(89));
    pad.on = PDD_DGT_KU;
    step(200);
    CHECK_INT(camera_place.ang.x, NJM_DEG_ANG(89));
}

Uint16 stage_get_stage_act(void)
{
    return overrides > 50 ? 0x501 : 0x500 + ACT_HALL;
}

TEST(a_free_camera_on_the_course_starts_where_it_was)
{
    begin(RACE_CAMERA_FREE);
    overrides = 60;
    place(&camera_place.pos, 1.0F, 2.0F, 3.0F);
    pad.x1 = pad.y1 = 0;
    step(1);
    CHECK_VEC(camera_place.pos, 1.0F, 2.0F, 3.0F, 0.0F);
}

TEST(a_point_goes_from_the_camera_to_the_world)
{
    static struct task_work eye;
    NJS_POINT3 point = {1.0F, 2.0F, 3.0F};
    NJS_POINT3 out = {9.0F, 9.0F, 9.0F};

    camera_work = NULL;
    CHECK_INT(race_camera_to_world(&out, &point), 0);
    CHECK_FLOAT(out.x, 9.0F);
    camera_work = &eye;
    place(&eye.pos, 10.0F, 20.0F, 30.0F);
    eye.ang.y = 0x4000;
    eye.ang.z = 0x2000;
    CHECK_INT(race_camera_to_world(&out, &point), 1);
    CHECK_VEC(out, 13.0F, 22.0F, 29.0F, 1e-4F);
}
