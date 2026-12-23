/* modules/stg06/sky_deck.c: the stage's acts, how the deck sinks, rises and
 * tilts, the fog, the sky and its clouds, the draft on player 0 and the ways
 * to the next act. the set pieces are in sky_deck_pieces.c and the trails in
 * sky_deck_trails.c */
#include "check.h"

#include "stg06/sky_deck.c"

#include "modules/stg06/deck.h"

static NJS_COLOR cloud_uvs[4];
static NJS_MESHSET cloud_meshsets[1] = {{.vertuv = cloud_uvs}};
static NJS_MODEL cloud_model = {.meshsets = cloud_meshsets};
NJS_OBJECT dat_0c9ff65c = {.model = &cloud_model};
NJS_OBJECT dat_0ca01a90 = {.model = &cloud_model};

static Angle gravity_pitch, gravity_roll;
static int tilts, gusts;

void stream_reset(void)
{
    say("quiet;");
}

void stream_destroy(void)
{
    say("silence;");
}

void stream_request_music(int music)
{
    say("music %d;", music);
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(id, -1);
    CHECK_INT(priority, 8);
    CHECK_INT(volume, 0);
    say("hum %d;", se);
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    CHECK_INT(id, 65);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 0);
    CHECK_INT(updates, 180);
    say("engine %d;", se);
    return 0;
}

Bool light_read_disc(const char *name, void *dest)
{
    CHECK(dest != NULL);
    say("%s;", name);
    return TRUE;
}

/* the real two reach for the port's renderer */
void njFogEnable(void)
{
}

void njFogDisable(void)
{
}

static Float fog_from, fog_to;

void njGenerateFogTable3(NJS_FOG_TABLE fog, Float n, Float f)
{
    CHECK_PTR(fog, sky_deck_fog_table);
    fog_from = n;
    fog_to = f;
}

void collapse_reset(void)
{
    say("collapse;");
}

void world_tilt_gravity(Angle ang_x, Angle ang_z)
{
    gravity_pitch = ang_x;
    gravity_roll = ang_z;
    tilts++;
}

void sky_deck_wind_gust_set(struct task *task)
{
    CHECK(task != NULL);
    gusts++;
}

void sky_deck_wind_gust_remove(struct task *task)
{
    CHECK(task != NULL);
    say("lull;");
}

void world_change_act(Sint16 by)
{
    say("world %d;", by);
}

void placement_change_act(Sint16 change)
{
    say("set %d;", change);
}

void camera_change_act(Sint16 by)
{
    say("camera %d;", by);
}

void stage_change_act(Sint16 by)
{
    say("stage %d;", by);
}

void stage_place_player(struct task_work *work)
{
    CHECK_PTR(work, &hero);
    say("place;");
}

#define CHANGES "world 1;set 1;camera 1;stage 1;place;"

static void begin(int in_act)
{
    deck_begin();
    act = in_act;
    sky_deck_reset(in_act);
    draft_reset();
    sky_deck_timeline_steps = 0;
    tilts = gusts = 0;
    sky_deck_palettes_held = 0;
    light_editor_mode = EDIT_OFF;
}

/* ---- the acts ------------------------------------------------------------ */

TEST(the_first_act_begins)
{
    struct task *task;
    int i;

    begin(0);
    task = place(sky_deck_step, 0.0F, 0.0F, 0.0F);
    task->step(task);
    CHECK_LOG("PL_60B.BIN;PL_61B.BIN;hum 960;");
    CHECK_PTR(sky_deck_work, task->work);
    CHECK_INT(made, 3); /* itself, the music and the wind */
    CHECK_PTR(children[2].task.step, sky_deck_wind_step);
    CHECK_INT(sky_deck_fog_color, 0xffffffff);
    CHECK_FLOAT(sky_deck_fog_near, -1250.0F);
    for (i = 0; i < MUSIC_DELAY; i++) {
        task->step(task);
    }
    CHECK_LOG("");
    task->step(task);
    CHECK(strstr(fight_log, "quiet;music ") != NULL);
    CHECK_INT(CHILD(1)->mode, MUSIC_SKYDECK1);
    CHECK_INT(destroyed, 1);
    CHECK_INT(made, 3);
    task->work->mode = SKY_DECK_END;
    task->step(task);
    CHECK_PTR(sky_deck_work, NULL);
}

TEST(each_later_act_begins_as_it_comes)
{
    struct task *task;

    begin(0);
    task = place(sky_deck_step, 0.0F, 0.0F, 0.0F);
    task->step(task);
    fight_log[0] = 0;
    act = 1;
    sky_deck_rise = 300.0F;
    trail_life[3] = 9;
    trail_volumes[3].kind = TRAIL_BALL;
    task->step(task);
    CHECK_LOG("hum 960;collapse;");
    CHECK_INT(made, 5);
    CHECK_INT(CHILD(3)->mode, MUSIC_SKYDECK1);
    CHECK_PTR(children[4].task.step, collapse_step);
    CHECK_FLOAT(sky_deck_rise, 0.0F);
    CHECK_INT(trail_life[3], -1);
    CHECK_INT(trail_volumes[3].kind, -1);
    switches[0] = TRUE;
    act = 2;
    task->step(task);
    CHECK_LOG("hum 960;switch 0 0;");
    CHECK_INT(CHILD(5)->mode, MUSIC_SKYDECK2);
    act = 3; /* no such act */
    task->step(task);
    CHECK_LOG("");
    CHECK_INT(made, 6);
}

/* ---- how the deck sinks and rises ---------------------------------------- */

/* act's clock at time, and one more step */
static void turn_at(int in_act, int time)
{
    sky_deck_clock = (time * TURN_UNIT) - 1;
    sky_deck_move(in_act);
}

TEST(the_deck_turns_by_the_clock)
{
    int i, in_act;
    int *turns;

    for (in_act = 0; in_act < 2; in_act++) {
        turns = in_act ? sky_deck_turns_act1 : sky_deck_turns_act0;
        begin(in_act);
        for (i = 0; turns[i] > 0; i++) {
            turn_at(in_act, turns[i]);
            CHECK_INT(sky_deck_phase, i % 2 ? SKY_SINKS : SKY_RISES);
            CHECK_LOG(i % 2 ? "engine 167;" : "engine 958;");
            sky_deck_move(in_act); /* once a turn */
            CHECK_LOG("");
        }
        CHECK_INT(i, 8);
        sky_deck_clock = CLOCK_WRAP;
        sky_deck_move(in_act);
        CHECK_INT(sky_deck_clock, 0);
    }
}

TEST(aft_in_the_second_act_the_turns_sound_louder)
{
    begin(1);
    hero.pos.z = 1.0F;
    turn_at(1, 10);
    CHECK_LOG("engine 958;sound bd;");
    turn_at(1, 25);
    CHECK_LOG("engine 167;sound be;");
    begin(0);
    hero.pos.z = 1.0F;
    turn_at(0, 20);
    CHECK_LOG("engine 958;");
}

TEST(a_rise_lifts_the_sky_and_banks_the_deck)
{
    int steps;

    begin(0);
    turn_at(0, 20);
    CHECK_FLOAT(sky_deck_rise, RISE_SPEED);
    for (steps = 1; sky_deck_rise < RISE_MOST; steps++) {
        sky_deck_move(0);
        CHECK_NEAR(sky_deck_sky_lift, sky_deck_rise + LIFT_BASE, BOB + 0.01F);
    }
    CHECK_INT(steps, 584); /* 700 / 1.2 */
    CHECK_INT(sky_deck_swing, 0xc000 + 64);
    CHECK_NEAR((Sint16)sky_deck_roll, -(int)SWAY, 2);
    sky_deck_move(0);
    CHECK_INT(sky_deck_swing, 0xc000 + 128); /* and sways on */
    turn_at(0, 30);
    CHECK_FLOAT(sky_deck_rise, RISE_MOST - RISE_SPEED);
    for (steps = 0; sky_deck_rise > 0.0F; steps++) {
        sky_deck_move(0);
        CHECK(steps < 1000);
    }
    CHECK_NEAR((Sint16)sky_deck_roll, (int)SWAY, 2);
    CHECK_INT(gravity_roll, sky_deck_roll);
}

TEST(the_second_acts_timeline_goes_round)
{
    static const struct {
        int step;
        Float rate, value;
    } rows[] = {
        {300, 0.0F, 0.0F},   {301, 1.0F, 100.0F},  {450, 1.0F, 100.0F},
        {451, 2.0F, 200.0F}, {751, 4.0F, 400.0F},  {900, 3.0F, 300.0F},
        {901, 2.0F, 200.0F}, {1350, 2.0F, 200.0F}, {1351, 0.0F, 0.0F},
    };
    size_t i;

    begin(1);
    for (i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        while (sky_deck_timeline_steps < rows[i].step) {
            sky_deck_move(1);
        }
        CHECK_FLOAT(sky_deck_timeline_rate, rows[i].rate);
        CHECK_FLOAT(sky_deck_timeline_value, rows[i].value);
    }
    dat_0caf373c.x = 1.0F;
    sky_deck_move(1);
    CHECK_FLOAT(dat_0caf373c.x, 0.95F);
    while (sky_deck_timeline_steps != 0) {
        sky_deck_move(1);
        CHECK(sky_deck_timeline_steps <= 1500);
    }
    begin(0);
    sky_deck_move(0);
    CHECK_INT(sky_deck_timeline_steps, 0);
}

/* ---- how the third act tilts --------------------------------------------- */

TEST(the_tilt_has_its_limits)
{
    static const Angle tilts_in_out[][4] = {
        {0, 0, 0, 0},
        {PITCH_MAX, ROLL_MAX, PITCH_MAX, ROLL_MAX},
        {PITCH_MAX + 1, ROLL_MAX + 1, PITCH_MAX, ROLL_MAX},
        {0x7fff, 0x7fff, PITCH_MAX, ROLL_MAX},
        {0x8000, 0x8000, 0x8000, 0x8000}, /* right over is in neither */
        {0x8001, 0x8001, PITCH_MIN, ROLL_MIN},
        {PITCH_MIN - 1, ROLL_MIN - 1, PITCH_MIN, ROLL_MIN},
        {PITCH_MIN, ROLL_MIN, PITCH_MIN, ROLL_MIN},
        {-1, 0x10002, 0xffff, 2},
    };
    size_t i;

    begin(2);
    for (i = 0; i < sizeof tilts_in_out / sizeof tilts_in_out[0]; i++) {
        sky_deck_pitch = tilts_in_out[i][0];
        sky_deck_roll = tilts_in_out[i][1];
        sky_deck_tilt();
        CHECK_INT(gravity_pitch, tilts_in_out[i][2]);
        CHECK_INT(gravity_roll, tilts_in_out[i][3]);
    }
}

TEST(the_third_act_tilts_by_player_0s_place)
{
    static const struct {
        int phase;
        Float x;
        Angle pitch;
        int next;
        Angle next_pitch, next_roll;
    } steps[] = {
        {TILT_LOW, -501.0F, 0, TILT_LOW, 0xfff0, 0},
        {TILT_LOW, -499.0F, 0, TILT_ROCK_HIGH, 0xfff0, 0},
        {TILT_ROCK_HIGH, -400.0F, 0, TILT_ROCK_HIGH, 16, 0},
        {TILT_ROCK_HIGH, -501.0F, 0, TILT_LOW, 16, 0},
        {TILT_ROCK_HIGH, -199.0F, 0, TILT_LEVEL, 16, 0},
        {TILT_ROCK_HIGH, -400.0F, PITCH_MAX, TILT_ROCK_LOW, PITCH_MAX, 0},
        {TILT_ROCK_LOW, -400.0F, 0, TILT_ROCK_LOW, 0xfff0, 0},
        {TILT_ROCK_LOW, -501.0F, 0, TILT_LOW, 0xfff0, 0},
        {TILT_ROCK_LOW, -199.0F, 0, TILT_LEVEL, 0xfff0, 0},
        {TILT_ROCK_LOW, -400.0F, PITCH_MIN, TILT_ROCK_HIGH, PITCH_MIN, 0},
        {TILT_LEVEL, 0.0F, 100, TILT_LEVEL, 84, 0},
        {TILT_LEVEL, -201.0F, 100, TILT_ROCK_HIGH, 84, 0},
        {TILT_LEVEL, 226.0F, 100, TILT_ROLLED, 84, 0},
        {TILT_ROLLED, 0.0F, 100, TILT_ROLLED, 84, 0xffc0},
        {TILT_ROLLED, -501.0F, 100, TILT_LEVEL, 84, 0xffc0},
        {9, 0.0F, 100, TILT_LOW, 100, 0},
    };
    size_t i;

    for (i = 0; i < sizeof steps / sizeof steps[0]; i++) {
        begin(2);
        sky_deck_phase = steps[i].phase;
        sky_deck_pitch = steps[i].pitch;
        hero.pos.x = steps[i].x;
        sky_deck_move(2);
        CHECK_INT(sky_deck_phase, steps[i].next);
        CHECK_INT(gravity_pitch, steps[i].next_pitch);
        CHECK_INT(gravity_roll, steps[i].next_roll);
    }
}

TEST(the_switch_levels_the_deck)
{
    begin(2);
    switches[0] = TRUE;
    sky_deck_pitch = 100;
    sky_deck_roll = 0xc100;
    hero.pos.x = 226.0F;
    hero.pos.y = -25.0F;
    sky_deck_move(2);
    CHECK_INT(gravity_pitch, 36);
    CHECK_INT(gravity_roll, 0xc140);
    sky_deck_move(2);
    CHECK_INT(gravity_pitch, 0);
    CHECK_LOG("");
    hero.pos.y = -26.0F; /* down there it turns off */
    sky_deck_move(2);
    CHECK_LOG("switch 0 0;");
}

TEST(knuckles_deck_never_tilts)
{
    begin(2);
    character = CHARACTER_KNUCKLES;
    hero.pos.x = -499.0F;
    sky_deck_move(2);
    CHECK_INT(tilts, 0);
    CHECK_INT(sky_deck_phase, TILT_LOW);
}

TEST(player_0_falls_off_the_stern_once)
{
    begin(2);
    hero.pos.x = -1600.0F;
    sky_deck_move(2);
    CHECK_LOG("");
    hero.pos.x = -1601.0F;
    sky_deck_move(2);
    sky_deck_move(2);
    CHECK_LOG("fall;");
}

TEST(no_other_act_moves)
{
    begin(3);
    sky_deck_move(3);
    CHECK_INT(tilts, 0);
}

/* ---- the land and the fog ------------------------------------------------ */

TEST(the_first_block_hides_from_the_bow)
{
    begin(0);
    world_land_blocks = 0xff;
    camera.pos.x = 211.0F;
    camera.pos.z = 0.0F;
    sky_deck_land_blocks();
    CHECK_INT(world_land_blocks, FIRST_BLOCK);
    camera.pos.x = 212.0F;
    sky_deck_land_blocks();
    CHECK_INT(world_land_blocks, 0);
    camera.pos.z = 3570.0F;
    sky_deck_land_blocks();
    CHECK_INT(world_land_blocks, FIRST_BLOCK);
    act = 1;
    camera.pos.z = 0.0F;
    world_land_blocks = 0xff;
    sky_deck_land_blocks();
    CHECK_INT(world_land_blocks, 0xff);
}

TEST(the_fog_thickens_in_the_clouds)
{
    static const struct {
        Float above, near_end, far_end, shade;
        Uint32 color;
    } fogs[] = {
        /* the camera's height over the clouds, in their depth's units */
        {5.0F, -1250.0F, -9999.0F, 0.0F, 0xff000000},
        {1.0F, -1250.0F, -9999.0F, 0.0F, 0xff000000},
        {0.5F, -625.0F, -5149.5F, 0.5F, 0xff5a5a5a},
        {0.0F, 0.0F, -300.0F, 1.0F, 0xffb4b4b4},
        {-0.5F, -625.0F, -5149.5F, 0.5F, 0xff5a5a5a},
        {-1.0F, -1250.0F, -9999.0F, 0.0F, 0xff000000},
        {-5.0F, -1250.0F, -9999.0F, 0.0F, 0xff000000},
    };
    size_t i;

    begin(0);
    sky_deck_sky_pos.y = 2000.0F;
    for (i = 0; i < sizeof fogs / sizeof fogs[0]; i++) {
        camera.pos.y = 600.0F + (fogs[i].above * FOG_SPAN);
        sky_deck_fog();
        CHECK_NEAR(sky_deck_fog_near, fogs[i].near_end, 0.01F);
        CHECK_NEAR(sky_deck_fog_far, fogs[i].far_end, 0.01F);
        CHECK_FLOAT(fog_from, sky_deck_fog_near);
        CHECK_FLOAT(fog_to, sky_deck_fog_far);
        CHECK_NEAR(sky_deck_shade, fogs[i].shade, 1e-5F);
        CHECK_INT(sky_deck_fog_color, fogs[i].color);
    }
}

/* ---- the sky ------------------------------------------------------------- */

static struct task *sky_begin(int in_act)
{
    int i;

    begin(in_act);
    for (i = 0; i < 4; i++) {
        cloud_uvs[i].color = ((Uint32)(i * 100) << 16) | (Uint32)(i * 10);
    }
    trails_reset();
    return place(sky_deck_sky_step, 0.0F, 0.0F, 0.0F);
}

TEST(the_sky_starts_over_its_acts_place)
{
    struct task *task;
    int i;

    for (i = 0; i < 3; i++) {
        task = sky_begin(i);
        task->step(task);
        CHECK_FLOAT(sky_deck_sky_pos.z, sky_deck_origins[i].z);
        CHECK_FLOAT(sky_deck_sky_pos.y,
                    sky_deck_origins[i].y + sky_deck_sky_lift);
        CHECK_PTR(task->draw, sky_deck_sky_draw);
        CHECK_INT(trail_volumes[0].kind, TRAIL_BALL);
        CHECK_PTR(trail_volumes[0].owner, task->work);
        CHECK_FLOAT(trail_volumes[0].center.x, 100.0F);
    }
}

TEST(the_light_editor_holds_the_deck)
{
    struct task *task = sky_begin(0);

    light_editor_mode = EDIT_OFF + 1;
    task->step(task);
    CHECK_INT(sky_deck_clock, 0);
    light_editor_mode = EDIT_OFF;
    task->step(task);
    CHECK_INT(sky_deck_clock, 1);
}

TEST(two_layers_scroll_and_wrap)
{
    struct task *task = sky_begin(0);

    task->step(task);
    CHECK_INT(sky_deck_cloud_scroll, SCROLL_WRAP - 2);
    CHECK_INT(sky_deck_cloud_scroll_low, SCROLL_WRAP - 4);
    CHECK_INT(sky_deck_cloud_uvs[3].color,
              (300 << 16) | (30 + SCROLL_WRAP - 2));
    CHECK_INT(sky_deck_cloud_uvs_low[1].color,
              (100 << 16) | (10 + SCROLL_WRAP - 4));
    task->step(task);
    CHECK_INT(sky_deck_cloud_scroll, SCROLL_WRAP - 4);
    CHECK_PTR(cloud_meshsets[0].vertuv, cloud_uvs); /* back as it was */
}

TEST(a_cloud_forms_each_sixth_step_up_to_32)
{
    struct task *task = sky_begin(0);
    int steps;

    task->step(task);
    CHECK_INT(sky_deck_clouds, 1);
    for (steps = 1; sky_deck_clouds < 32; steps++) {
        task->step(task);
        CHECK(steps < 1000);
    }
    CHECK_INT(steps, 1 + (31 * 6));
    task->step(task);
    task->step(task);
    CHECK_INT(made, 1 + 32 + (destroyed != 0));
}

TEST(the_sky_ended_frees_itself)
{
    struct task *task = sky_begin(0);

    task->work->mode = 2;
    task->step(task);
    CHECK_LOG("orphans;");
    CHECK_INT(given_back, 1);
}

TEST(the_sky_from_above_and_below)
{
    struct task *task = sky_begin(0);
    int i;

    task->step(task);
    for (i = 0; i < DRAW_PALETTE_ENTRIES * 2; i++) {
        sky_deck_palettes_above[2][i] = 0xaaaa0000 + i;
        sky_deck_palettes_below[2][i] = 0xbbbb0000 + i;
    }
    trees = 0;
    camera.pos.y = sky_deck_sky_pos.y - 1399.0F;
    sky_deck_sky_draw(task);
    CHECK_INT(trees, 3); /* the sky and the two layers */
    CHECK_PTR(last_tree, &dat_0c9ff65c);
    CHECK_INT(draw_palettes[2][5], 0xaaaa0005);
    trees = 0;
    camera.pos.y = sky_deck_sky_pos.y - 1451.0F;
    sky_deck_sky_draw(task);
    CHECK_INT(trees, 5); /* and two more below them */
    CHECK_PTR(last_tree, &dat_0ca01a90);
    CHECK_INT(draw_palettes[2][5], 0xbbbb0005);
    CHECK_PTR(cloud_meshsets[0].vertuv, cloud_uvs);
    sky_deck_palettes_held = 1;
    camera.pos.y = sky_deck_sky_pos.y;
    sky_deck_sky_draw(task);
    CHECK_INT(draw_palettes[2][5], 0xbbbb0005);
    trees = 0;
    sky_deck_sky_mode = 1;
    sky_deck_sky_draw(task);
    CHECK_INT(trees, 0);
}

TEST(a_cloud_blows_past_the_camera)
{
    struct task *task;
    int steps;

    begin(0);
    camera.pos.x = 1000.0F;
    camera.pos.z = 50.0F;
    sky_deck_clouds = 1;
    task = place(cloud_step, 0.0F, 0.0F, 0.0F);
    rolls[0] = 0.0F; /* x, z, its fade, its pulse and its side */
    rolls[1] = 0.25F;
    rolls[2] = 0.5F;
    rolls[3] = 0.9F;
    rolls[4] = 0.49F;
    task->step(task);
    CHECK_NEAR(task->work->pos.x, 1000.0F - 3000.0F + 30.0F, 0.01F);
    CHECK_NEAR(task->work->pos.z, 50.0F - 1500.0F, 0.1F);
    CHECK_NEAR(CLOUD_VARS(task->work)->fade, 0.1F, 1e-4F);
    CHECK_INT(task->work->ang.x & 0xfdff, 0); /* whatever the roll */
    CHECK_INT(task->work->ang.y, 0x4000);
    CHECK_INT(gusts, 1);
    for (steps = 1; destroyed == 0; steps++) {
        task->step(task);
        CHECK(steps < 1000);
    }
    CHECK_INT(steps, 201);
    CHECK_LOG("lull;");
    CHECK_INT(sky_deck_clouds, 0);
    task = place(cloud_step, 0.0F, 0.0F, 0.0F);
    roll_all(0.5F);
    task->step(task);
    CHECK_INT(task->work->ang.y, -0x4000);
}

/* ---- the draft ----------------------------------------------------------- */

static void draft_begin(void)
{
    begin(1);
    sky_deck_sky_pos.y = 1400.0F;
    hero.pos.z = -3101.0F;
    w_wall_hit = FALSE;
}

TEST(the_draft_goes_by_the_skys_height)
{
    static const struct {
        Float height, lift, push;
    } drafts[] = {
        {1400.0F, 0.0015F, 0.005F}, {1500.0F, 0.001F, 0.0025F},
        {1300.0F, 0.001F, 0.0025F}, {1600.0F, 0.0005F, 0.0F},
        {1200.0F, 0.0005F, 0.0F},
    };
    size_t i;

    for (i = 0; i < sizeof drafts / sizeof drafts[0]; i++) {
        draft_begin();
        sky_deck_sky_pos.y = drafts[i].height;
        draft_step(1);
        CHECK_NEAR(draft_lift, drafts[i].lift, 1e-7F);
        CHECK_NEAR(draft_push, drafts[i].push, 1e-7F);
        CHECK_INT(draft_ramp, 1);
        CHECK_NEAR(hero_motion.accel.y, drafts[i].lift, 1e-7F);
        CHECK_NEAR(hero_motion.accel.x, drafts[i].push * 100.0F, 1e-5F);
    }
    draft_begin();
    hero.pos.z = -3099.0F; /* weaker aft */
    draft_step(1);
    CHECK_NEAR(draft_lift, 0.00075F, 1e-7F);
    CHECK_NEAR(draft_push, 0.0015F, 1e-7F);
    draft_begin();
    draft_step(0);
    CHECK_FLOAT(hero_motion.accel.y, 0.0F);
}

TEST(the_draft_builds_and_dies)
{
    int i;

    draft_begin();
    for (i = 0; i < 100; i++) {
        hero_motion.accel.x = hero_motion.accel.y = 0.0F;
        draft_step(1);
        CHECK_INT(draft_ramp, i < 90 ? i + 1 : 90);
    }
    CHECK_NEAR(hero_motion.accel.y, 90 * 0.0015F, 1e-5F);
    hero.pos.y = 41.0F; /* off the deck */
    draft_step(1);
    CHECK_INT(draft_ramp, 86);
    hero.pos.y = 0.0F;
    w_wall_hit = TRUE; /* or behind a wall, for the one step */
    draft_step(1);
    CHECK_INT(draft_ramp, 82);
    CHECK_INT(w_wall_hit, FALSE);
    draft_step(1);
    CHECK_INT(draft_ramp, 83);
    sky_deck_sky_pos.y = 1601.0F; /* too high for any */
    draft_step(1);
    CHECK_INT(draft_ramp, 1);
    hero.pos.y = 41.0F;
    draft_step(1);
    CHECK_INT(draft_ramp, 0);
    hero_motion.accel.x = 0.0F;
    sky_deck_sky_pos.y = 1400.0F;
    draft_step(1);
    CHECK_FLOAT(hero_motion.accel.x, 0.0F);
}

TEST(the_draft_pushes_more_the_higher)
{
    draft_begin();
    draft_ramp = 50;
    hero.pos.y = 1000.0F;
    floor_near = 850.0F; /* within 200 of the floor, it counts as 0 */
    draft_step(1);
    CHECK_NEAR(hero_motion.accel.x, 0.005F * 300.0F, 1e-4F);
    draft_begin();
    draft_ramp = 50;
    hero.pos.y = 1000.0F;
    floor_near = 750.0F;
    draft_step(1);
    CHECK_NEAR(hero_motion.accel.x, 0.005F * 300.0F, 1e-4F);
    draft_begin();
    draft_ramp = 50;
    hero.pos.y = 50.0F;
    draft_step(1);
    CHECK_NEAR(hero_motion.accel.x, 0.005F * 150.0F, 1e-4F);
    hero_motion.accel.x = 2.0F; /* adds to nothing stronger */
    hero_motion.accel.y = 2.0F;
    draft_step(1);
    CHECK_FLOAT(hero_motion.accel.x, 2.0F);
    CHECK_FLOAT(hero_motion.accel.y, 2.0F);
}

/* ---- to the next act ----------------------------------------------------- */

TEST(touching_the_way_on_changes_act)
{
    struct collision_work toucher;
    struct task *task;

    begin(0);
    memset(&toucher, 0, sizeof toucher);
    task = place(next_act_step, 0.0F, 0.0F, 0.0F);
    task->step(task);
    CHECK_INT(children[0].collision.count, 1);
    task->step(task);
    CHECK_INT(registered, 1);
    CHECK_LOG("");
    task->work->collision->flags |= COLLISION_HIT;
    task->work->collision->hit = &toucher;
    toucher.kind = COLLISION_OBJECT;
    task->step(task);
    CHECK_LOG("");
    toucher.kind = COLLISION_PLAYER;
    task->step(task);
    CHECK_LOG(CHANGES);
    task->work->collision->flags = 0;
    registered = 0;
    hero_state.held = task;
    task->step(task);
    CHECK_INT(registered, 0);
    editing = TRUE;
    task = place(next_act_step, 0.0F, 0.0F, 0.0F);
    task->step(task);
    task->step(task);
    CHECK_PTR(task->work->collision, NULL);
}

TEST(the_act_changes_in_a_second)
{
    struct task *task;
    int i, spoken;

    for (spoken = 0; spoken < 3; spoken++) {
        begin(0);
        character = spoken == 2 ? CHARACTER_KNUCKLES : CHARACTER_SONIC;
        task = place(spoken ? sky_deck_voice_change_act_step
                            : sky_deck_change_act_step,
                     0.0F, 0.0F, 0.0F);
        editing = TRUE; /* in the editor it waits */
        task->step(task);
        fight_log[0] = 0;
        editing = FALSE;
        task->step(task);
        CHECK_LOG(spoken == 0 ? "" : spoken == 1 ? "sound 579;" : "sound 54f;");
        for (i = 0; i < 59; i++) {
            task->step(task);
        }
        CHECK_LOG("");
        task->step(task);
        CHECK_LOG("silence;" CHANGES);
        CHECK_INT(destroyed, 1);
    }
}

/* ---- leaving ------------------------------------------------------------- */

TEST(a_piece_leaves_far_from_all)
{
    struct placement placement;
    struct task_work tails;
    struct task *task;

    begin(0);
    memset(&placement, 0, sizeof placement);
    memset(&tails, 0, sizeof tails);
    task = place(tank_h_start, 0.0F, 0.0F, 0.0F);
    camera.pos.x = hero.pos.x = 411.0F;
    hero.pos.x = 409.0F;
    CHECK(!sky_deck_try_leave(task));
    hero.pos.x = 411.0F;
    camera.pos.x = 0.0F;
    camera.pos.y = 409.0F;
    CHECK(!sky_deck_try_leave(task));
    camera.pos.z = 100.0F;
    player_work[1] = &tails;
    PLAYER_VARS(&tails)->character = CHARACTER_SONIC;
    tails.pos.x = 399.0F;
    CHECK(!sky_deck_try_leave(task));
    task->placement = &placement; /* its own range */
    placement.leave.range = 0.0F; /* none at all */
    tails.pos.x = 1000.0F;
    CHECK(!sky_deck_try_leave(task));
    placement.leave.range = 500.0F * 500.0F;
    CHECK(!sky_deck_try_leave(task));
    placement.leave.range = 100.0F;
    placement.flags = PLACEMENT_IN_RANGE;
    CHECK(!sky_deck_try_leave(task));
    placement.flags = 0;
    CHECK(sky_deck_try_leave(task));
    CHECK_PTR(task->step, task_destroy);
    task->placement = NULL;
    task->step = NULL;
    tails.pos.x = 0.0F;
    PLAYER_VARS(&tails)->character = CHARACTER_TAILS; /* he doesn't count */
    CHECK(sky_deck_try_leave(task));
}
