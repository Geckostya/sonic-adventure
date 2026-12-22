/* src/main.c: each mode's step, by the calls it makes and the mode it
 * leaves, then the boot and the way out */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "fakes/dreamcast_memory.h"

/* the test has a main of its own */
#define main game_main
#include <main.c> /* in quotes, main.c names this file */
#undef main

/* the calls made, in order */
static char calls[512];

static void called(const char *name)
{
    CHECK(strlen(calls) + strlen(name) + 2 < sizeof calls);
    if (calls[0] != 0) {
        strcat(calls, " ");
    }
    strcat(calls, name);
}

static void called_with(const char *name, int value)
{
    char text[40];

    snprintf(text, sizeof text, "%s:%d", name, value);
    called(text);
}

#define CALL(name, said)                                                       \
    void name(void)                                                            \
    {                                                                          \
        called(said);                                                          \
    }

/* what each step's own function answers */
static int answer, movie_answer, demo_answer, summary_starts, character, frames,
    notice, leave_after = -1;
static enum stage_group group = STAGE_GROUP_FIELD;
static Bool knuckles_done;
static struct story_record record;

CALL(boot_new_game, "new_game")
CALL(boot_init, "boot_init")
CALL(boot_finish, "boot_finish")
CALL(menu_begin, "menu_begin")
CALL(stage_select_start, "select_start")
CALL(pad_scan, "scan")
CALL(pad_enable, "enable")
CALL(title_setup, "title_setup")
CALL(fade_out_start, "fade_out")
CALL(hud_reset, "hud_reset")
CALL(trial_times_clear, "times_clear")
CALL(demo_advance, "demo_advance")
CALL(save_load, "save_load")
CALL(story_enable, "story")
CALL(logo_start, "logo_start")
CALL(texture_release_regular, "regular-")
CALL(texture_release_characters, "characters-")
CALL(njExitTexture, "exit_texture")
CALL(njReleaseTextureAll, "all-")
CALL(draw_model_init, "reset")
CALL(sbExitSystem, "exit_system")
CALL(syBtExit, "boot_rom")
CALL(stream_destroy, "stream-")
CALL(sound_system_init, "sound")
CALL(vmu_init, "vmu")
CALL(card_init, "card")
CALL(mwPlyPreInitSofdec, "sofdec")
CALL(ADXT_Init, "adx")
CALL(read_queue_init, "queue")
CALL(history_init, "history")
CALL(loader_entry, "loader")
CALL(sound_send_queue, "send")
CALL(card_frame_update, "card_frame")

/* every step ends in these two */
static int covers, times;

void fade_draw_cover(void)
{
    covers++;
}

void play_time_count(void)
{
    times++;
}

int logo_step(void)
{
    return answer;
}

Sint16 title_step(void)
{
    return answer;
}

Sint16 stage_select_step(void)
{
    return answer;
}

Sint16 stage_step_action(void)
{
    called("action");
    return answer;
}

Sint16 stage_step_field(void)
{
    called("field");
    return answer;
}

enum stage_group stage_begin(void)
{
    called("begin");
    return group;
}

enum stage_group stage_group(void)
{
    return group;
}

int demo_next_mode(void)
{
    return demo_answer;
}

int movie_play(int list)
{
    called_with("movie", list);
    return movie_answer;
}

void pad_enable_player(Uint8 player)
{
    called_with("pads", player);
}

void texture_load_regular(int set)
{
    called_with("regular", set);
}

int get_character(void)
{
    return character;
}

void set_character(Sint16 to)
{
    called_with("character", to);
}

void story_set_character(int to)
{
    called_with("story_character", to);
}

void story_set_next_stage(int section)
{
    called_with("section", section);
}

Bool event_flag_check(int flag)
{
    CHECK_INT(flag, FLAG_CLEAR_KNUCKLES);
    return knuckles_done;
}

int loader_read_prs(char *name, void *dest)
{
    CHECK_PTR(dest, MODULE_AREA);
    called(name);
    return 0;
}

/* the overlays, both at MODULE_AREA */

static int menus_start(enum menu_entrance *entrance)
{
    CHECK_PTR(entrance, &menu_entrance);
    called("start");
    return 0;
}

static int menus_end(void *unused)
{
    CHECK_PTR(unused, NULL);
    called("end");
    return 0;
}

static int menus_step(enum menu_entrance *entrance)
{
    CHECK_PTR(entrance, &menu_entrance);
    called("step");
    return answer;
}

static int page_start(void *unused)
{
    called("start");
    return summary_starts;
}

static int page_step(void *unused)
{
    called("step");
    return answer;
}

static int lesson_start(void *unused)
{
    called("tutorial_start");
    return 0;
}

static int lesson_step(void *unused)
{
    called("tutorial_step");
    return answer;
}

static int credits_start(void *unused)
{
    called("roll_start");
    return 0;
}

static int credits_step(void *unused)
{
    called("roll_step");
    return answer;
}

static void set_menus(void)
{
    dreamcast_map(0x0c900000, 0x10000);
    ADVERTISE->start = menus_start;
    ADVERTISE->end = menus_end;
    ADVERTISE->step = menus_step;
}

static void set_summary(void)
{
    dreamcast_map(0x0c900000, 0x10000);
    SUMMARY->start = page_start;
    SUMMARY->step = page_step;
    SUMMARY->tutorial_start = lesson_start;
    SUMMARY->tutorial_step = lesson_step;
    SUMMARY->staff_roll_start = credits_start;
    SUMMARY->staff_roll_step = credits_step;
    player_record = &record;
    record.section = 9;
}

/* the display. what display_reset_full and system_boot_init set */

static Uint32 control, texture_memory;
static Float clip_near, clip_far, cull_size;
static Angle perspective;
static Uint32 texture_count;
static int resolutions[2], resolution_count;

void njSetScreen(NJS_SCREEN *to)
{
    CHECK_PTR(to, &screen);
}

void njSetPerspective(Angle angle)
{
    perspective = angle;
}

void njInitView(NJS_VIEW *to)
{
    CHECK_PTR(to, &view);
}

void njSetView(NJS_VIEW *to)
{
    CHECK_PTR(to, &view);
}

void njInitTexture(NJS_TEXMEMLIST *list, Uint32 count)
{
    CHECK_PTR(list, texmemlist);
    texture_count = count;
}

void njSetBackColor(Uint32 a, Uint32 b, Uint32 c)
{
    CHECK_INT(a | b | c, 0);
}

void njTextureFilterMode(Int mode)
{
}

void njSuperSampleMode(Int mode)
{
}

void njTextureClampMode(Int mode)
{
}

void njTextureFlipMode(Int mode)
{
}

void njControl3D(Uint32 flag)
{
    control = flag;
}

void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
    CHECK_INT(and_attr, 0xffffffff);
    CHECK_INT(or_attr, NJD_FILTER_BILINEAR);
}

void njSetConstantMaterial(NJS_ARGB *color)
{
    CHECK_FLOAT(color->a, 0.0F);
    CHECK_FLOAT(color->r, 0.0F);
    CHECK_FLOAT(color->g, 0.0F);
    CHECK_FLOAT(color->b, 0.0F);
}

void njSetDepthQueue(Float from, Float to)
{
    CHECK_FLOAT(from, -1800.0F);
    CHECK_FLOAT(to, -2000.0F);
}

void njClipZ(Float from, Float to)
{
    clip_near = from;
    clip_far = to;
}

void njSetFogColor(Uint32 color)
{
}

void njSetFogDensity(Uint32 density)
{
}

void njGenerateFogTable(NJS_FOG_TABLE table)
{
    CHECK_PTR(table, fog_table);
}

void njSetFogTable(NJS_FOG_TABLE table)
{
    CHECK_PTR(table, fog_table);
}

void njFogEnable(void)
{
}

void njPolygonCullingMode(Int mode)
{
    CHECK_INT(mode, NJD_POLYGON_CULLINGSMALL);
}

void njPolygonCullingSize(Float size)
{
    cull_size = size;
}

void njPrintSize(Uint16 size)
{
    CHECK_INT(size, 16);
}

void njSetTextureMemorySize(Uint32 size)
{
    texture_memory = size;
}

void sbInitSystem(Int mode, Int frame, Int count)
{
    CHECK_INT(frame, NJD_FRAMEBUFFER_MODE_RGB565);
    CHECK_INT(count, 1);
    called("system");
    resolutions[resolution_count++ % 2] = mode;
}

void njSetBorderColor(Uint32 color)
{
}

void frame_pacing_init(int interval, int steps)
{
    called_with("pace", (interval * 10) + steps);
}

void njInitTextureBuffer(Sint8 *buffer, Uint32 size)
{
    CHECK_PTR(buffer, texture_buffer);
    CHECK_INT(size, 0x40000);
}

void njInitVertexBuffer(Sint32 op, Sint32 om, Sint32 tp, Sint32 tm, Sint32 pt)
{
    CHECK_INT(op, -1);
    CHECK_INT(tp, 0x20000);
    CHECK_INT(pt, 0x8000);
}

void njInitPrint(Uint32 *texture, Uint32 size, Uint32 attr)
{
}

void njInit3D(NJS_VERTEX_BUF *buffer, Int count)
{
    CHECK_PTR(buffer, texture_buffer);
    CHECK_INT(count, 4096);
}

void njInitShape(Float *buffer)
{
    CHECK_PTR(buffer, shape_buffer);
}

static NJS_PERIPHERAL ports[4];

const NJS_PERIPHERAL *njGetPeripheral(Uint32 port)
{
    return port == NJD_PORT_A0   ? &ports[0]
           : port == NJD_PORT_B0 ? &ports[1]
           : port == NJD_PORT_C0 ? &ports[2]
           : port == NJD_PORT_D0 ? &ports[3]
                                 : NULL;
}

void ADXT_ConfigVsyncSvr(Sint32 flag)
{
    CHECK_INT(flag, 0);
}

static GDFS_ERRFUNC error_hook;

void gdFsEntryErrFuncAll(GDFS_ERRFUNC func, void *object)
{
    error_hook = func;
    CHECK_PTR(object, NULL);
}

static int cable;

#ifdef SA_US
static int boot_data, boot_data_set, card_drive = -1, languages_read, language,
                                     config_result, language_result, busy;

int us_video_cable_8c10c07e(void)
{
    return cable;
}

Sint16 us_boot_data_get_8c10ba1e(void)
{
    return boot_data;
}

void us_boot_data_set_8c10ba12(Sint16 data)
{
    called_with("boot_data", data);
}

void us_sofdec_finish_8c644de4(void)
{
    called("sofdec-");
}

void us_menu_enter_8c09340c(void)
{
    called("us_menu");
}

Sint32 syCfgInit(void *work)
{
    return config_result;
}

Sint32 syCfgExit(void)
{
    languages_read++;
    return 0;
}

Sint32 syCfgGetLanguage(Sint32 *to)
{
    *to = language;
    return language_result;
}

Sint32 buStat(Sint32 drive)
{
    return busy-- > 0 ? -1 : 0;
}

Sint32 buGetDiskInfo(Sint32 drive, BUS_DISKINFO *info)
{
    return drive == card_drive ? BUD_ERR_OK : (Sint32)BUD_ERR_NO_DISK;
}

static void alert_start(void)
{
    called("card_start");
}

static void alert_end(void)
{
    called("card_end");
}

static int alert_step(void)
{
    called("card_step");
    return answer;
}

static void video_start(void)
{
    called("video_start");
}

static void video_end(void)
{
    called("video_end");
}

static int video_step(void)
{
    called("video_step");
    return answer;
}

static void set_alerts(void)
{
    dreamcast_map(0x0c900000, 0x10000);
    US_ALERT->card_start = alert_start;
    US_ALERT->card_end = alert_end;
    US_ALERT->card_step = alert_step;
    US_ALERT->video_start = video_start;
    US_ALERT->video_end = video_end;
    US_ALERT->video_step = video_step;
}
#else
SYE_CBL_CABLE syCblCheckCable(void)
{
    return cable;
}
#endif

static int stepped; /* what the last step gave */

/* run mode's step with its function's answer */
static int step(int mode, int with)
{
    calls[0] = 0;
    game_mode = mode;
    answer = with;
    stepped = game_mode_step();
    return stepped;
}

#define CLEARED "regular- characters- exit_texture reset"
/* the way back to the menus */
#define TO_MENUS CLEARED " menu_begin"

#define CHECK_MODE(mode, said)                                                 \
    do {                                                                       \
        CHECK_STR(calls, said);                                                \
        CHECK_INT(stepped, 0); /* it stays, or its answer is used up */        \
        CHECK_INT(game_mode, mode);                                            \
    } while (0)

#define CHECK_MENUS(said, from)                                                \
    do {                                                                       \
        CHECK_MODE(GAME_MODE_MENU, said);                                      \
        CHECK_INT(menu_entrance, from);                                        \
        menu_entrance = 77;                                                    \
    } while (0)

/* the logo, the title and the stage select */

TEST(the_logo_goes_to_the_menus_or_the_opening)
{
    menu_entrance = 77;
    movie_request = 4;
    CHECK_INT(step(GAME_MODE_LOGO, 0), 0);
    CHECK_MODE(GAME_MODE_LOGO, "");
    CHECK_INT(covers, 1);
    CHECK_INT(times, 1);
    step(GAME_MODE_LOGO, LOGO_ADVERTISE);
    CHECK_MENUS("menu_begin", MENU_FROM_TOP);
    CHECK_INT(movie_request, 4);
    step(GAME_MODE_LOGO, LOGO_MOVIE);
    CHECK_MODE(GAME_MODE_MOVIE, "");
    CHECK_INT(movie_request, 0);
}

TEST(the_title_starts_a_stage_or_the_select)
{
    draw_off = TRUE;
    step(GAME_MODE_TITLE, 0);
    CHECK_MODE(GAME_MODE_TITLE, "scan enable");
    CHECK_INT(draw_off, FALSE);
    step(GAME_MODE_TITLE, TITLE_PLAY);
    CHECK_MODE(GAME_MODE_FIELD, "regular:0 begin scan enable");
    CHECK_INT(draw_off, TRUE);
    group = STAGE_GROUP_ACTION;
    step(GAME_MODE_TITLE, TITLE_PLAY);
    CHECK_INT(game_mode, GAME_MODE_ACTION);
    step(GAME_MODE_TITLE, TITLE_STAGE_SELECT);
    CHECK_MODE(GAME_MODE_STAGE_SELECT, "select_start scan enable");
}

TEST(the_select_starts_a_stage)
{
    CHECK_INT(step(GAME_MODE_STAGE_SELECT, 0), 0);
    CHECK_MODE(GAME_MODE_STAGE_SELECT, "");
    CHECK_INT(step(GAME_MODE_STAGE_SELECT, SELECT_STEP_PICKED), 0);
    CHECK_MODE(GAME_MODE_FIELD, "regular:0 begin");
    group = STAGE_GROUP_ACTION;
    step(GAME_MODE_STAGE_SELECT, SELECT_STEP_PICKED);
    CHECK_INT(game_mode, GAME_MODE_ACTION);
    /* its reset is the step's only answer */
    CHECK_INT(step(GAME_MODE_STAGE_SELECT, SELECT_STEP_RESET), -1);
    CHECK_INT(stepped, -1); /* the select, left, gives its answer on */
    stepped = 0;
    CHECK_MODE(GAME_MODE_STAGE_SELECT, "");
}

/* the stages */

static void check_stage(int mode, const char *own, int others_group,
                        int others_mode)
{
    char text[128];

    menu_entrance = 77;
    CHECK_INT(step(mode, 0), 0);
    CHECK_MODE(mode, own);
    CHECK_INT(step(mode, STAGE_STEP_RESET), 0);
    snprintf(text, sizeof text, "%s " TO_MENUS, own);
    CHECK_MENUS(text, MENU_FROM_TOP);
    step(mode, others_group);
    CHECK_MODE(others_mode, own);
    demo_answer = 0;
    step(mode, STAGE_STEP_QUIT);
    CHECK_MENUS(text, MENU_FROM_TOP);
    demo_answer = GAME_MODE_LOGO;
    step(mode, STAGE_STEP_QUIT);
    snprintf(text, sizeof text, "%s " CLEARED, own);
    CHECK_MODE(GAME_MODE_LOGO, text);
    CHECK_INT(menu_entrance, 77);
    step(mode, STAGE_STEP_STAFF_ROLL);
    CHECK_MODE(GAME_MODE_STAFF_ROLL, text);
}

TEST(an_action_stage_hands_over)
{
    check_stage(GAME_MODE_ACTION, "action", STAGE_GROUP_FIELD, GAME_MODE_FIELD);
    /* its own group is no reason to */
    step(GAME_MODE_ACTION, STAGE_GROUP_ACTION);
    CHECK_INT(game_mode, GAME_MODE_ACTION);
}

TEST(a_field_hands_over)
{
    check_stage(GAME_MODE_FIELD, "field", STAGE_GROUP_ACTION, GAME_MODE_ACTION);
    step(GAME_MODE_FIELD, STAGE_GROUP_FIELD);
    CHECK_INT(game_mode, GAME_MODE_FIELD);
}

TEST(a_trial_ends_in_the_menus)
{
    menu_entrance = 77;
    step(GAME_MODE_TRIAL, 0);
    CHECK_MODE(GAME_MODE_TRIAL, "action");
    CHECK_INT(step(GAME_MODE_TRIAL, STAGE_STEP_RESET), 0);
    CHECK_MENUS("action " CLEARED " pads:2 menu_begin", MENU_FROM_TOP);
    step(GAME_MODE_TRIAL, STAGE_GROUP_FIELD);
    CHECK_MENUS("action pads:2", MENU_FROM_TRIAL);
    step(GAME_MODE_TRIAL, STAGE_STEP_QUIT);
    CHECK_MENUS("action pads:2", MENU_FROM_TRIAL);
}

TEST(a_movie_goes_to_the_menus_or_a_stage)
{
    movie_request = 6;
    movie_answer = 1;
    menu_entrance = 77;
    step(GAME_MODE_MOVIE, 0);
    CHECK_MENUS("movie:6 " TO_MENUS, MENU_FROM_TOP);
    movie_answer = -1;
    step(GAME_MODE_MOVIE, 0);
    CHECK_MENUS("movie:6 " TO_MENUS, MENU_FROM_TOP);
    movie_answer = 0;
    step(GAME_MODE_MOVIE, 0);
    CHECK_MODE(GAME_MODE_FIELD, "movie:6 " CLEARED " regular:0 begin");
    CHECK_INT(draw_off, TRUE);
    group = STAGE_GROUP_ACTION;
    step(GAME_MODE_MOVIE, 0);
    CHECK_INT(game_mode, GAME_MODE_ACTION);
}

/* the menus */

TEST(the_menus_load_then_run)
{
    set_menus();
    last_story = TRUE;
    step(GAME_MODE_MENU, 0);
#ifdef SA_US
    CHECK_MODE(GAME_MODE_MENU_RUN, "advertise.prs start us_menu step");
    CHECK_INT(last_story, FALSE);
#else
    CHECK_MODE(GAME_MODE_MENU_RUN, "advertise.prs start step");
    CHECK_INT(last_story, TRUE);
#endif
    step(GAME_MODE_MENU_RUN, 0);
    CHECK_MODE(GAME_MODE_MENU_RUN, "step");
}

TEST(each_menu_choice_has_its_way)
{
    set_menus();
    character = 5;
    menu_entrance = 77;
    step(GAME_MODE_MENU_RUN, OVERLAY_BACK);
    CHECK_MODE(GAME_MODE_TITLE, "step end title_setup");
    CHECK_INT(step(GAME_MODE_MENU_RUN, OVERLAY_RESET), 0);
    CHECK_MENUS("step " TO_MENUS, MENU_FROM_TOP);
    step(GAME_MODE_MENU_RUN, MENU_TRIAL);
    CHECK_MODE(GAME_MODE_TRIAL,
               "step end fade_out regular:0 character:5 begin hud_reset "
               "times_clear");
    CHECK_INT(draw_off, TRUE);
    draw_off = FALSE;
    step(GAME_MODE_MENU_RUN, OVERLAY_DONE);
    CHECK_MODE(GAME_MODE_TRIAL, "step end regular:0 begin");
    CHECK_INT(draw_off, TRUE);
    step(GAME_MODE_MENU_RUN, MENU_ADVENTURE);
    CHECK_MODE(GAME_MODE_SUMMARY, "step end");
    step(GAME_MODE_MENU_RUN, MENU_TUTORIAL);
    CHECK_MODE(GAME_MODE_TUTORIAL, "step end");
    step(GAME_MODE_MENU_RUN, MENU_STAFF_ROLL);
    CHECK_MODE(GAME_MODE_STAFF_ROLL, "step end");
    step(GAME_MODE_MENU_RUN, MENU_UNK_106);
    CHECK_MODE(GAME_MODE_MENU_RUN, "step");
    step(GAME_MODE_MENU_RUN, 55);
    CHECK_MODE(GAME_MODE_MENU_RUN, "step");
    step(GAME_MODE_MENU_RUN, MENU_DEMO);
    CHECK_MODE(GAME_MODE_FIELD, "step demo_advance regular:0 begin");
    group = STAGE_GROUP_ACTION;
    step(GAME_MODE_MENU_RUN, MENU_DEMO);
    CHECK_INT(game_mode, GAME_MODE_ACTION);
    CHECK_INT(game_leaving, FALSE);
    step(GAME_MODE_MENU_RUN, MENU_INTERNET);
    CHECK_MODE(GAME_MODE_MENU_RUN, "step stream-");
    CHECK_INT(game_leaving, TRUE);
    covers = 0;
    CHECK_INT(step(GAME_MODE_MENU_RUN, MENU_EXIT), 0);
    CHECK_MODE(GAME_MODE_MENU_RUN, "step exit_system boot_rom");
    CHECK_INT(covers, 0);
}

/* the summary, the tutorial and the staff roll */

#define STORY "story character:5 story_character:5 section:9 regular:0"

TEST(the_summary_goes_to_the_story)
{
    set_summary();
    character = 5;
    menu_entrance = 77;
    step(GAME_MODE_SUMMARY, 0);
    CHECK_MODE(GAME_MODE_SUMMARY_RUN, "summary.prs start step");
    step(GAME_MODE_SUMMARY_RUN, OVERLAY_DONE);
    CHECK_MODE(GAME_MODE_FIELD, "step hud_reset save_load " STORY);
    CHECK_INT(draw_off, TRUE);
    group = STAGE_GROUP_ACTION;
    step(GAME_MODE_SUMMARY_RUN, OVERLAY_DONE);
    CHECK_INT(game_mode, GAME_MODE_ACTION);
    step(GAME_MODE_SUMMARY_RUN, OVERLAY_BACK);
    CHECK_MENUS("step", MENU_FROM_SUMMARY);
    CHECK_INT(step(GAME_MODE_SUMMARY_RUN, OVERLAY_RESET), 0);
    CHECK_MENUS("step " TO_MENUS, MENU_FROM_TOP);
}

TEST(a_story_without_a_page_starts_at_once)
{
    set_summary();
    character = 5;
    summary_starts = OVERLAY_EMPTY;
    group = STAGE_GROUP_ACTION;
    step(GAME_MODE_SUMMARY, 0);
    CHECK_MODE(GAME_MODE_FIELD, "summary.prs start hud_reset save_load " STORY);
    CHECK_INT(draw_off, TRUE);
}

TEST(knuckles_story_opens_with_a_movie)
{
    set_summary();
    character = CHARACTER_KNUCKLES;
    summary_starts = OVERLAY_EMPTY;
    menu_entrance = 77;
    step(GAME_MODE_SUMMARY, 0);
    CHECK_MODE(GAME_MODE_FIELD,
               "summary.prs start hud_reset save_load movie:5 story "
               "character:3 story_character:3 section:9 regular:0");
    movie_answer = -1;
    step(GAME_MODE_SUMMARY, 0);
    CHECK_MENUS("summary.prs start hud_reset save_load movie:5 " TO_MENUS,
                MENU_FROM_TOP);
    knuckles_done = TRUE;
    step(GAME_MODE_SUMMARY, 0);
    CHECK_MODE(GAME_MODE_FIELD,
               "summary.prs start hud_reset save_load story "
               "character:3 story_character:3 section:9 regular:0");
}

TEST(the_tutorial_goes_on_to_the_summary)
{
    set_summary();
    menu_entrance = 77;
    step(GAME_MODE_TUTORIAL, 0);
    CHECK_MODE(GAME_MODE_TUTORIAL_RUN,
               "summary.prs tutorial_start tutorial_step");
    step(GAME_MODE_TUTORIAL_RUN, OVERLAY_DONE);
    CHECK_MODE(GAME_MODE_SUMMARY, "tutorial_step");
    step(GAME_MODE_TUTORIAL_RUN, OVERLAY_BACK);
    CHECK_MENUS("tutorial_step", MENU_FROM_SUMMARY);
    CHECK_INT(step(GAME_MODE_TUTORIAL_RUN, OVERLAY_RESET), 0);
    CHECK_MENUS("tutorial_step " TO_MENUS, MENU_FROM_TOP);
}

TEST(the_staff_roll_goes_on_to_the_logo)
{
    set_summary();
    draw_off = TRUE;
    menu_entrance = 77;
    step(GAME_MODE_STAFF_ROLL, 0);
    CHECK_MODE(GAME_MODE_STAFF_ROLL_RUN, "summary.prs roll_start roll_step");
    CHECK_INT(draw_off, FALSE);
    step(GAME_MODE_STAFF_ROLL_RUN, OVERLAY_DONE);
    CHECK_MODE(GAME_MODE_LOGO, "roll_step logo_start");
    step(GAME_MODE_STAFF_ROLL_RUN, OVERLAY_BACK);
    CHECK_MENUS("roll_step", MENU_FROM_SUMMARY);
    CHECK_INT(step(GAME_MODE_STAFF_ROLL_RUN, OVERLAY_RESET), 0);
    CHECK_MENUS("roll_step " TO_MENUS, MENU_FROM_TOP);
}

TEST(a_mode_without_a_step_stays)
{
    CHECK_INT(step(6, 1), 0);
    CHECK_MODE(6, "");
    CHECK_INT(covers, 1);
}

/* the boot */

#ifdef SA_US
TEST(the_boot_asks_for_a_card_without_one)
{
    set_alerts();
    step(GAME_MODE_BOOT, 0);
    CHECK_MODE(GAME_MODE_CARD_ALERT, "new_game boot_finish");
    step(GAME_MODE_CARD_ALERT, 0);
    CHECK_MODE(GAME_MODE_CARD_ALERT_RUN, "alertwnd.prs card_start card_step");
    step(GAME_MODE_CARD_ALERT_RUN, 1);
    CHECK_MODE(GAME_MODE_VIDEO_ALERT, "card_step card_end boot_finish");
    for (card_drive = 0; card_drive < 8; card_drive++) {
        step(GAME_MODE_BOOT, 0);
        CHECK_MODE(GAME_MODE_VIDEO_ALERT, "new_game boot_finish");
    }
}

TEST(a_pal_console_asks_for_its_mode)
{
    set_alerts();
    step(GAME_MODE_VIDEO_ALERT, 0);
    CHECK_MODE(GAME_MODE_LOGO_WAIT, "");
    cable_mode = 2;
    boot_data = 1;
    step(GAME_MODE_VIDEO_ALERT, 0);
    CHECK_MODE(GAME_MODE_LOGO_WAIT, "");
    boot_data = 0;
    step(GAME_MODE_VIDEO_ALERT, 0);
    CHECK_MODE(GAME_MODE_VIDEO_ALERT_RUN,
               "alertwnd.prs video_start video_step");
    step(GAME_MODE_VIDEO_ALERT_RUN, 1);
    CHECK_MODE(GAME_MODE_LOGO_WAIT, "video_step video_end");
    step(GAME_MODE_LOGO_WAIT, 1);
    CHECK_MODE(GAME_MODE_LOGO_START, "");
    step(GAME_MODE_LOGO_START, 0);
    CHECK_MODE(GAME_MODE_LOGO, "boot_init");
}

TEST(the_languages_come_from_the_console)
{
    static const Uint8 languages[] = {0, 1, 4, 2, 3, 1, 1};
    int i;

    for (i = 0; i < 7; i++) {
        language = i;
        calls[0] = 0;
        system_boot_init();
        CHECK_INT(us_language_8c754bfc, languages[i]);
        CHECK_INT(us_voice_language_8c754c00, i != 0);
    }
    CHECK_INT(languages_read, 7);
    /* without its settings, they stay */
    calls[0] = 0;
    us_language_8c754bfc = 9;
    language_result = -1;
    system_boot_init();
    CHECK_INT(us_language_8c754bfc, 9);
    CHECK_INT(us_voice_language_8c754c00, 1);
    calls[0] = 0;
    us_voice_language_8c754c00 = 9;
    config_result = -1;
    system_boot_init();
    CHECK_INT(us_voice_language_8c754c00, 9);
    CHECK_INT(languages_read, 8);
}

TEST(the_mode_follows_the_cable_and_the_last_boot)
{
    static const struct {
        int cable, data, mode, resolution;
    } cases[] = {
        {1, 2, 2, NJD_RESOLUTION_VGA},
        {0, 0, 0, NJD_RESOLUTION_640x480_NTSCNI},
        {0, 1, 0, NJD_RESOLUTION_640x480_NTSCNI},
        {0, 2, 1, 0x3a},
        {2, 0, 1, 0x3a},
        {2, 1, 0, NJD_RESOLUTION_640x480_NTSCNI},
        {2, 2, 1, 0x3a},
    };
    unsigned i;

    for (i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        calls[0] = 0;
        resolution_count = 0;
        cable = cases[i].cable;
        boot_data = cases[i].data;
        system_boot_init();
        CHECK_INT(cable_mode, cases[i].cable);
        CHECK_INT(us_video_mode_8c754c04, cases[i].mode);
        CHECK_INT(resolutions[0], cases[i].resolution);
    }
}
#else
TEST(the_boot_goes_to_the_logo)
{
    step(GAME_MODE_BOOT, 0);
    CHECK_MODE(GAME_MODE_LOGO, "new_game boot_init boot_finish");
}

TEST(the_mode_follows_the_cable)
{
    cable = SYE_CBL_CABLE_VGA;
    system_boot_init();
    CHECK_INT(resolutions[0], NJD_RESOLUTION_VGA);
    cable = SYE_CBL_CABLE_VBS;
    calls[0] = 0;
    system_boot_init();
    CHECK_INT(cable_mode, SYE_CBL_CABLE_VBS);
    CHECK_INT(resolutions[1], NJD_RESOLUTION_640x480_NTSCNI);
}
#endif

TEST(the_boot_sets_up_the_system_and_the_display)
{
    int first;

    dat_8c78b4d8 = dat_8c78b4dc = 3;
    system_boot_init();
    CHECK_STR(calls, "system pace:22 sound reset vmu card");
    CHECK_INT(dat_8c78b4d8 + dat_8c78b4dc, 0);
    CHECK_INT(texture_memory, 0x11c000);
    CHECK_PTR(per_info[0], &ports[0]);
    CHECK_PTR(per_info[1], &ports[1]);
    CHECK_PTR(per_info[2], &ports[2]);
    CHECK_PTR(per_info[3], &ports[3]);
    CHECK_FLOAT(screen.w, 640.0F);
    CHECK_FLOAT(screen.h, 480.0F);
    CHECK_FLOAT(screen.cx, 320.0F);
    CHECK_FLOAT(screen.cy, 240.0F);
    CHECK_INT(perspective, NJM_DEG_ANG(70));
    CHECK_INT(texture_count, TEXTURE_COUNT);
    CHECK_FLOAT(clip_near, -3.0F);
    CHECK_FLOAT(clip_far, -3000.0F);
    CHECK_FLOAT(cull_size, 0.05F);
    CHECK((control & NJD_CONTROL_3D_MODEL_CLIP) != 0);
    /* the random numbers start over */
    first = rand();
    display_reset_full();
    CHECK_INT(rand(), first);
}

TEST(a_new_game_starts_at_the_boot_mode)
{
    loader_error_flag = TRUE;
    game_mode = GAME_MODE_FIELD;
#ifdef SA_US
    busy = 3;
#endif
    game_init();
    CHECK_INT(game_mode, GAME_MODE_BOOT);
    CHECK_INT(loader_error_flag, FALSE);
    CHECK(error_hook == loader_note_error);
    CHECK_INT(stub_calls("frame_wait"), -1);
    CHECK_INT(frames, 2);
#ifdef SA_US
    CHECK_INT(busy, -1);
    CHECK_STR(calls, "sofdec system pace:22 sound reset vmu card adx queue");
#else
    CHECK_STR(calls,
              "sofdec system pace:22 sound reset vmu card adx queue history");
#endif
}

/* the loop, a frame at a time */

static int vmu_frames;

void vmu_frame_update(enum game_mode mode)
{
    CHECK_INT(mode, game_mode);
    vmu_frames++;
}

int card_notice_busy(void)
{
    return notice;
}

void frame_wait(void)
{
    frames++;
    if (frames == leave_after) {
        game_leave();
    }
}

static int loader_sectors;

GDFS gdFsOpen(const char *name, GDFS_DIRREC directory)
{
    called(name);
    return (GDFS)&frames;
}

Bool gdFsGetFileSize(GDFS file, Sint32 *size)
{
    *size = 5000;
    return TRUE;
}

void gdFsClose(GDFS file)
{
    called("close");
}

Sint32 gdFsChangeDir(const char *name)
{
    called(name);
    return 0;
}

void loader_must_read(GDFS file, const char *name, Sint32 sectors, void *dest)
{
    CHECK_PTR(dest, loader_buffer);
    loader_sectors = sectors;
}

SOUND_DONE sound_kill_all(void)
{
    /* the frames' calls are the loop's */
    calls[0] = 0;
    called("silence");
#ifdef SA_US
    return 0;
#endif
}

TEST(the_loop_runs_until_the_game_leaves)
{
    /* two at the boot, then three */
    leave_after = 5;
    card_saving = 0;
#ifdef SA_US
    cable = cable_mode = 2;
    boot_data = 2;
#endif
    /* a mode of no calls */
    notice = -1;
    game_main();
    CHECK_INT(covers, 0);
    CHECK_INT(vmu_frames, 3);
#ifdef SA_US
    CHECK_STR(calls,
              "silence stream- .. boot_data:2 sofdec- sofdec system pace:22 "
              "sound reset vmu card adx queue");
    CHECK_INT(frames, 7);
#else
    CHECK_STR(calls, "silence stream- .. loader.bin close regular- "
                     "characters- exit_texture exit_system loader");
    CHECK_INT(loader_sectors, 3);
    CHECK_INT(frames, 5);
#endif
}

TEST(a_frame_steps_the_mode_unless_a_notice_is_up)
{
    leave_after = 4;
    card_saving = 2;
#ifdef SA_US
    card_drive = 0;
#endif
    game_main();
    CHECK_INT(covers, 2);
    /* a card's write keeps the VMU's screen as it is */
    CHECK_INT(vmu_frames, 0);
}

TEST(the_textures_go_as_the_game_does)
{
    game_release_textures();
    CHECK_STR(calls, "regular- characters- exit_texture");
    calls[0] = 0;
    game_shutdown();
    CHECK_STR(calls, "regular- characters- exit_texture exit_system");
    calls[0] = 0;
    texture_release_all();
    CHECK_STR(calls, "all-");
}
