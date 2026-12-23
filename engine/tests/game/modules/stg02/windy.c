/* modules/stg02/windy.c: the stage's acts, the sky of each, and the storm
 * that gathers about the tornado */
#include "check.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <ninja.h>

/* the kit's own fog and texture calls, which would reach the hardware */
static void fog_color(Uint32 color);
static void fog_table(NJS_FOG_TABLE fog);
static void fog_generate(NJS_FOG_TABLE fog, Float n, Float f);
static void fog_on(void);
static void fog_off(void);
static Sint32 release(NJS_TEXLIST *texlist);
#define njSetFogColor fog_color
#define njSetFogTable fog_table
#define njGenerateFogTable3 fog_generate
#define njFogEnable fog_on
#define njFogDisable fog_off
#define njReleaseTexture release
#include "stg02/windy.c"

#define CHILD_FLAGS (flags & TASK_WORK)
#include "modules/b_chaos0/children.h"

#include "modules/b_chaos0/placed.h"

#define SKY CHILD(0)
#define CHECK_TOLD(text)                                                       \
    do {                                                                       \
        CHECK_STR(told, text);                                                 \
        told[0] = 0;                                                           \
    } while (0)

static NJS_MATRIX stack[16];
static struct task_work hero, camera;
static struct task his;
static struct task *present;
static char told[1024];
static int act, character, stage, saves, tilts, tables;
static Float fog_far, alpha;
static Bool fogged, blown, near_point, near_entry, near_center;
static NJS_POINT3 trees[16];
static int tree_count;

static void tell(const char *format, ...)
{
    size_t length = strlen(told);
    va_list list;

    va_start(list, format);
    vsnprintf(told + length, sizeof told - length, format, list);
    va_end(list);
}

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

void stage_place_player(struct task_work *work)
{
    CHECK_PTR(work, &hero);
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

void stream_request_music(int music)
{
    tell("music %d;", music - MUSIC_WNDYVLY1 + 1);
}

int sound_play_held(int se, int id, int priority, int volume)
{
    CHECK_INT(id, -1);
    CHECK_INT(priority, 8);
    CHECK_INT(volume, 0);
    tell("hold %d;", se);
    return 0;
}

Bool windy_tornado_done(void)
{
    return blown;
}

struct task *player_get_task(Uint8 player)
{
    CHECK_INT(player, 0);
    return present;
}

int player_in_range(const NJS_POINT3 *pos, Float radius)
{
    if (pos->y == -4460.0F) {
        CHECK_FLOAT(pos->x, 4136.0F);
        CHECK_FLOAT(radius, 525.0F);
        return near_point;
    }
    CHECK_FLOAT(pos->x, 5321.0F);
    if (pos->y == -8692.0F) {
        CHECK_FLOAT(radius, 100.0F);
        return near_entry;
    }
    CHECK_FLOAT(pos->y, -9884.0F);
    CHECK_FLOAT(radius, 700.0F);
    return near_center;
}

void world_tilt_gravity(Angle ang_x, Angle ang_z)
{
    CHECK_INT(ang_x, 0);
    CHECK_INT(ang_z, 0);
    tilts++;
}

void lens_draw(NJS_POINT3 *pos)
{
    CHECK_FLOAT(pos->x, 1096.0F);
    CHECK_FLOAT(pos->y, 2000.0F);
    CHECK_FLOAT(pos->z, -1251.0F);
    tell("sun;");
}

static void fog_color(Uint32 color)
{
    CHECK_INT((Sint32)color, -1);
}

static void fog_table(NJS_FOG_TABLE fog)
{
    CHECK_PTR(fog, windy_fog_table);
    tables++;
}

static void fog_generate(NJS_FOG_TABLE fog, Float n, Float f)
{
    CHECK_PTR(fog, windy_fog_table);
    CHECK_FLOAT(n, -10.0F);
    fog_far = f;
}

static void fog_on(void)
{
    fogged = TRUE;
}

static void fog_off(void)
{
    fogged = FALSE;
}

static Sint32 release(NJS_TEXLIST *texlist)
{
    tell("release %d;", texlist == &windy_back_texlist    ? 1
                        : texlist == &windy_back2_texlist ? 2
                                                          : 3);
    return 1;
}

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    CHECK_INT((Sint32)col1, (Sint32)col2);
    CHECK_INT((Sint32)col1, (Sint32)col3);
    tell("back %x;", (unsigned)col1);
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    (void)texlist;
    tell("%s;", name);
}

void draw_control_save(void)
{
    saves++;
}

void draw_control_restore(void)
{
    saves--;
}

void draw_attr_save(void)
{
    saves += 100;
}

void draw_attr_restore(void)
{
    saves -= 100;
}

void draw_set_material(Float a, Float red, Float green, Float blue)
{
    CHECK_FLOAT(red + green + blue, 0.0F);
    if (tree_count == 0) {
        alpha = a;
    } else {
        CHECK_FLOAT(a, 0.0F); /* put back */
    }
}

void draw_tree(NJS_OBJECT *object)
{
    CHECK(object != NULL);
    CHECK(!fogged);
    CHECK(tree_count < 16);
    trees[tree_count++] = placed(1.0F, 0.0F, 0.0F);
}

/* ---- the setting --------------------------------------------------------- */

static void begin(void (*step)(struct task *task), int in_act)
{
    children_begin();
    njInitMatrix(stack, 16, 0);
    memset(&hero, 0, sizeof hero);
    memset(&camera, 0, sizeof camera);
    memset(&his, 0, sizeof his);
    his.work = &hero;
    present = &his;
    player_work[0] = &hero;
    camera_work = &camera;
    camera.pos.x = 100.0F;
    camera.pos.y = 50.0F;
    camera.pos.z = 7.0F;
    told[0] = 0;
    stage = STAGE_WINDY;
    act = in_act;
    character = CHARACTER_SONIC;
    saves = tilts = tables = tree_count = 0;
    fog_far = alpha = 0.0F;
    fogged = blown = near_point = near_entry = near_center = FALSE;
    windy_zone_entered = FALSE;
    frame_redrawing = 0;
    task_create(TASK_WORK, 2, step);
}

static void run(int count)
{
    while (count-- > 0) {
        tree_count = 0;
        STEP_CHILD(0);
    }
}

/* ---- the acts ------------------------------------------------------------ */

TEST(each_act_starts_its_wind_then_its_music)
{
    static const char *const winds[] = {"hold 932;", "hold 933;", "hold 934;"};
    static const char *const songs[] = {"music 1;", "music 2;", "music 3;"};
    int i, j;

    for (i = 0; i < 3; i++) {
        begin(windy_step, i);
        run(1);
        CHECK_INT(CHILD(0)->mode, WINDY_TORNADO + i);
        CHECK_TOLD(winds[i]);
        CHECK_INT(made, 2);
        for (j = 0; j < 10; j++) {
            STEP_CHILD(1);
        }
        CHECK_TOLD("");
        CHECK_INT(made, 2);
        STEP_CHILD(1);
        CHECK_TOLD(songs[i]);
        CHECK_INT(made, 3);
        CHECK(children[2].task.step == stream_init_step);
    }
    begin(windy_step, 3); /* no such act */
    run(1);
    CHECK_INT(CHILD(0)->mode, WINDY_INIT);
    CHECK_INT(made, 1);
}

TEST(the_tornado_takes_him_to_act_1)
{
    begin(windy_step, 0);
    run(5);
    CHECK_INT(CHILD(0)->mode, WINDY_TORNADO);
    told[0] = 0;
    blown = TRUE;
    player_work[0] = NULL;
    run(1);
    CHECK_TOLD("");
    player_work[0] = &hero;
    run(1);
    CHECK_INT(CHILD(0)->mode, WINDY_INIT);
    CHECK_TOLD("silence;world 1;things 1;camera 1;stage 1;place;");
}

TEST(his_climb_ends_act_1)
{
    begin(windy_step, 1);
    run(1);
    told[0] = 0;
    hero.pos.y = 2250.0F;
    run(1);
    CHECK_TOLD("");
    hero.pos.y = 2250.5F;
    player_work[0] = NULL;
    run(1);
    CHECK_TOLD("");
    player_work[0] = &hero;
    run(1);
    CHECK_INT(CHILD(0)->mode, WINDY_INIT);
    CHECK_TOLD("silence;world 1;things 1;camera 1;stage 1;place;");
}

TEST(act_2_lasts)
{
    begin(windy_step, 2);
    run(1);
    told[0] = 0;
    blown = TRUE;
    hero.pos.y = 9999.0F;
    run(3);
    CHILD(0)->mode = WINDY_END;
    run(3);
    CHECK_TOLD("");
}

/* ---- the skies ----------------------------------------------------------- */

TEST(each_act_has_its_sky)
{
    begin(windy_sky_step, 0);
    run(2);
    CHECK_TOLD("back 0;WINDY_BACK;");
    CHECK_INT(tree_count, 5);
    CHECK_AT(trees[4], 101.0F, 0.0F, 7.0F);
    CHECK_FLOAT(fog_far, -6500.0F);
    CHECK_INT(tables, 0); /* the frame's end sets it */
    CHECK_INT(fogged, TRUE);
    CHECK_INT(saves, 0);
    begin(windy_sky_step, 1);
    run(2);
    CHECK_TOLD("back ffffff;WINDY_BACK2;");
    CHECK_INT(tree_count, 3);
    CHECK_FLOAT(fog_far, -1200.0F);
    CHECK_INT(tables, 1);
    CHECK_INT(fogged, TRUE);
    begin(windy_sky_step, 2);
    run(2);
    CHECK_TOLD("back 0;WINDY_BACK3;");
    CHECK_INT(tree_count, 0); /* a step later than the others */
    CHECK_FLOAT(fog_far, -3000.0F);
    run(1);
    CHECK_TOLD("sun;");
    CHECK_INT(tree_count, 4);
    CHECK_INT(fogged, FALSE);
    run(1);
    CHECK_INT(SKY->ang.y, 8);
}

TEST(act_1s_layers_turn_apart)
{
    begin(windy_sky_step, 1);
    run(1);
    SKY->mode = SKY_MODE(1, SKY_DRAW);
    SKY->ang.y = 0x1000 - SKY_TURN;
    run(1);
    /* an eighth of a half turn, then two more, then three more */
    CHECK_AT(trees[0], njCos(0x1000), 0.0F, -njSin(0x1000));
    CHECK_AT(trees[1], njCos(0x3000), 0.0F, -njSin(0x3000));
    CHECK_AT(trees[2], njCos(0x6000), 0.0F, -njSin(0x6000));
}

TEST(the_sky_changes_with_the_act)
{
    static const char *const releases[] = {"release 1;", "release 2;",
                                           "release 3;"};
    int from, to;

    for (from = 0; from < 3; from++) {
        for (to = 0; to < 3; to++) {
            if (from == to) {
                continue;
            }
            begin(windy_sky_step, from);
            run(2);
            told[0] = 0;
            act = to;
            run(1);
            CHECK_INT(SKY->mode, SKY_MODE(0, SKY_START));
            CHECK_TOLD(releases[from]);
            run(1);
            CHECK_INT(SKY->mode, SKY_MODE(to, SKY_DRAW));
        }
    }
}

TEST(the_sky_lets_go_of_its_textures)
{
    static const char *const releases[] = {
        "",           "release 1;", "release 1;", "",           "release 2;",
        "release 2;", "",           "",           "release 3;", ""};
    int i;

    begin(windy_sky_step, 0);
    run(1);
    for (i = 0; i < 10; i++) {
        SKY->mode = (Sint8)i;
        children[0].task.destructor(&children[0].task);
        CHECK_TOLD(releases[i]);
    }
    run(1); /* no such mode */
    CHECK_INT(killed, 0);
    SKY->mode = SKY_MODE(3, SKY_DRAW);
    act = 3;
    run(1);
    CHECK_INT(killed, 1);
}

TEST(the_sky_ends_off_the_stage)
{
    begin(windy_sky_step, 1);
    run(2);
    told[0] = 0;
    stage = STAGE_WINDY + 1;
    run(1);
    CHECK_INT(killed, 1);
    CHECK_INT(tree_count, 0);
}

TEST(a_redrawn_frame_moves_nothing_on)
{
    begin(windy_sky_step, 0);
    frame_redrawing = 1;
    run(2);
    CHECK_INT(SKY->mode, SKY_START);
    CHECK_TOLD("");
    begin(windy_sky_step, 2);
    run(3);
    world_land_blocks = 7;
    tilts = 0;
    frame_redrawing = 1;
    run(1);
    CHECK_INT(tree_count, 4);
    CHECK_INT(world_land_blocks, 7);
    CHECK_INT(tilts, 0);
}

/* ---- act 2 --------------------------------------------------------------- */

TEST(act_2_shows_one_land_block)
{
    begin(windy_sky_step, 2);
    run(3);
    CHECK_INT(world_land_blocks, 1);
    near_point = TRUE;
    run(1);
    CHECK_INT(world_land_blocks, 2);
    near_point = FALSE;
    run(1);
    CHECK_INT(world_land_blocks, 1);
}

TEST(act_2s_zone_holds_until_he_is_far_off)
{
    begin(windy_sky_step, 2);
    run(3);
    CHECK_INT(windy_zone_entered, FALSE);
    CHECK_INT(tilts, 2);
    near_entry = near_center = TRUE;
    run(1);
    CHECK_INT(windy_zone_entered, TRUE);
    CHECK_INT(tilts, 3);
    near_entry = FALSE;
    run(3);
    CHECK_INT(windy_zone_entered, TRUE);
    near_center = FALSE;
    run(1);
    CHECK_INT(windy_zone_entered, FALSE);
    CHECK_INT(tilts, 8);
    player_work[0] = NULL;
    run(1);
    CHECK_INT(tilts, 8);
}

/* ---- the storm ----------------------------------------------------------- */

/* him, this far above the tornado's eye */
static void come_within(Float distance)
{
    hero.pos.x = 3254.0F;
    hero.pos.y = -421.0F + distance;
    hero.pos.z = -1665.0F;
}

TEST(the_storm_gathers_as_he_nears)
{
    begin(windy_sky_step, 0);
    come_within(681.0F);
    run(5);
    CHECK_INT(SKY->submode, STORM_CLEAR);
    CHECK_FLOAT(alpha, 0.0F);
    CHECK_INT((Sint32)windy_fog_shown, -1);
    come_within(679.0F);
    run(1);
    CHECK_INT(SKY->submode, STORM_NEAR);
    CHECK_FLOAT(alpha, 0.0F);
    run(10);
    CHECK_NEAR(alpha, -0.1F, 1e-5F);
    CHECK_INT((Sint32)windy_fog_shown, (Sint32)0xf5f5f5f5);
    CHECK_NEAR(fog_far, -6500.0F + 350.0F, 0.01F);
    CHECK_INT(made, 1);
    come_within(309.0F);
    run(1);
    CHECK_INT(SKY->submode, STORM_NEARER);
    CHECK(children[1].task.step == windy_haze_step);
    run(10);
    CHECK_INT(made, 2);
    CHECK_NEAR(alpha, -0.21F, 1e-5F);
    CHECK_INT((Sint32)windy_fog_shown, (Sint32)0xefefefef);
    CHECK_NEAR(fog_far, -6500.0F + 385.0F + 450.0F, 0.01F);
    come_within(169.0F);
    run(1);
    CHECK_INT(SKY->submode, STORM_NEAREST);
    come_within(5000.0F); /* it only goes on */
    run(1);
    CHECK_INT(SKY->submode, STORM_NEAREST);
}

TEST(the_storm_has_its_limits)
{
    begin(windy_sky_step, 0);
    come_within(679.0F);
    run(2 + 111);
    CHECK_NEAR(fog_far, -6500.0F + 3885.0F, 0.01F);
    CHECK_NEAR(alpha, -0.8F, 1e-4F);
    run(1); /* one step past its bound, before the clamp */
    CHECK_NEAR(fog_far, -6500.0F + 3920.0F, 0.01F);
    CHECK_INT(SKY->timer, 3900);
    run(1);
    CHECK_NEAR(fog_far, -6500.0F + 3935.0F, 0.01F);
    run(200); /* and the fog's color stops short of 0 */
    CHECK_INT(windy_fog_color.argb.a >= 1, TRUE);
    CHECK_INT(windy_fog_color.argb.a <= 2, TRUE);
    CHECK_FLOAT(alpha, FADE_MIN);
    come_within(309.0F);
    run(1);
    come_within(200.0F);
    run(100);
    CHECK_INT(SKY->timer, 6280);
    CHECK_NEAR(fog_far, -6500.0F + 6325.0F, 0.01F);
    come_within(100.0F);
    run(2);
    CHECK_INT(SKY->timer, 6240);
    CHECK_NEAR(fog_far, -6500.0F + 6240.0F, 0.01F);
    run(100);
    CHECK_INT(SKY->timer, 5500);
    CHECK_NEAR(fog_far, -6500.0F + 5460.0F, 0.01F);
    CHECK(windy_fog_color.argb.a >= 1);
}

TEST(no_storm_gathers_for_e102)
{
    begin(windy_sky_step, 0);
    character = CHARACTER_E102;
    come_within(100.0F);
    run(10);
    CHECK_INT(SKY->submode, STORM_CLEAR);
    character = CHARACTER_SONIC;
    present = NULL;
    run(10);
    CHECK_INT(SKY->submode, STORM_CLEAR);
    present = &his;
    frame_redrawing = 1;
    run(1);
    CHECK_INT(SKY->submode, STORM_CLEAR);
    frame_redrawing = 0;
    run(1);
    CHECK_INT(SKY->submode, STORM_NEAR);
}
