/* modules/stg04/highway.c: the stage's acts and the ways between them, the
 * run off the roof, the view's widening, and each act's sky */
#include "check.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <ninja.h>

/* the kit's own fog, light and texture calls, which would reach the
 * hardware */
static void fog_color(Uint32 color);
static void fog_table(NJS_FOG_TABLE fog);
static void fog_generate(NJS_FOG_TABLE fog, Float n, Float f);
static void fog_on(void);
static void fog_off(void);
static void light_power(NJS_LIGHT *light, Float spc, Float dif, Float amb);
static void light_color(NJS_LIGHT *light, Float r, Float g, Float b);
static void light_way(NJS_LIGHT *light, Float x, Float y, Float z);
static Sint32 texture_release(NJS_TEXLIST *texlist);
#define njSetFogColor fog_color
#define njSetFogTable fog_table
#define njGenerateFogTable3 fog_generate
#define njFogEnable fog_on
#define njFogDisable fog_off
#define njSetLightIntensity light_power
#define njSetLightColor light_color
#define njSetLightDirection light_way
#define njReleaseTexture texture_release
#include "stg04/highway.c"

#include "modules/b_chaos0/children.h"
#include "modules/b_chaos0/luck.h"

#include "modules/b_chaos0/placed.h"

#define ACTS CHILD(1)
#define CHECK_TOLD(text)                                                       \
    do {                                                                       \
        CHECK_STR(told, text);                                                 \
        told[0] = 0;                                                           \
    } while (0)

static NJS_MATRIX stack[16];
static struct task_work hero, camera;
static struct task_motion hero_motion;
static struct player record;
static struct player *present;
static char told[1024];
static int act, character, stage;
static Angle view_now;
static int saves, destroyed, models;
static Bool fogged;
static NJS_MODEL sky_models[4];
static NJS_MODEL *drawn[4];
static NJS_POINT3 drawn_at[4];

static void tell(const char *format, ...)
{
    size_t length = strlen(told);
    va_list list;

    va_start(list, format);
    vsnprintf(told + length, sizeof told - length, format, list);
    va_end(list);
}

/* ---- what the stage asks ------------------------------------------------- */

int get_character(void)
{
    return character;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)(STAGE_ACT(stage, 0) | act);
}

void stage_change_act(Sint16 by)
{
    tell("stage %d;", by);
}

void stage_place_player(struct task_work *player)
{
    CHECK_PTR(player, &hero);
    tell("place;");
}

void world_change_act(Sint16 by)
{
    tell("world %d;", by);
}

void placement_change_act(Sint16 change)
{
    tell("things %d;", change);
}

void camera_change_act(Sint16 by)
{
    tell("camera %d;", by);
}

void stream_destroy(void)
{
    tell("silence;");
}

void stream_reset(void)
{
    tell("reset;");
}

void stream_request_music(int music)
{
    tell("music %s;", music == MUSIC_HIGHWAY1   ? "1"
                      : music == MUSIC_HIGHWAY2 ? "2"
                      : music == MUSIC_HIGHWAY3 ? "3"
                                                : "?");
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(id, -1);
    CHECK_INT(priority, 8);
    CHECK_INT(volume, 0);
    tell("hold %d;", se);
    return 0;
}

void wind_set(Sint8 level, const Angle *heading)
{
    CHECK_INT(level, 3);
    CHECK_PTR(heading, NULL);
    tell("wind;");
}

void wind_stop(void)
{
    tell("calm;");
}

void pad_disable_player(Uint8 player)
{
    CHECK_INT(player, 0);
    tell("pad off;");
}

void pad_enable_player(Uint8 player)
{
    CHECK_INT(player, 0);
    tell("pad on;");
}

Angle camera_get_perspective(void)
{
    return view_now;
}

void camera_set_perspective(Angle ang)
{
    view_now = ang;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return present;
}

void player_event_run(Uint8 player, Float x, Float z)
{
    CHECK_INT(player, 0);
    tell("run %g %g;", (double)x, (double)z);
}

void player_event_end(Uint8 player)
{
    CHECK_INT(player, 0);
    tell("event end;");
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    if (mode == PLAYER_MODE_WALL_FALL) {
        tell("wall fall;");
    } else {
        CHECK_INT(mode, PLAYER_MODE_RESET);
        tell("stand;");
    }
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    tell("speed %.1f %.1f %.1f;", (double)x, (double)y, (double)z);
}

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    destroyed++;
}

void task_step_children(struct task *task)
{
    CHECK(task != NULL);
    tell("children;");
}

/* ---- the sky's asks ------------------------------------------------------ */

static void fog_color(Uint32 color)
{
    tell("fog %x;", (unsigned)color);
}

static void fog_table(NJS_FOG_TABLE fog)
{
    CHECK_PTR(fog, highway_fog_table);
}

static void fog_generate(NJS_FOG_TABLE fog, Float n, Float f)
{
    CHECK_PTR(fog, highway_fog_table);
    tell("from %g to %g;", (double)-n, (double)-f);
}

static void fog_on(void)
{
    fogged = TRUE;
}

static void fog_off(void)
{
    fogged = FALSE;
}

static void light_power(NJS_LIGHT *light, Float spc, Float dif, Float amb)
{
    CHECK_PTR(light, &dir_light);
    tell("light %.2f %.2f %.2f;", (double)spc, (double)dif, (double)amb);
}

static void light_color(NJS_LIGHT *light, Float r, Float g, Float b)
{
    CHECK_PTR(light, &dir_light);
    tell("color %.1f %.1f %.1f;", (double)r, (double)g, (double)b);
}

static void light_way(NJS_LIGHT *light, Float x, Float y, Float z)
{
    CHECK_PTR(light, &dir_light);
    CHECK_NEAR((x * x) + (y * y) + (z * z), 1.0F, 1e-4F);
}

static Sint32 texture_release(NJS_TEXLIST *texlist)
{
    tell("free %s;", texlist == &highway_bg_texlist     ? "bg"
                     : texlist == &highway_bg01_texlist ? "bg01"
                     : texlist == &highway_bg02_texlist ? "bg02"
                     : texlist == &highway_bg03_texlist ? "bg03"
                     : texlist == &highway_car_texlist  ? "cars"
                                                        : "?");
    return 0;
}

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    tell("back %x %x %x;", (unsigned)col1, (unsigned)col2, (unsigned)col3);
}

void njClipZ(Float n, Float f)
{
    CHECK_FLOAT(n, -3.0F);
    tell("clip %g;", (double)-f);
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    CHECK(texlist != NULL);
    tell("load %s;", name);
}

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    saves--;
}

void draw_model(NJS_MODEL *model)
{
    CHECK(models < 4);
    CHECK(!fogged);
    drawn[models] = model;
    drawn_at[models] = placed(0.0F, 0.0F, 0.0F);
    models++;
}

/* ---- the setting --------------------------------------------------------- */

static void set_scene(void)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&camera, 0, sizeof camera);
    memset(&hero_motion, 0, sizeof hero_motion);
    memset(&record, 0, sizeof record);
    highway_bg_object.model = &sky_models[0];
    highway_bg01_object.model = &sky_models[1];
    highway_bg02_object.model = &sky_models[2];
    highway_bg03_object.model = &sky_models[3];
    player_work[0] = &hero;
    player_motion[0] = &hero_motion;
    camera_work = &camera;
    present = &record;
    told[0] = 0;
    act = 0;
    character = CHARACTER_SONIC;
    stage = STAGE_HIGHWAY;
    view_now = VIEW_NARROW;
    saves = destroyed = models = 0;
    fogged = TRUE;
    frame_redrawing = 0;
}

/* the stage task and its act task, started in an act */
static void begin(int in_act)
{
    set_scene();
    act = in_act;
    task_create(TASK_WORK, 0, highway_step);
    STEP_CHILD(0);
    STEP_CHILD(1);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(1);
    }
}

/* ---- the stage and its act task ------------------------------------------ */

TEST(act_0_starts_with_wind_and_music)
{
    begin(0);
    CHECK_INT(made, 3);
    CHECK_INT(ACTS->mode, HIGHWAY_ACT0);
    CHECK_TOLD("wind;hold 943;");
    STEP_CHILD(0);
    CHECK_INT(made, 3);
}

TEST(music_waits_ten_steps)
{
    int i;

    begin(0);
    told[0] = 0;
    for (i = 0; i < 10; i++) {
        STEP_CHILD(2);
    }
    CHECK_TOLD("");
    STEP_CHILD(2);
    CHECK_TOLD("reset;music 1;");
    CHECK_INT(destroyed, 1);
}

TEST(tails_race_loads_eggman)
{
    set_scene();
    character = CHARACTER_TAILS;
    task_create(TASK_WORK, 0, highway_acts_step);
    STEP_CHILD(0);
    CHECK_INT(made, 3);
    CHECK(children[1].task.step == race_eggman_texture_step);
    CHECK_INT(CHILD(0)->mode, HIGHWAY_ACT0);
    CHECK_TOLD("wind;hold 943;");
}

TEST(act_1_waits_with_its_music)
{
    begin(1);
    CHECK_INT(made, 2);
    CHECK_INT(ACTS->mode, HIGHWAY_ROOF);
    CHECK_TOLD("wind;hold 943;");
}

TEST(act_2_loads_the_cars)
{
    begin(2);
    CHECK_INT(CHILD(0)->mode, CARS_LOADED);
    CHECK_INT(ACTS->mode, HIGHWAY_ACT2);
    CHECK_TOLD("silence;load HIGHWAY_CAR;hold 941;");
    CHECK_INT(CHILD(2)->mode, MUSIC_HIGHWAY3);
    CHECK_INT(CHILD(2)->timer, 10);
    STEP_CHILD(0);
    CHECK_TOLD("");
    children[0].task.destructor(&children[0].task);
    CHECK_TOLD("free cars;");
    CHECK_INT(destroyed, 1);
    CHECK_PTR(VARS(ACTS)->other, NULL);
}

TEST(a_lost_act_task_is_made_again)
{
    begin(0);
    told[0] = 0;
    children[1].task.destructor(&children[1].task);
    CHECK_PTR(VARS(CHILD(0))->other, NULL);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(destroyed, 0);
    CHECK_TOLD("");
    STEP_CHILD(0);
    CHECK_INT(made, 4);
    CHECK_PTR(VARS(CHILD(3))->other, &children[0].task);
    VARS(CHILD(3))->other = NULL;
    highway_acts_destroy(&children[3].task);
    CHECK_PTR(VARS(CHILD(0))->other, &children[3].task);
}

/* ---- act 0 --------------------------------------------------------------- */

TEST(the_view_widens_with_speed)
{
    int i;

    begin(0);
    record.speed.x = 1.38F;
    run(1);
    CHECK_INT(view_now, VIEW_NARROW);
    record.speed.x = 1.38F + 1.4862F; /* a hundredth of the span */
    run(1);
    CHECK_NEAR((Float)view_now, (Float)VIEW_NARROW + 364.0F, 1.0F);
    record.speed.x = 6.89F;
    run(5);
    CHECK((Float)view_now < (Float)VIEW_NARROW + 720.0F);
    record.speed.x = 6.91F; /* and then all of it */
    i = view_now;
    run(1);
    CHECK_INT(view_now, i + 0x200);
    run(20);
    CHECK_INT(view_now, VIEW_NARROW + 3640);
    record.speed.x = 0.0F;
    run(1);
    CHECK_INT(view_now, VIEW_NARROW + 3640 - 0x200);
    present = NULL;
    run(1);
    CHECK_INT(view_now, VIEW_NARROW + 3640 - 0x200);
}

TEST(its_exit_leads_to_the_roof)
{
    begin(0);
    told[0] = 0;
    hero.pos.x = 4002.0F;
    hero.pos.y = -1500.0F;
    hero.pos.z = 4750.0F + 61.0F;
    run(1);
    CHECK_TOLD("");
    hero.pos.z = 4750.0F + 59.0F;
    run(1);
    CHECK_TOLD("silence;world 1;things 1;camera 1;stage 1;place;hold 943;");
    CHECK_INT(ACTS->mode, HIGHWAY_ROOF);
}

/* ---- act 1 --------------------------------------------------------------- */

static void begin_edge(void)
{
    begin(1);
    told[0] = 0;
    hero.pos.x = -0.1F;
    hero.pos.y = 100.0F;
    run(1);
    CHECK_TOLD("");
    hero.pos.x = 0.0F;
    run(1);
    CHECK_TOLD("pad off;");
}

TEST(he_runs_off_the_roof)
{
    begin_edge();
    hero.flags = PLAYER_ON_GROUND;
    run(300);
    CHECK_TOLD("");
    run(1);
    CHECK_TOLD("run 20 0;");
    run(100);
    CHECK_TOLD("");
    hero.pos.y = 25.1F;
    run(1);
    CHECK_INT(made, 2);
    hero.pos.y = 25.0F;
    run(2);
    CHECK_INT(made, 3); /* asked for once */
    CHECK_INT(CHILD(2)->mode, MUSIC_HIGHWAY2);
    CHECK_INT(CHILD(2)->timer, 5);
    hero.pos.y = -129.9F;
    run(1);
    CHECK_TOLD("");
    hero.pos.y = -130.0F;
    run(1);
    CHECK_TOLD("event end;");
    hero.pos.y = -150.0F;
    run(1);
    CHECK_TOLD("wall fall;pad on;");
    CHECK_INT(ACTS->mode, HIGHWAY_WALL);
}

TEST(off_the_ground_he_doesnt_run)
{
    begin_edge();
    hero.flags = 0;
    run(301);
    hero.flags = PLAYER_ON_GROUND;
    run(50);
    CHECK_TOLD("");
}

TEST(he_lands_and_goes_on_to_act_2)
{
    begin_edge();
    hero.pos.y = -150.0F;
    run(1);
    told[0] = 0;
    hero_motion.speed.z = 0.7F;
    hero.pos.y = -18799.0F;
    run(1);
    CHECK_TOLD("");
    hero.pos.y = -18800.0F;
    run(1);
    CHECK_TOLD("stand;speed 1.4 -2.0 0.7;calm;");
    hero.pos.x = 229.0F;
    run(1);
    CHECK_INT(ACTS->mode, HIGHWAY_STREET);
    hero.pos.x = 230.0F;
    run(1);
    CHECK_INT(ACTS->mode, HIGHWAY_EXIT);
    hero.pos.x = 279.0F;
    run(1);
    CHECK_TOLD("");
    hero.pos.x = 280.0F;
    run(1);
    CHECK_TOLD("silence;world 1;things 1;camera 1;stage 1;place;hold 941;");
    CHECK_INT(ACTS->mode, HIGHWAY_ACT2);
    CHECK_INT(CHILD(made - 1)->mode, MUSIC_HIGHWAY3);
    CHECK_INT(CHILD(made - 1)->timer, 10);
}

TEST(without_player_0_the_acts_wait)
{
    int mode;

    begin(1);
    told[0] = 0;
    player_work[0] = NULL;
    present = NULL;
    for (mode = HIGHWAY_ACT0; mode <= HIGHWAY_EXIT; mode++) {
        ACTS->mode = mode;
        run(1);
        CHECK_INT(ACTS->mode, mode);
    }
    ACTS->mode = HIGHWAY_END;
    run(1);
    CHECK_TOLD("");
}

/* ---- act 2 --------------------------------------------------------------- */

TEST(the_camera_picks_the_land)
{
    static const struct {
        Float x, z;
        int blocks;
    } cases[] = {
        {-1501.0F, 0.0F, 0x06},     {-1500.0F, 0.0F, 0x37},
        {-601.0F, 0.0F, 0x37},      {-600.0F, 0.0F, 0x29},
        {0.0F, -1181.0F, 0x15},     {0.0F, -1180.0F, 0x3d},
        {0.0F, -1001.0F, 0x3d},     {0.0F, -1000.0F, 0x2d},
        {0.0F, -571.0F, 0x2d},      {0.0F, -570.0F, 0x29},
        {-1501.0F, -2000.0F, 0x06},
    };
    int i;

    begin(2);
    for (i = 0; i < 11; i++) {
        camera.pos.x = cases[i].x;
        camera.pos.z = cases[i].z;
        run(1);
        CHECK_INT((int)world_land_blocks, cases[i].blocks);
    }
}

/* ---- the sky ------------------------------------------------------------- */

static void begin_sky(int in_act)
{
    set_scene();
    act = in_act;
    camera.pos.x = 10.0F;
    camera.pos.y = 50.0F;
    task_create(TASK_WORK, 0, highway_sky_step);
    STEP_CHILD(0);
    if (in_act > 0) {
        /* a sky starts at act 0's and moves on as it steps */
        CHILD(0)->mode = SKY_MODE(in_act, SKY_START);
    }
    STEP_CHILD(0);
    CHECK_INT(saves, 0);
    CHECK_INT(CHILD(0)->mode, SKY_MODE(in_act, SKY_DRAW));
}

static void sky_again(void)
{
    models = 0;
    told[0] = 0;
    STEP_CHILD(0);
    CHECK_INT(saves, 0);
}

TEST(act_0s_sky)
{
    begin_sky(0);
    CHECK_TOLD("back 0 0 0;load bg_highway;load bg_highway01;fog 0;"
               "clip 2000;from 1900 to 2400;light 0.70 0.60 0.20;"
               "color 1.0 1.0 1.0;");
    CHECK_INT(models, 2);
    CHECK_PTR(drawn[0], &sky_models[0]);
    CHECK_PTR(drawn[1], &sky_models[1]);
    CHECK_AT(drawn_at[1], 10.0F, 50.0F, 0.0F);
    CHECK_INT(fogged, TRUE);
    sky_again();
    CHECK_TOLD("");
    CHECK_INT(models, 2);
}

TEST(others_see_further_in_act_0)
{
    set_scene();
    character = CHARACTER_TAILS;
    task_create(TASK_WORK, 0, highway_sky_step);
    STEP_CHILD(0);
    STEP_CHILD(0);
    CHECK_TOLD("back 0 0 0;load bg_highway;load bg_highway01;fog 0;"
               "clip 2500;from 1850 to 2200;light 0.70 0.60 0.20;"
               "color 1.0 1.0 1.0;");
}

TEST(act_1s_sky_sinks_as_he_falls)
{
    begin_sky(1);
    CHECK_TOLD("back 0 0 0;load bg_highway;load bg_highway02;fog 300020;"
               "from 1000 to 2000;clip 2000;light 1.00 0.80 0.30;"
               "color 1.0 0.9 0.9;children;");
    CHECK_INT(models, 2);
    CHECK_AT(drawn_at[0], 10.0F, 50.0F, 0.0F);
    CHECK_PTR(drawn[1], &sky_models[2]);
    CHECK_AT(drawn_at[1], 10.0F, 50.0F - 10.0F - 10000.0F, 0.0F);
    hero.pos.y = -10399.0F;
    sky_again();
    CHECK_INT(models, 2);
    hero.pos.y = -10400.0F;
    sky_again();
    CHECK_INT(models, 0);
    CHECK_TOLD("children;");
    CHECK_INT(fogged, TRUE);
}

TEST(act_2s_sky)
{
    begin_sky(2);
    CHECK_TOLD("back 1040 401074 807474;clip 700;fog ff7fb2e5;"
               "from 600 to 1000;load bg_highway03;light 0.65 0.80 0.35;"
               "color 1.0 0.9 0.9;clip 1100;clip 700;");
    CHECK_INT(models, 1);
    CHECK_PTR(drawn[0], &sky_models[3]);
    CHECK_AT(drawn_at[0], 10.0F, 50.0F, 0.0F);
}

TEST(a_new_act_changes_the_sky)
{
    begin_sky(0);
    act = 1;
    sky_again();
    CHECK_TOLD("free bg;free bg01;");
    CHECK_INT(CHILD(0)->mode, 0);
    sky_again();
    CHECK_INT(CHILD(0)->mode, SKY_MODE(1, SKY_DRAW));
    act = 2;
    sky_again();
    CHECK_TOLD("free bg;free bg02;");
    sky_again();
    CHECK_INT(CHILD(0)->mode, SKY_MODE(2, SKY_DRAW));
    act = 0;
    sky_again();
    CHECK_TOLD("free bg03;");
    CHECK_INT(fogged, FALSE);
}

TEST(the_sky_lets_its_textures_go)
{
    static const char *const freed[] = {
        "", "free bg;free bg01;", "free bg;free bg01;",
        "", "free bg;free bg02;", "free bg;free bg02;",
        "", "free bg03;",         "free bg03;"};
    int mode;

    begin_sky(0);
    told[0] = 0;
    for (mode = 0; mode < 9; mode++) {
        CHILD(0)->mode = mode;
        children[0].task.destructor(&children[0].task);
        CHECK_TOLD(freed[mode]);
    }
}

TEST(elsewhere_the_sky_ends)
{
    begin_sky(0);
    stage = STAGE_HIGHWAY + 1;
    sky_again();
    CHECK_INT(killed, 1);
    CHECK_INT(models, 0);
}

TEST(a_second_picture_only_draws)
{
    begin_sky(0);
    models = 0;
    told[0] = 0;
    frame_redrawing = 1;
    children[0].task.draw(&children[0].task);
    CHECK_INT(models, 2);
    CHILD(0)->mode = SKY_MODE(1, SKY_START);
    children[0].task.draw(&children[0].task);
    CHECK_TOLD("");
    CHECK_INT(CHILD(0)->mode, SKY_MODE(1, SKY_START));
    camera_work = NULL;
    frame_redrawing = 0;
    children[0].task.draw(&children[0].task);
    CHECK_TOLD("");
}
