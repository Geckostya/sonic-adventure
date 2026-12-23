/* modules/stg09/casino.c: Casinopolis' start of each act, the ways between
 * its acts, the tables' lost balls, and its texture banks */
#include "check.h"

#include <ninja.h>
/* calls that write the hardware's registers, and one that frees its memory */
#define njSetFogColor set_fog_color
#define njSetFogTable set_fog_table
#define njGenerateFogTable3 make_fog
#define njReleaseTexture release
#define njFogEnable fog_on
#define njFogDisable fog_off
static void fog_on(void);
static void fog_off(void);
static void set_fog_color(Uint32 color);
static void set_fog_table(NJS_FOG_TABLE table);
static void make_fog(NJS_FOG_TABLE fog, Float near, Float far);
static Sint32 release(NJS_TEXLIST *texlist);

#include "system/loader.h"
/* the console's RAM, where the palette goes */
#undef SET_AREA_4
#define SET_AREA_4 palette
static Uint8 palette[65536];

#include "stg09/casino.c"

#include "modules/b_chaos0/children.h"

#define IT CHILD(0)
#define TASK (&children[0].task)
#define ALL_BANKS                                                              \
    (CASINO_HAS_CASINO | CASINO_HAS_CASINO2 | CASINO_HAS_CASINO9 |             \
     CASINO_HAS_CASINO8)
#define BANK_01 (CASINO_HAS_CASINO9 | CASINO_HAS_CASINO8)
#define BANK_23 (CASINO_HAS_CASINO | CASINO_HAS_CASINO2)

static struct task_work hero;
static struct player record;
static PDS_PERIPHERAL pad;
static Bool playing, in_event, no_file, fog;
static int act, character, held, music, destroyed;
static int streams_ended, resets, loads, releases, reads, moves, tables, losses;
static int restores, player_mode, fogs, by[4];
static Uint32 loaded, fog_color;
static Angle view, tilt;
static Float fog_near, fog_far;
static NJS_POINT3 moved_to;
static NJS_TEXLIST *texture;

void task_destroy(struct task *task)
{
    (void)task;
    destroyed++;
}

Uint16 stage_get_stage_act(void)
{
    return (Uint16)(0x0900 | act);
}

Bool stage_playing(void)
{
    return playing;
}

Bool event_in_control(void)
{
    return in_event;
}

int player_get_character(Uint8 player)
{
    CHECK_INT(player, 0);
    return character;
}

int get_character(void)
{
    return character;
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &record;
}

int ring_count(void)
{
    return held;
}

void stream_destroy(void)
{
    streams_ended++;
}

void stream_reset(void)
{
    resets++;
}

void stream_request_music(int number)
{
    CHECK_INT(resets, 1);
    music = number;
}

void world_change_act(Sint16 change)
{
    by[0] = change;
}

void placement_change_act(Sint16 change)
{
    by[1] = change;
}

void camera_change_act(Sint16 change)
{
    by[2] = change;
}

void stage_change_act(Sint16 change)
{
    by[3] = change;
}

void camera_restore(void)
{
    restores++;
}

void camera_set_perspective(Angle ang)
{
    view = ang;
}

void world_tilt_gravity(Angle ang_x, Angle ang_z)
{
    CHECK_INT(ang_z, 0);
    tilt = ang_x;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    CHECK_INT(player, 0);
    player_mode = mode;
}

void player_set_position(Uint8 player, Float x, Float y, Float z)
{
    CHECK_INT(player, 0);
    moved_to.x = x;
    moved_to.y = y;
    moved_to.z = z;
    moves++;
}

int sound_play(int se, int id, int priority, int volume)
{
    CHECK_INT(id + priority + volume, 0);
    CHECK(se == 249 || se == 252);
    if (se == 249) {
        losses++;
    } else {
        tables++;
    }
    return 0;
}

int loader_read_file(char *name, void *dest)
{
    CHECK_STR(name, "PL_9MB.BIN");
    CHECK_PTR(dest, palette);
    reads++;
    return no_file;
}

/* the banks' textures by their flags */
static Uint32 texlist_flag(const NJS_TEXLIST *texlist)
{
    if (texlist == &obj_casino_texlist) {
        return CASINO_HAS_CASINO;
    }
    if (texlist == &obj_casino2_texlist) {
        return CASINO_HAS_CASINO2;
    }
    if (texlist == &obj_casino9_texlist) {
        return CASINO_HAS_CASINO9;
    }
    CHECK_PTR(texlist, &obj_casino8_texlist);
    return CASINO_HAS_CASINO8;
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    Uint32 flag = texlist_flag(texlist);

    CHECK_STR(name, flag == CASINO_HAS_CASINO    ? "OBJ_CASINO"
                    : flag == CASINO_HAS_CASINO2 ? "OBJ_CASINO2"
                    : flag == CASINO_HAS_CASINO9 ? "OBJ_CASINO9"
                                                 : "OBJ_CASINO8");
    CHECK(!(loaded & flag));
    loaded |= flag;
    loads++;
}

static Sint32 release(NJS_TEXLIST *texlist)
{
    Uint32 flag = texlist_flag(texlist);

    CHECK(loaded & flag);
    loaded &= ~flag;
    releases++;
    return 1;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    texture = texlist;
    return 1;
}

static void fog_on(void)
{
    fog = TRUE;
}

static void fog_off(void)
{
    fog = FALSE;
}

static void set_fog_color(Uint32 color)
{
    CHECK_INT(fog, FALSE);
    fog_color = color;
}

static void set_fog_table(NJS_FOG_TABLE table)
{
    CHECK_PTR(table, casino_fog);
    fogs++;
}

static void make_fog(NJS_FOG_TABLE fog, Float near, Float far)
{
    CHECK_PTR(fog, casino_fog);
    fog_near = near;
    fog_far = far;
}

/* the stage task in an act, its banks as they were, not yet stepped */
static void place(int in_act, Uint32 banks)
{
    children_begin();
    memset(&hero, 0, sizeof hero);
    memset(&record, 0, sizeof record);
    memset(&pad, 0, sizeof pad);
    memset(by, 0, sizeof by);
    memset(&moved_to, 0, sizeof moved_to);
    player_work[0] = &hero;
    per_info[0] = &pad;
    playing = TRUE;
    in_event = no_file = FALSE;
    act = in_act;
    character = CHARACTER_SONIC;
    held = 0;
    music = player_mode = -1;
    destroyed = streams_ended = resets = loads = releases = reads = 0;
    moves = tables = losses = restores = fogs = 0;
    tilt = view = -1;
    casino_flags = loaded = banks;
    casino_request = CASINO_REQUEST_NONE;
    casino_entrance = CASINO_FROM_START;
    pinball_balls = 9;
    texture = NULL;
    task_create(TASK_WORK, 2, casino_step);
}

static void run(int count)
{
    while (count-- > 0) {
        STEP_CHILD(0);
    }
}

/* the task in an act under way */
static void begin(int in_act)
{
    place(in_act, 0);
    run(2);
    CHECK_INT(IT->mode, CASINO_ACT0 + in_act);
    streams_ended = moves = tables = 0;
    pinball_balls = PINBALL_BALLS;
}

static void check_change(int change)
{
    int i;

    for (i = 0; i < 4; i++) {
        CHECK_INT(by[i], change);
    }
}

/* ---- the starts ---------------------------------------------------------- */

TEST(each_act_starts_its_own_way)
{
    static const struct {
        Uint32 bank;
        int view, tilt;
        NJS_POINT3 at;
        int music;
        Uint32 fog;
        Float near, far;
        int made, reads;
    } acts[4] = {
        {BANK_01,
         70,
         0,
         {75.0F, -201.0F, 270.0F},
         MUSIC_CASINO1,
         0,
         -450.0F,
         -850.0F,
         2,
         1},
        {BANK_01,
         70,
         0,
         {19.0F, -1694.87F, 2849.74F},
         MUSIC_CASINO2,
         0xff707000,
         -30.0F,
         -2000.0F,
         2,
         1},
        {BANK_23,
         85,
         -5,
         {137.0F, 35.0F, 64.0F},
         MUSIC_CASINO3,
         0xffff00ff,
         -5000.0F,
         -7000.0F,
         3,
         0},
        {BANK_23,
         85,
         -5,
         {-430.0F, -205.0F, 100.0F},
         MUSIC_CASINO4,
         0xffff00ff,
         -5000.0F,
         -7000.0F,
         3,
         0},
    };
    int i;

    for (i = 0; i < 4; i++) {
        place(i, 0);
        run(1);
        CHECK_INT(IT->mode, CASINO_START);
        CHECK_INT(made, 1);
        record.speed.x = record.speed.y = record.speed.z = 3.0F;
        hero.ang.x = hero.ang.y = hero.ang.z = 7;
        run(1);
        CHECK_INT(IT->mode, CASINO_ACT0 + i);
        CHECK_INT(made, acts[i].made);
        CHECK_INT((int)casino_flags, (int)acts[i].bank);
        CHECK_INT((int)loaded, (int)acts[i].bank);
        CHECK_INT(view, NJM_DEG_ANG(acts[i].view));
        CHECK_INT(tilt, NJM_DEG_ANG(acts[i].tilt));
        CHECK_FLOAT(moved_to.x, acts[i].at.x);
        CHECK_FLOAT(moved_to.y, acts[i].at.y);
        CHECK_FLOAT(moved_to.z, acts[i].at.z);
        CHECK_FLOAT(record.speed.x + record.speed.y + record.speed.z, 0.0F);
        CHECK_INT(hero.ang.x | hero.ang.y | hero.ang.z, 0);
        CHECK_INT(CHILD(1)->mode, acts[i].music);
        CHECK_INT(CHILD(1)->tick, 10);
        CHECK_INT(streams_ended, 1);
        CHECK_INT((int)fog_color, (int)acts[i].fog);
        CHECK_FLOAT(fog_near, acts[i].near);
        CHECK_FLOAT(fog_far, acts[i].far);
        CHECK_INT(fogs, 1);
        CHECK_INT(fog, TRUE);
        CHECK_INT(reads, acts[i].reads);
        CHECK_INT(tables, i >= 2);
        if (i >= 2) {
            CHECK(children[2].task.step == casino_roll_wait_step);
            CHECK_INT(CHILD(2)->tick, 2);
        }
    }
}

TEST(act_0_starts_by_the_way_in)
{
    static const struct {
        int from;
        NJS_POINT3 at;
    } ways[3] = {{CASINO_FROM_START, {75.0F, -201.0F, 270.0F}},
                 {CASINO_FROM_ACT1, {-236.0F, -201.0F, -555.0F}},
                 {CASINO_FROM_TABLE, {238.0F, 201.0F, -101.0F}}};
    int i;

    for (i = 0; i < 3; i++) {
        place(0, 0);
        casino_entrance = (Uint8)ways[i].from;
        run(2);
        CHECK_FLOAT(moved_to.x, ways[i].at.x);
        CHECK_FLOAT(moved_to.y, ways[i].at.y);
        CHECK_FLOAT(moved_to.z, ways[i].at.z);
    }
}

TEST(a_palette_that_wont_load_is_black)
{
    int i;

    for (i = 0; i < 2; i++) {
        memset(palette, 0x55, sizeof palette);
        place(i, 0);
        run(2);
        CHECK_INT(palette[0], 0x55);
        place(i, 0);
        no_file = TRUE;
        run(2);
        CHECK_INT(palette[0], 0);
        CHECK_INT(palette[PALETTE_SIZE - 1], 0);
        CHECK_INT(palette[PALETTE_SIZE], 0x55);
    }
}

TEST(act_3_rolls_only_sonic_at_its_start)
{
    place(3, 0);
    character = CHARACTER_KNUCKLES;
    run(2);
    CHECK_INT(IT->mode, CASINO_ACT3);
    CHECK_INT(made, 2);
}

TEST(a_loaded_bank_is_not_loaded_twice)
{
    int i;

    for (i = 0; i < 4; i++) {
        place(i, ALL_BANKS);
        run(2);
        CHECK_INT(loads, 0);
        place(i, i < 2 ? CASINO_HAS_CASINO8 : CASINO_HAS_CASINO2);
        run(2);
        CHECK_INT(loads, 1);
        CHECK_INT((int)loaded, (int)(i < 2 ? BANK_01 : BANK_23));
    }
}

TEST(the_stages_end_lets_everything_go)
{
    place(2, CASINO_HAS_CASINO9 | CASINO_IDEA_CARRIED);
    run(2);
    streams_ended = 0;
    TASK->destructor(TASK);
    CHECK_INT(streams_ended, 1);
    CHECK_INT(view, NJM_DEG_ANG(70));
    CHECK_INT(tilt, 0);
    CHECK_INT(releases, 3);
    CHECK_INT(fog, FALSE);
    CHECK_INT((int)casino_flags, CASINO_IDEA_CARRIED);
}

/* ---- the waits ----------------------------------------------------------- */

TEST(the_music_waits_10_steps_out_of_events)
{
    int i;

    begin(1);
    for (i = 0; i < 9; i++) {
        STEP_CHILD(1);
    }
    in_event = TRUE;
    for (i = 0; i < 9; i++) {
        STEP_CHILD(1);
    }
    CHECK_INT(music, -1);
    CHECK_INT(destroyed, 0);
    in_event = FALSE;
    STEP_CHILD(1);
    CHECK_INT(music, MUSIC_CASINO2);
    CHECK_INT(destroyed, 1);
}

TEST(player_0_rolls_on_the_third_step_of_a_ball)
{
    int i;

    begin(2);
    STEP_CHILD(2);
    STEP_CHILD(2);
    CHECK_INT(player_mode, -1);
    CHECK_INT(killed, 0);
    STEP_CHILD(2);
    CHECK_INT(player_mode, PLAYER_MODE_SLOPE_ROLL);
    CHECK_INT(killed, 1);
    for (i = 0; i < 2; i++) { /* no table there any more */
        begin(2);
        act = i;
        CHILD(2)->tick = 0;
        STEP_CHILD(2);
        CHECK_INT(player_mode, -1);
        CHECK_INT(killed, 1);
    }
}

/* ---- the ways between acts ----------------------------------------------- */

TEST(a_request_changes_the_act)
{
    static const struct {
        int act, request, change;
    } cases[] = {{0, CASINO_REQUEST_ACT2, 2},  {0, CASINO_REQUEST_ACT3, 3},
                 {0, CASINO_REQUEST_ACT0, 0},  {0, CASINO_REQUEST_NONE, 0},
                 {1, CASINO_REQUEST_ACT0, -1}, {1, CASINO_REQUEST_ACT2, 0},
                 {1, CASINO_REQUEST_ACT3, 0},  {2, CASINO_REQUEST_ACT0, 0},
                 {3, CASINO_REQUEST_ACT2, 0}};
    int i;

    for (i = 0; i < 9; i++) {
        begin(cases[i].act);
        casino_request = cases[i].request;
        pinball_balls = 1;
        casino_entrance = 5;
        run(1);
        check_change(cases[i].change);
        if (cases[i].change) {
            CHECK_INT(IT->mode, CASINO_INIT);
            CHECK_INT(casino_request, CASINO_REQUEST_NONE);
            CHECK_INT(streams_ended, 1);
            CHECK_INT(pinball_balls, cases[i].act ? 1 : 3);
            CHECK_INT(casino_entrance, cases[i].act ? CASINO_FROM_ACT1 : 5);
            /* act 1 lets go the tables' bank, which it doesn't hold */
            CHECK_INT((int)loaded, cases[i].act ? (int)BANK_01 : 0);
        } else {
            CHECK_INT(IT->mode, CASINO_ACT0 + cases[i].act);
            CHECK_INT(casino_request, cases[i].request);
        }
    }
}

TEST(a_request_waits_for_play_and_never_moves_knuckles)
{
    static const int requests[3] = {CASINO_REQUEST_ACT2, CASINO_REQUEST_ACT3,
                                    CASINO_REQUEST_ACT0};
    int i;

    for (i = 0; i < 3; i++) {
        begin(i == 2);
        casino_request = requests[i];
        playing = FALSE;
        run(1);
        check_change(0);
        playing = TRUE;
        character = CHARACTER_KNUCKLES;
        run(1);
        check_change(0);
        CHECK_INT(casino_request, requests[i]);
        character = CHARACTER_TAILS;
        run(1);
        CHECK(by[0] != 0);
    }
}

/* ---- the tables ---------------------------------------------------------- */

static const Float floors[4] = {0.0F, 0.0F, -10.0F, -245.0F};

TEST(a_ball_lost_goes_back_to_the_start)
{
    int i;

    for (i = 2; i < 4; i++) {
        begin(i);
        pinball_cards_dealt = 3;
        hero.pos.y = floors[i];
        run(1);
        CHECK_INT(losses, 0);
        CHECK_INT(pinball_cards_dealt, 3);
        hero.pos.y = floors[i] - 1.0F;
        hero.ang.x = hero.ang.y = hero.ang.z = 5;
        record.speed.x = record.speed.y = record.speed.z = 5.0F;
        run(1);
        CHECK_INT(losses, 1);
        CHECK_INT(pinball_balls, 2);
        CHECK_INT(moves, 1);
        CHECK_FLOAT(moved_to.x, i == 2 ? 137.0F : -430.0F);
        CHECK_FLOAT(moved_to.y, i == 2 ? 35.0F : -205.0F);
        CHECK_FLOAT(moved_to.z, i == 2 ? 64.0F : 100.0F);
        CHECK_INT(hero.ang.x | hero.ang.y | hero.ang.z, 0);
        CHECK_FLOAT(record.speed.x + record.speed.y + record.speed.z, 0.0F);
        CHECK_INT(made, i == 2 ? 3 : 4); /* act 3's ball rolls up again */
        CHECK_INT(pinball_cards_dealt, i == 2 ? 3 : 0);
        CHECK_INT(IT->mode, CASINO_ACT0 + i);
        check_change(0);
    }
}

TEST(the_last_ball_leaves_the_table)
{
    static const struct {
        int act, rings, change;
    } cases[] = {{2, 0, -1},   {2, 99, -1},  {2, 100, -2},  {3, 99, -2},
                 {3, 100, -3}, {3, 999, -3}, {2, 32768, -1}};
    int i;

    for (i = 0; i < 7; i++) {
        begin(cases[i].act);
        held = cases[i].rings;
        pinball_balls = 1;
        pinball_idea_draws = 4;
        pinball_cards_dealt = 2;
        casino_flags |= CASINO_IDEA_CARRIED;
        casino_entrance = 5;
        hero.pos.y = -300.0F;
        run(1);
        check_change(cases[i].change);
        CHECK_INT(IT->mode, CASINO_INIT);
        CHECK_INT(pinball_balls, 0);
        CHECK_INT(moves, 0);
        CHECK_INT(streams_ended, 1);
        CHECK_INT(restores, 1);
        CHECK_INT(player_mode, PLAYER_MODE_RESET);
        CHECK_INT((int)loaded, 0);
        CHECK_INT(casino_entrance,
                  cases[i].change == 1 - cases[i].act ? 5 : CASINO_FROM_TABLE);
        CHECK_INT((int)casino_flags,
                  cases[i].act == 2 ? CASINO_IDEA_CARRIED : 0);
        CHECK_INT(pinball_idea_draws, cases[i].act == 2 ? 4 : 0);
        CHECK_INT(pinball_cards_dealt, cases[i].act == 2 ? 2 : 0);
    }
}

TEST(the_balls_refill_out_of_play)
{
    int i;

    for (i = 2; i < 4; i++) {
        begin(i);
        pinball_balls = 1;
        playing = FALSE;
        hero.pos.y = -300.0F;
        run(1);
        CHECK_INT(pinball_balls, 3);
        CHECK_INT(losses, 0);
    }
}

TEST(y_curls_player_0_up_on_a_table)
{
    static const struct {
        int act;
        Uint32 press;
        int flags;
        Bool rolls;
    } cases[] = {{2, PDD_DGT_TY, 0, TRUE},
                 {3, PDD_DGT_TY, 0, TRUE},
                 {2, PDD_DGT_TA | PDD_DGT_TB | PDD_DGT_TX, 0, FALSE},
                 {3, PDD_DGT_TA, 0, FALSE},
                 {2, PDD_DGT_TY, PLAYER_BALL, FALSE},
                 {3, PDD_DGT_TY, PLAYER_BALL, FALSE},
                 {2, PDD_DGT_TY, PLAYER_ON_PATH, FALSE},
                 {3, PDD_DGT_TY, PLAYER_ON_PATH, FALSE},
                 {0, PDD_DGT_TY, 0, FALSE},
                 {1, PDD_DGT_TY, 0, FALSE}};
    int i;

    for (i = 0; i < 10; i++) {
        begin(cases[i].act);
        pad.press = cases[i].press;
        hero.flags = (Sint16)cases[i].flags;
        run(1);
        CHECK_INT(player_mode, cases[i].rolls ? PLAYER_MODE_SLOPE_ROLL : -1);
    }
}

TEST(act_3s_table_tilts_back_above_0)
{
    begin(3);
    hero.pos.y = 0.0F;
    run(1);
    CHECK_INT(tilt, -NJM_DEG_ANG(5));
    hero.pos.y = 1.0F;
    run(1);
    CHECK_INT(tilt, NJM_DEG_ANG(5));
    begin(2);
    tilt = 77;
    hero.pos.y = 1.0F;
    run(1);
    CHECK_INT(tilt, 77);
}

/* ---- the banks ----------------------------------------------------------- */

TEST(the_objects_draw_with_their_acts_bank)
{
    casino_set_texture(CASINO_TEXTURES_ACTS_12);
    CHECK_PTR(texture, &obj_casino9_texlist);
    casino_set_texture(CASINO_TEXTURES_ACTS_34);
    CHECK_PTR(texture, &obj_casino_texlist);
}
