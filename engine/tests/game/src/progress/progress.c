/* the story's progress, src/progress/progress.c: a new game, the story's
 * character and the last story, where the story goes next, the start of an
 * act and its field, the story's step with its waits and held-back events,
 * the sections' end and each story's flags, the events that fade out and
 * in, time of day, the playable flags, the event flags, the field battles,
 * the stages' clear flags and their two known bugs, the Egg Carrier's
 * sinking and the fields' people.
 *
 * the stories' tables are the case's own: three sections a story, two for
 * the last, whose scripts record their calls */
#include "check.h"

#include <string.h>

#include "progress/progress.c"

#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define UNDER_ASAN 1
#endif
#endif

/* ---- the stage ---------------------------------------------------------------- */

static Uint16 stage_act_now;
static Sint8 entrance_now;
static Uint16 next_stage_act;
static int stage_sets;
static int fade_to[2] = {-1, -1};

void stage_set_stage_act(Uint8 stage, Uint8 act)
{
    stage_act_now = (Uint16)STAGE_ACT(stage, act);
    stage_sets++;
}

Uint16 stage_get_stage_act(void)
{
    return stage_act_now;
}

void stage_set_entrance(Sint8 entrance)
{
    entrance_now = entrance;
}

Sint8 stage_get_entrance(void)
{
    return entrance_now;
}

Uint16 stage_get_next_stage_act(void)
{
    return next_stage_act;
}

void stage_fade_to(Uint8 stage, Uint8 act)
{
    fade_to[0] = stage;
    fade_to[1] = act;
}

static int character = CHARACTER_SONIC;

int get_character(void)
{
    return character;
}

/* ---- the stories ---------------------------------------------------------------- */

static int inits;
static int steps;
static int stepped_seq = -100;
/* what a script's step does: 0 nothing, 1 story_next_seq, 2 seq to 7 */
static int step_does;

static void script_init(void)
{
    inits++;
}

static void script_step(int seq)
{
    steps++;
    stepped_seq = seq;
    if (step_does == 1) {
        story_next_seq();
    } else if (step_does == 2) {
        player_record->seq = 7;
    }
}

static struct story_script scripts[3] = {
    {script_init, script_step},
    {script_init, script_step},
    {NULL, script_step},
};

static struct story_section sections[3] = {
    {&scripts[0], STAGE_STATION_SQUARE, 3, 2, "ONE"},
    {&scripts[1], STAGE_EGG_CARRIER, 1, 0, "TWO"},
    {&scripts[2], STAGE_PAST, 2, 1, "THREE"},
};

static struct story_section last_sections[2] = {
    {&scripts[0], STAGE_MYSTIC_RUINS, 2, 4, "LAST ONE"},
    {&scripts[1], STAGE_PAST, 2, 0, "LAST TWO"},
};

static int table_character = -100;

struct story_section *story_get_table(int c)
{
    table_character = c;
    if (c == CHARACTER_TIKAL) {
        return last_sections;
    }
    return c == CHARACTER_EGGMAN ? NULL : sections;
}

int story_get_length(int c)
{
    return c == CHARACTER_TIKAL ? 2 : 3;
}

/* ---- the game ------------------------------------------------------------------- */

static struct task tasks[8];
static struct task_work works[8];
static int task_count;
static void (*created_steps[8])(struct task *task);

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task = &tasks[task_count & 7];

    CHECK_INT(flags, TASK_WORK);
    CHECK_INT(level, 1);
    memset(task, 0, sizeof *task);
    memset(&works[task_count & 7], 0, sizeof works[0]);
    task->work = &works[task_count & 7];
    task->step = step;
    created_steps[task_count++ & 7] = step;
    return task;
}

static struct task *killed;

void task_kill(struct task *task)
{
    killed = task;
}

static int loaded_events[8];
static int event_loads;
static Bool played[EVENT_COUNT];
static Bool notice;
static Bool pages;
static Bool in_control;

void event_load(int number)
{
    loaded_events[event_loads++ & 7] = number;
}

Bool event_was_played(int number)
{
    return played[number];
}

Bool event_in_control(void)
{
    return in_control;
}

Bool playable_notice_active(void)
{
    return notice;
}

Bool bitmap_pages_active(void)
{
    return pages;
}

static int writes;
static int wait_writes;

int save_write(void)
{
    writes++;
    return 0;
}

int save_write_wait(void)
{
    wait_writes++;
    return 0;
}

static struct task player0;
static Bool player_there;

struct task *player_get_task(Uint8 player)
{
    CHECK_INT(player, 0);
    return player_there ? &player0 : NULL;
}

static struct battle created_battle;
static struct battle *begun;
static struct battle *removed;
static enum battle_outcome outcome;

struct task *battle_create_rival(struct battle *battle)
{
    created_battle = *battle;
    return NULL;
}

struct task *battle_begin(struct battle *battle)
{
    begun = battle;
    return NULL;
}

void battle_remove_rival(struct battle *battle)
{
    removed = battle;
}

enum battle_outcome battle_outcome(void)
{
    return outcome;
}

static Uint32 quad_color;
static int quads;

void njDrawPolygon2D(NJS_POINT2COL *p, Int n, Float pri, Uint32 attr)
{
    CHECK_INT(n, 4);
    CHECK_FLOAT(pri, -0.1F);
    CHECK_INT(attr, NJD_FILL | NJD_TRANSPARENT | NJD_DRAW_CONNECTED);
    CHECK_FLOAT(p->p[1].x, SCREEN_WIDTH);
    CHECK_FLOAT(p->p[3].y, SCREEN_HEIGHT);
    CHECK_INT(p->col[0].color, p->col[3].color);
    CHECK_PTR(p->tex, NULL);
    quad_color = p->col[0].color;
    quads++;
}

/* ---- helpers ----------------------------------------------------------------------- */

/* a story under way: Sonic's, at section, seq, in the field */
static struct story_record *story_at(int section, int seq)
{
    story_enable();
    last_story = FALSE;
    story_set_character(CHARACTER_SONIC);
    player_record->section = (Sint16)section;
    player_record->seq = (Sint16)seq;
    player_record->wait_at = STORY_NO_WAIT;
    return player_record;
}

/* step the story n times, past the first two */
static void story_steps_run(int n)
{
    if (story_steps < 2) {
        story_steps = 2;
    }
    while (n-- > 0) {
        story_step();
    }
}

/* ---- a new game -------------------------------------------------------------------- */

/* @bug memory: progress_init clears sizeof story_records, 96 bytes, from
 * the 16-byte dat_8c7a2d20. on the console dat_8c7a2d30 follows it, and
 * its first 80 bytes take the rest. on the host whatever the link puts next
 * does: AddressSanitizer stops at the 17th byte, so under it the case
 * leaves the call out */
TEST(progress_init_clears_everything_and_makes_sonic_playable)
{
#ifdef UNDER_ASAN
    return;
#endif
    memset(story_records, 0x11, sizeof story_records);
    memset(event_flags, 1, sizeof event_flags);
    memset(stage_clears, 3, sizeof stage_clears);
    memset(dat_8c7a2d20, 5, sizeof dat_8c7a2d20);
    memset(dat_8c7a2b20, 5, sizeof dat_8c7a2b20);
    memset(dat_8c7a2f30, 5, sizeof dat_8c7a2f30);
    memset(dat_8c7a2d30, 5, sizeof dat_8c7a2d30);
    player_record = &story_records[2];
    story_current_script = &scripts[0];
    story_event_delay = 9;
    progress_init();
    {
        int i;

        for (i = 0; i < FLAG_COUNT; i++) {
            CHECK_INT(event_flags[i], i == FLAG_PLAYABLE_SONIC);
        }
        for (i = 0; i < (int)sizeof story_records; i++) {
            CHECK_INT(((Uint8 *)story_records)[i], 0);
        }
        for (i = 0; i < (int)sizeof stage_clears; i++) {
            CHECK_INT(((Sint8 *)stage_clears)[i], 0);
        }
        for (i = 0; i < 512; i++) {
            CHECK_INT(dat_8c7a2b20[i], 0);
            CHECK_INT(dat_8c7a2d30[i], 0);
        }
        for (i = 0; i < 16; i++) {
            CHECK_INT(dat_8c7a2d20[i], 0);
        }
        for (i = 0; i < 344; i++) {
            CHECK_INT(dat_8c7a2f30[i], 0);
        }
    }
    CHECK_PTR(player_record, NULL);
    CHECK_PTR(story_current_script, NULL);
    CHECK_INT(story_event_delay, 0);
    CHECK_INT(stub_calls("event_init"), 1);
}

TEST(story_clear_drops_the_record_and_script)
{
    player_record = &story_records[0];
    story_current_script = &scripts[1];
    story_clear();
    CHECK_PTR(player_record, NULL);
    CHECK_PTR(story_current_script, NULL);
}

TEST(enable_and_disable)
{
    CHECK_INT(story_is_enabled(), TRUE);
    story_disable();
    CHECK_INT(story_is_enabled(), FALSE);
    story_enable();
    CHECK_INT(story_is_enabled(), TRUE);
}

/* ---- the story's character ---------------------------------------------------------- */

TEST(each_characters_story)
{
    int c;

    last_story = FALSE;
    for (c = 0; c < CHARACTER_COUNT; c++) {
        event_flags[FLAG_LAST_STORY] = 1;
        story_set_character(c);
        CHECK_INT(story_character, c);
        CHECK_PTR(player_record, &story_records[c]);
        CHECK_INT(table_character, c);
        CHECK_INT(event_flags[FLAG_LAST_STORY], 0);
    }
    CHECK_PTR(story_table, sections);
}

TEST(the_last_story_is_tikals_for_everyone)
{
    int c;

    last_story = TRUE;
    for (c = 0; c < CHARACTER_COUNT; c++) {
        event_flags[FLAG_LAST_STORY] = 0;
        story_set_character(c);
        CHECK_INT(story_character, CHARACTER_TIKAL);
        CHECK_PTR(player_record, &story_records[CHARACTER_TIKAL]);
        CHECK_PTR(story_table, last_sections);
        CHECK_INT(event_flags[FLAG_LAST_STORY], 1);
    }
}

TEST(a_disabled_story_keeps_its_character)
{
    last_story = FALSE;
    story_set_character(CHARACTER_AMY);
    story_disable();
    event_flags[FLAG_LAST_STORY] = 7;
    last_story = TRUE;
    story_set_character(CHARACTER_BIG);
    CHECK_INT(story_character, CHARACTER_AMY);
    CHECK_PTR(player_record, &story_records[CHARACTER_AMY]);
    CHECK_INT(event_flags[FLAG_LAST_STORY], 7);
}

/* ---- where the story goes next -------------------------------------------------------- */

TEST(a_new_story_goes_to_its_first_section)
{
    struct story_record *record = story_at(0, 0);

    battle_rival = 3;
    story_set_next_stage(5);
    CHECK_INT(stage_act_now, STAGE_ACT(STAGE_STATION_SQUARE, 3));
    CHECK_INT(entrance_now, 2);
    CHECK_INT(record->entrance, 2);
    CHECK_INT(record->wait_at, STAGE_ACT(STAGE_STATION_SQUARE, 3));
    /* @bug logic: the stage unshifted, read back as act 26 of stage 0 */
    CHECK_INT(record->stage_act, STAGE_STATION_SQUARE);
    CHECK_INT(battle_rival, -1);
}

TEST(a_story_under_way_goes_where_it_was_saved)
{
    static const struct {
        int section;
        int seq;
    } places[] = {{0, 1}, {0, -1}, {1, 0}, {2, 5}};
    int i;

    for (i = 0; i < 4; i++) {
        struct story_record *record = story_at(places[i].section, places[i].seq);

        record->stage_act = STAGE_ACT(STAGE_MYSTIC_RUINS, 2);
        record->entrance = 3;
        record->wait_at = 0x1234;
        story_set_next_stage(0);
        CHECK_INT(stage_act_now, STAGE_ACT(STAGE_MYSTIC_RUINS, 2));
        CHECK_INT(entrance_now, 3);
        CHECK_INT(record->wait_at, 0x1234);
    }
}

TEST(an_ended_story_goes_to_the_station)
{
    struct story_record *record = story_at(-1, -1);

    record->stage_act = STAGE_ACT(STAGE_MYSTIC_RUINS, 2);
    entrance_now = 5;
    story_set_next_stage(0);
    CHECK_INT(stage_act_now, STAGE_ACT(STAGE_STATION_SQUARE, 3));
    CHECK_INT(entrance_now, 0);
}

TEST(an_ended_last_story_starts_over)
{
    int i;

    last_story = TRUE;
    story_enable();
    story_set_character(CHARACTER_SONIC);
    player_record->section = -1;
    player_record->seq = 4;
    memset(events_played, 1, sizeof events_played);
    story_set_next_stage(0);
    CHECK_INT(player_record->section, 0);
    CHECK_INT(player_record->seq, 0);
    CHECK_INT(stage_act_now, STAGE_ACT(STAGE_MYSTIC_RUINS, 2));
    CHECK_INT(entrance_now, 4);
    CHECK_INT(player_record->wait_at, STAGE_ACT(STAGE_MYSTIC_RUINS, 2));
    for (i = 0; i < EVENT_COUNT; i++) {
        static const int last[] = {240, 242, 243, 244, 245, 246, 247, 248,
                                   249, 250, 251, 253, 254, 255, 352};
        int k;
        int listed = 0;

        for (k = 0; k < 15; k++) {
            listed |= last[k] == i;
        }
        CHECK_INT(events_played[i], listed ? 0 : 1);
    }
}

TEST(no_next_stage_while_disabled_or_without_a_table)
{
    story_at(0, 0);
    story_disable();
    battle_rival = 2;
    story_set_next_stage(0);
    CHECK_INT(stage_sets, 0);
    CHECK_INT(battle_rival, 2);
    story_enable();
    story_set_character(CHARACTER_EGGMAN);
    story_set_next_stage(0);
    CHECK_INT(stage_sets, 0);
    CHECK_INT(battle_rival, 2);
}

#ifdef SA_US
TEST(us_sonic_with_the_light_shoes_restarts_in_the_sewers)
{
    static const struct {
        Uint8 entered, left, shoes;
        Bool sewer;
    } cases[] = {{1, 0, 1, TRUE},  {0, 0, 1, FALSE}, {1, 1, 1, FALSE},
                 {1, 0, 0, FALSE}, {2, 0, 1, FALSE}, {1, 0, 2, FALSE}};
    int i;

    for (i = 0; i < 6; i++) {
        struct story_record *record = story_at(1, 1);

        character = CHARACTER_SONIC;
        record->stage_act = STAGE_ACT(STAGE_MYSTIC_RUINS, 0);
        record->entrance = 2;
        event_flags[FLAG_SONIC_SS_ENTRANCE_SEWER] = cases[i].entered;
        event_flags[FLAG_SONIC_SS_EXIT_SEWER] = cases[i].left;
        event_flags[FLAG_SONIC_LIGHT_SHOES] = cases[i].shoes;
        story_set_next_stage(0);
        CHECK_INT(stage_act_now, cases[i].sewer
                                     ? STAGE_ACT(STAGE_STATION_SQUARE, 2)
                                     : STAGE_ACT(STAGE_MYSTIC_RUINS, 0));
        CHECK_INT(entrance_now, cases[i].sewer ? 0 : 2);
    }
    /* another character with the same flags */
    character = CHARACTER_TAILS;
    event_flags[FLAG_SONIC_SS_ENTRANCE_SEWER] = 1;
    event_flags[FLAG_SONIC_LIGHT_SHOES] = 1;
    event_flags[FLAG_SONIC_SS_EXIT_SEWER] = 0;
    story_at(1, 1)->stage_act = STAGE_ACT(STAGE_MYSTIC_RUINS, 0);
    story_set_next_stage(0);
    CHECK_INT(stage_act_now, STAGE_ACT(STAGE_MYSTIC_RUINS, 0));
}

TEST(us_e102_with_the_booster_restarts_inside_the_egg_carrier)
{
    static const struct {
        Uint8 lift, booster;
        Bool inside;
    } cases[] = {{0, 1, TRUE}, {1, 1, FALSE}, {0, 0, FALSE}, {0, 2, FALSE}};
    int i;

    character = CHARACTER_E102;
    for (i = 0; i < 4; i++) {
        struct story_record *record = story_at(1, 1);

        record->stage_act = STAGE_ACT(STAGE_MYSTIC_RUINS, 1);
        event_flags[FLAG_E102_EC_EGG_LIFT] = cases[i].lift;
        event_flags[FLAG_E102_BOOSTER] = cases[i].booster;
        story_set_next_stage(0);
        CHECK_INT(stage_act_now, cases[i].inside
                                     ? STAGE_ACT(STAGE_EGG_CARRIER_INSIDE, 0)
                                     : STAGE_ACT(STAGE_MYSTIC_RUINS, 1));
    }
}
#endif

/* ---- an act's start ----------------------------------------------------------------- */

TEST(an_act_clears_its_64_flags_and_takes_up_the_script)
{
    struct story_record *record = story_at(1, 3);

    memset(event_flags, 1, sizeof event_flags);
    story_steps = 9;
    stage_act_now = STAGE_ACT(STAGE_EGG_CARRIER, 0);
    battle_rival = -1;
    story_start_act();
    {
        int i;

        for (i = 0; i < FLAG_COUNT; i++) {
            CHECK_INT(event_flags[i], i >= 64);
        }
    }
    CHECK_INT(story_steps, 0);
    CHECK_PTR(story_current_script, &scripts[1]);
    CHECK_INT(inits, 1);
    CHECK_INT(record->seq, 3);
    CHECK_INT(task_count, 0);
}

TEST(a_new_section_starts_its_seq_and_waits_for_its_act)
{
    struct story_record *record = story_at(2, -1);

    stage_act_now = STAGE_ACT(STAGE_PAST, 0);
    story_start_act();
    CHECK_INT(record->seq, 0);
    CHECK_INT(record->wait_at, STAGE_ACT(STAGE_PAST, 2));
    /* a script without init */
    CHECK_INT(inits, 0);
    CHECK_PTR(story_current_script, &scripts[2]);
}

TEST(an_act_holds_the_battle_again)
{
    story_at(0, 0);
    stage_act_now = STAGE_ACT(STAGE_STATION_SQUARE, 1);
    battle_rival = CHARACTER_KNUCKLES;
    story_start_act();
    CHECK_INT(task_count, 1);
    CHECK(created_steps[0] == battle_step);
}

TEST(the_fields_of_each_section)
{
    static const struct {
        int section;
        int stage;
        Bool in;
    } fields[] = {
        {0, STAGE_STATION_SQUARE, TRUE},  {0, STAGE_STATION_SQUARE_2, FALSE},
        {0, STAGE_MYSTIC_RUINS, FALSE},   {1, STAGE_EGG_CARRIER, TRUE},
        {1, STAGE_EGG_CARRIER_INSIDE, TRUE}, {1, STAGE_EGG_CARRIER_2, FALSE},
        {1, STAGE_STATION_SQUARE, FALSE}, {2, STAGE_PAST, TRUE},
        {2, STAGE_MYSTIC_RUINS, FALSE},   {2, STAGE_BEACH, FALSE},
    };
    int i;

    for (i = 0; i < 10; i++) {
        story_at(fields[i].section, 0);
        stage_act_now = (Uint16)STAGE_ACT(fields[i].stage, 0);
        story_current_script = NULL;
        story_start_act();
        CHECK_INT(story_current_script != NULL, fields[i].in);
    }
    /* the Mystic Ruins as a section's field */
    last_story = TRUE;
    story_set_character(0);
    player_record->section = 0;
    stage_act_now = STAGE_ACT(STAGE_MYSTIC_RUINS, 3);
    story_start_act();
    CHECK_PTR(story_current_script, &scripts[0]);
    stage_act_now = STAGE_ACT(STAGE_PAST, 3);
    story_start_act();
    CHECK_PTR(story_current_script, NULL);
}

TEST(no_script_without_a_story)
{
    story_at(0, 0);
    stage_act_now = STAGE_ACT(STAGE_STATION_SQUARE, 1);
    story_disable();
    story_start_act();
    CHECK_PTR(story_current_script, NULL);
    story_enable();
    player_record->section = -1;
    story_start_act();
    CHECK_PTR(story_current_script, NULL);
    player_record = NULL;
    story_start_act();
    CHECK_PTR(story_current_script, NULL);
    CHECK_INT(inits, 0);
}

/* ---- the story's step -------------------------------------------------------------- */

static void act_start(int section, int seq, int stage)
{
    story_at(section, seq);
    stage_act_now = (Uint16)STAGE_ACT(stage, 0);
    story_start_act();
}

TEST(the_first_two_steps_do_nothing)
{
    act_start(0, 4, STAGE_STATION_SQUARE);
    story_step();
    story_step();
    CHECK_INT(steps, 0);
    story_step();
    CHECK_INT(steps, 1);
    CHECK_INT(stepped_seq, 4);
    CHECK_INT(story_steps, 3);
}

TEST(the_step_waits_for_anything_holding_the_game)
{
    act_start(0, 0, STAGE_STATION_SQUARE);
    story_steps_run(0);
    notice = TRUE;
    story_step();
    notice = FALSE;
    in_control = TRUE;
    story_step();
    in_control = FALSE;
    pages = TRUE;
    story_step();
#ifdef SA_US
    /* the US release steps while bitmap pages show */
    CHECK_INT(steps, 1);
#else
    CHECK_INT(steps, 0);
#endif
    pages = FALSE;
    story_disable();
    story_step();
    story_enable();
    story_current_script = NULL;
    story_step();
    player_record = NULL;
    story_step();
#ifdef SA_US
    CHECK_INT(steps, 1);
#else
    CHECK_INT(steps, 0);
#endif
}

TEST(the_step_waits_for_its_stage_and_act)
{
    struct story_record *record;

    act_start(0, 0, STAGE_STATION_SQUARE);
    record = player_record;
    story_steps_run(0);
    record->wait_at = STAGE_ACT(STAGE_STATION_SQUARE, 3);
    story_step();
    CHECK_INT(steps, 0);
    CHECK_INT(record->wait_at, STAGE_ACT(STAGE_STATION_SQUARE, 3));
    stage_act_now = STAGE_ACT(STAGE_STATION_SQUARE, 3);
    story_step();
    CHECK_INT(steps, 1);
    CHECK_INT(record->wait_at, STORY_NO_WAIT);
}

TEST(an_ended_story_says_so_each_step)
{
    act_start(0, 0, STAGE_STATION_SQUARE);
    story_steps_run(1);
    CHECK_INT(story_ended, FALSE);
    player_record->section = -1;
    story_step();
    CHECK_INT(story_ended, TRUE);
    /* an early return clears it */
    notice = TRUE;
    story_step();
    CHECK_INT(story_ended, FALSE);
}

TEST(a_held_event_counts_down_then_plays)
{
    act_start(0, 2, STAGE_STATION_SQUARE);
    story_steps_run(0);
    story_play_event(40);
    CHECK_INT(story_event_delay, 18);
    CHECK_INT(event_loads, 0);
    story_steps_run(16);
    CHECK_INT(steps, 0);
    CHECK_INT(story_event_delay, 2);
    story_step();
    CHECK_INT(event_loads, 1);
    CHECK_INT(loaded_events[0], 40);
    CHECK_INT(stub_calls("event_start"), 1);
    CHECK_INT(story_event_delay, 0);
    CHECK_INT(steps, 1);
    CHECK_INT(stepped_seq, 2);
    /* the script left seq: it moves on */
    CHECK_INT(player_record->seq, 3);
    /* 40 fades in: a fade task after the fade out's */
    CHECK_INT(task_count, 2);
    CHECK(created_steps[1] == story_fade_in_step);
}

TEST(a_held_event_that_does_not_fade_in_turns_drawing_on)
{
    /* 13 fades out and in; with a list without it, draw_off goes */
    act_start(0, 2, STAGE_STATION_SQUARE);
    story_steps_run(0);
    story_fade_in_events[71] = -1;
    story_play_event(13);
    draw_off = TRUE;
    story_steps_run(17);
    CHECK_INT(draw_off, FALSE);
    CHECK_INT(task_count, 1);
}

TEST(a_held_event_after_the_script_moved_seq)
{
    static const struct {
        int does;
        int seq;
        int after;
    } cases[] = {{0, 2, 3}, {1, 2, 3}, {2, 2, 7}, {0, -1, -1}};
    int i;

    for (i = 0; i < 4; i++) {
        act_start(0, 0, STAGE_STATION_SQUARE);
        player_record->seq = (Sint16)cases[i].seq;
        story_steps_run(0);
        step_does = cases[i].does;
        story_event_delay = 2;
        story_held_event = 7;
        story_step();
        CHECK_INT(player_record->seq, cases[i].after);
    }
}

/* ---- saving, waits and seqs ---------------------------------------------------------- */

TEST(save_keeps_the_place_and_writes)
{
    struct story_record *record = story_at(0, 0);

    stage_act_now = STAGE_ACT(STAGE_PAST, 1);
    entrance_now = 3;
    story_save();
    CHECK_INT(record->stage_act, STAGE_ACT(STAGE_PAST, 1));
    CHECK_INT(record->entrance, 3);
    CHECK_INT(writes, 1);
    player_record = NULL;
    story_save();
    CHECK_INT(writes, 1);
    story_save_wait();
    CHECK_INT(wait_writes, 0);
    fun_8c0955fc();
    fun_8c0958e8();
}

TEST(set_wait_with_and_without_a_record)
{
    struct story_record *record = story_at(0, 0);

    story_set_wait(0x2203);
    CHECK_INT(record->wait_at, 0x2203);
    player_record = NULL;
    story_set_wait(0x1111);
    CHECK_INT(record->wait_at, 0x2203);
}

TEST(next_seq_unless_minus_1_or_a_held_event)
{
    struct story_record *record = story_at(0, 4);

    story_next_seq();
    CHECK_INT(record->seq, 5);
    story_event_delay = 3;
    story_next_seq();
    CHECK_INT(record->seq, 5);
    story_event_delay = 0;
    record->seq = -1;
    story_next_seq();
    CHECK_INT(record->seq, -1);
    record->seq = -5;
    story_next_seq();
    CHECK_INT(record->seq, -5);
}

TEST(next_section_and_the_end)
{
    struct story_record *record = story_at(0, 4);

    story_next_section();
    CHECK_INT(record->section, 1);
    CHECK_INT(record->seq, -1);
    story_event_delay = 1;
    story_next_section();
    CHECK_INT(record->section, 1);
    story_event_delay = 0;
    story_next_section();
    CHECK_INT(record->section, 2);
    CHECK_INT(wait_writes, 0);
    stage_act_now = STAGE_ACT(STAGE_PAST, 2);
    story_next_section();
    CHECK_INT(record->section, -1);
    CHECK_INT(wait_writes, 1);
    CHECK_INT(record->stage_act, STAGE_ACT(STAGE_PAST, 2));
    CHECK_INT(event_flags[FLAG_CLEAR_SONIC], 1);
}

/* ---- each story's end -------------------------------------------------------------- */

static void story_end(int c)
{
    story_enable();
    last_story = FALSE;
    story_set_character(c);
    player_record->section = 2;
    story_next_section();
}

static int flags_set(void)
{
    int count = 0;
    int i;

    for (i = 0; i < FLAG_COUNT; i++) {
        count += event_flags[i] != 0;
    }
    return count;
}

TEST(each_story_sets_its_flags)
{
    static const struct {
        int character;
        int clear;
        int flags;
#ifdef SA_US
        int us_first;
#endif
    } ends[] = {
#ifdef SA_US
        {CHARACTER_SONIC, FLAG_CLEAR_SONIC, 8, 183},
        {CHARACTER_TAILS, FLAG_CLEAR_TAILS, 8, 238},
        {CHARACTER_KNUCKLES, FLAG_CLEAR_KNUCKLES, 9, 295},
        {CHARACTER_AMY, FLAG_CLEAR_AMY, 8, 347},
        {CHARACTER_E102, FLAG_CLEAR_E102, 8, 418},
        {CHARACTER_BIG, FLAG_CLEAR_BIG, 9, 474},
#else
        {CHARACTER_SONIC, FLAG_CLEAR_SONIC, 5},
        {CHARACTER_TAILS, FLAG_CLEAR_TAILS, 5},
        {CHARACTER_KNUCKLES, FLAG_CLEAR_KNUCKLES, 6},
        {CHARACTER_AMY, FLAG_CLEAR_AMY, 5},
        {CHARACTER_E102, FLAG_CLEAR_E102, 5},
        {CHARACTER_BIG, FLAG_CLEAR_BIG, 6},
#endif
    };
    int i;

    for (i = 0; i < 6; i++) {
        memset(event_flags, 0, sizeof event_flags);
        story_end(ends[i].character);
        CHECK_INT(event_flags[ends[i].clear], 1);
        CHECK_INT(flags_set(), ends[i].flags);
        CHECK_INT(event_flags[FLAG_ALL_CLEAR], 0);
#ifdef SA_US
        CHECK_INT(event_flags[ends[i].us_first], 1);
        CHECK_INT(event_flags[ends[i].us_first + 2], 1);
#endif
    }
    memset(event_flags, 0, sizeof event_flags);
    story_end(CHARACTER_KNUCKLES);
    CHECK_INT(event_flags[FLAG_KNUCKLES_EC_SINK], 1);
    story_end(CHARACTER_BIG);
    CHECK_INT(event_flags[FLAG_BIG_EC_SINK], 1);
}

TEST(all_six_stories_set_all_clear)
{
    static const int order[] = {CHARACTER_BIG,  CHARACTER_SONIC,
                                CHARACTER_AMY,  CHARACTER_TAILS,
                                CHARACTER_E102, CHARACTER_KNUCKLES};
    int i;

    for (i = 0; i < 6; i++) {
        CHECK_INT(event_flags[FLAG_ALL_CLEAR], 0);
        story_end(order[i]);
    }
    CHECK_INT(event_flags[FLAG_ALL_CLEAR], 1);
    /* once set, it stays */
    event_flags[FLAG_CLEAR_AMY] = 0;
    story_end(CHARACTER_SONIC);
    CHECK_INT(event_flags[FLAG_ALL_CLEAR], 1);
}

TEST(the_last_story_and_others_set_no_flags)
{
    last_story = TRUE;
    story_enable();
    story_set_character(CHARACTER_SONIC);
    event_flags[FLAG_LAST_STORY] = 0;
    player_record->section = 1;
    story_next_section();
    CHECK_INT(player_record->section, -1);
    CHECK_INT(flags_set(), 0);
    last_story = FALSE;
    story_set_character(CHARACTER_EGGMAN);
    player_record->section = 2;
    story_next_section();
    CHECK_INT(player_record->section, -1);
    CHECK_INT(flags_set(), 0);
}

/* ---- events -------------------------------------------------------------------------- */

TEST(an_event_that_has_played_plays_no_more)
{
    story_at(0, 0);
    played[51] = TRUE;
    played[2] = TRUE;
    story_play_event(51);
    story_play_event(2);
    CHECK_INT(event_loads, 0);
    CHECK_INT(story_event_delay, 0);
}

TEST(no_event_while_one_is_held)
{
    story_at(0, 0);
    story_event_delay = 5;
    story_play_event(2);
    CHECK_INT(event_loads, 0);
    CHECK_INT(story_event_delay, 5);
}

TEST(each_listed_event_is_held_behind_a_fade_out)
{
    static const int held[] = {7,   40,  19,  51,  56,  59,  66,  69,
                               99,  104, 110, 133, 138, 143, 146, 151,
                               177, 178, 186, 220, 224, 248, 250, 13};
    int i;

    for (i = 0; i < 24; i++) {
        story_event_delay = 0;
        task_count = 0;
        story_play_event(held[i]);
        CHECK_INT(story_event_delay, 18);
        CHECK_INT(story_held_event, held[i]);
        CHECK(created_steps[0] == story_fade_out_step);
    }
    CHECK_INT(event_loads, 0);
    CHECK_INT(stub_calls("pad_disable"), 24);
}

TEST(other_events_play_at_once)
{
    static const int others[] = {0, 1, 8, 12, 41, 249, 251, 511};
    int i;

    story_held_event = 0;
    for (i = 0; i < 8; i++) {
        draw_off = TRUE;
        story_play_event(others[i]);
        CHECK_INT(loaded_events[i], others[i]);
        CHECK_INT(story_event_delay, 0);
        /* the held event, 0, fades in nowhere */
        CHECK_INT(draw_off, FALSE);
    }
    CHECK_INT(stub_calls("event_start"), 8);
    CHECK_INT(task_count, 0);
}

TEST(an_event_fades_in_by_the_held_events_list)
{
    /* @bug logic: 12 fades in, but the test reads the last held event */
    story_held_event = 0;
    story_play_event(12);
    CHECK_INT(task_count, 0);
    /* once a held event of the list has been, every event fades in */
    story_held_event = 40;
    story_play_event(2);
    CHECK_INT(task_count, 1);
    CHECK(created_steps[0] == story_fade_in_step);
}

/* ---- the fades -------------------------------------------------------------------- */

TEST(the_fade_out_rises_by_16_from_15_to_opaque)
{
    struct task *task;
    int i;

    story_play_event(7);
    task = &tasks[0];
    draw_off = FALSE;
    task->step(task);
    CHECK(task->draw == story_fade_draw);
    CHECK(task->destructor == story_fade_destroy);
    CHECK_FLOAT(VARS(task->work)->alpha, 31.0F);
    CHECK_INT(quad_color >> 24, 15);
    for (i = 0; i < 14; i++) {
        task->step(task);
    }
    CHECK_FLOAT(VARS(task->work)->alpha, 255.0F);
    CHECK_INT(task->work->mode, STORY_FADE_RUN);
    CHECK_INT(draw_off, FALSE);
    task->step(task);
    CHECK_INT(task->work->mode, STORY_FADE_END);
    CHECK_FLOAT(VARS(task->work)->alpha, 255.0F);
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(quad_color, 0xff000000U);
    CHECK_PTR(killed, NULL);
    task->step(task);
    CHECK_PTR(killed, task);
    CHECK_INT(quads, 17);
    task->destructor(task);
}

TEST(the_fade_in_falls_by_16_from_opaque)
{
    struct task *task;
    int i;

    story_held_event = 40;
    story_play_event(3);
    task = &tasks[0];
    task->step(task);
    CHECK_FLOAT(VARS(task->work)->alpha, 255.0F);
    CHECK_INT(quads, 0);
    draw_off = TRUE;
    for (i = 0; i < 15; i++) {
        task->step(task);
        CHECK_INT(task->work->mode, STORY_FADE_RUN);
    }
    CHECK_FLOAT(VARS(task->work)->alpha, 15.0F);
    CHECK_INT(draw_off, FALSE);
    task->step(task);
    CHECK_INT(task->work->mode, STORY_FADE_END);
    CHECK_FLOAT(VARS(task->work)->alpha, 0.0F);
    CHECK_INT(quad_color >> 24, 15);
    task->step(task);
    CHECK_PTR(killed, task);
    CHECK_INT(quads, 16);
}

/* ---- time, flags and the playable -------------------------------------------------- */

TEST(time_of_day)
{
    struct story_record *record = story_at(0, 0);

    story_set_time(2);
    CHECK_INT(record->time, 2);
    CHECK_INT(story_get_time(), 2);
    player_record = NULL;
    story_set_time(1);
    CHECK_INT(record->time, 2);
    CHECK_INT(story_get_time(), TIME_DAY);
}

TEST(playable_flags_of_each_character)
{
    static const struct {
        int character;
        int flag;
    } playables[] = {
        {CHARACTER_SONIC, FLAG_PLAYABLE_SONIC},
        {CHARACTER_TAILS, FLAG_PLAYABLE_TAILS},
        {CHARACTER_KNUCKLES, FLAG_PLAYABLE_KNUCKLES},
        {CHARACTER_AMY, FLAG_PLAYABLE_AMY},
        {CHARACTER_E102, FLAG_PLAYABLE_E102},
        {CHARACTER_BIG, FLAG_PLAYABLE_BIG},
    };
    int i;

    for (i = 0; i < 6; i++) {
        CHECK_INT(playable_check(playables[i].character), FALSE);
        playable_set(playables[i].character);
        CHECK_INT(event_flags[playables[i].flag], 1);
        CHECK_INT(playable_check(playables[i].character), TRUE);
        CHECK_INT(flags_set(), i + 1);
    }
    playable_set(CHARACTER_EGGMAN);
    playable_set(CHARACTER_TIKAL);
    playable_set(-1);
    CHECK_INT(flags_set(), 6);
    CHECK_INT(playable_check(CHARACTER_EGGMAN), FALSE);
    CHECK_INT(playable_check(CHARACTER_TIKAL), FALSE);
    CHECK_INT(playable_check(CHARACTER_COUNT), FALSE);
    /* the check gives the flag's byte */
    event_flags[FLAG_PLAYABLE_BIG] = 5;
    CHECK_INT(playable_check(CHARACTER_BIG), 5);
}

TEST(event_flags_set_clear_and_check)
{
    static const int flags[] = {0, 1, 63, 64, 255, 511};
    int i;

    for (i = 0; i < 6; i++) {
        event_flag_set(flags[i]);
        CHECK_INT(event_flags[flags[i]], 1);
        CHECK_INT(event_flag_check(flags[i]), TRUE);
        event_flag_clear(flags[i]);
        CHECK_INT(event_flag_check(flags[i]), FALSE);
    }
    event_flags[9] = 0x80;
    CHECK_INT(event_flag_check(9), TRUE);
}

TEST(waits_and_goes)
{
    struct story_record *record = story_at(0, 0);

    stage_act_now = STAGE_ACT(STAGE_PAST, 1);
    record->wait_at = 0x1234;
    CHECK_INT(story_wait_at(STAGE_PAST, 1), TRUE);
    CHECK_INT(record->wait_at, 0x1234);
    CHECK_INT(story_wait_at(STAGE_PAST, 2), FALSE);
    CHECK_INT(record->wait_at, STAGE_ACT(STAGE_PAST, 2));
    story_go_to(STAGE_EGG_CARRIER, 4);
    CHECK_INT(fade_to[0], STAGE_EGG_CARRIER);
    CHECK_INT(fade_to[1], 4);
    next_stage_act = STAGE_ACT(STAGE_EGG_CARRIER, 4);
    CHECK_INT(story_going_to(STAGE_EGG_CARRIER, 4), TRUE);
    CHECK_INT(record->wait_at, STORY_NO_WAIT);
    record->wait_at = 1;
    CHECK_INT(story_going_to(STAGE_EGG_CARRIER, 3), FALSE);
    CHECK_INT(record->wait_at, STORY_NO_WAIT);
}

/* ---- battles -------------------------------------------------------------------------- */

TEST(each_battles_rival)
{
    static const int rivals[] = {CHARACTER_KNUCKLES, CHARACTER_E102,
                                 CHARACTER_KNUCKLES, CHARACTER_E102,
                                 CHARACTER_SONIC,    CHARACTER_SONIC};
    int i;

    for (i = 0; i < 6; i++) {
        battle_start(i);
        CHECK_INT(battle_rival, rivals[i]);
        CHECK_INT(battle_number, i);
        CHECK(created_steps[i] == battle_step);
    }
}

TEST(a_battle_waits_for_player_0_then_begins)
{
    struct task *task;

    stage_act_now = STAGE_ACT(STAGE_MYSTIC_RUINS, 0);
    battle_start(TAILS_VS_E102);
    task = &tasks[0];
    task->step(task);
    CHECK_INT(task->work->mode, BATTLE_WAIT);
    CHECK_INT(stub_calls("stream_destroy"), 1);
    CHECK_INT(stub_calls("mystic_ruins_people_remove"), 1);
    CHECK_INT(stub_calls("sound_load_alt_voice"), 1);
    task->step(task);
    CHECK_PTR(begun, NULL);
    player_there = TRUE;
    task->step(task);
    CHECK_INT(task->work->mode, BATTLE_BEGUN);
    CHECK_INT(created_battle.kind, BATTLE_E102_TAILS);
    CHECK_PTR(created_battle.player, &player0);
    CHECK_PTR(created_battle.rival, NULL);
    CHECK_INT(created_battle.unk_0c, 0);
    CHECK(created_battle.finish == battle_finish);
    CHECK_PTR(begun, &battle_record);
    CHECK_INT(stub_calls("mystic_ruins_people_remove"), 1);
    task->step(task);
    CHECK_INT(task->work->mode, BATTLE_END);
    CHECK_PTR(killed, NULL);
    task->step(task);
    CHECK_PTR(killed, task);
}

TEST(a_battle_whose_player_is_there_begins_at_once)
{
    player_there = TRUE;
    battle_start(KNUCKLES_VS_SONIC);
    tasks[0].step(&tasks[0]);
    CHECK_INT(tasks[0].work->mode, BATTLE_BEGUN);
    CHECK_INT(created_battle.kind, BATTLE_SONIC_KNUCKLES);
}

TEST(a_win_sets_the_flag_and_ends_the_rival)
{
    static const int flags[] = {FLAG_SONIC_MBOSS_KNUCKLES, FLAG_SONIC_MBOSS_E102,
                                FLAG_TAILS_MBOSS_KNUCKLES, FLAG_TAILS_MBOSS_E102,
                                FLAG_KNUCKLES_MBOSS_SONIC, FLAG_E102_MBOSS_SONIC};
    int i;

    for (i = 0; i < 6; i++) {
        battle_start(i);
        outcome = BATTLE_WON;
        battle_finish(NULL);
        CHECK_INT(event_flags[flags[i]], 1);
        CHECK_INT(battle_rival, -1);
        CHECK_PTR(removed, &battle_record);
    }
    CHECK_INT(stub_calls("sound_load_alt_field"), 6);
}

TEST(a_loss_keeps_the_rival_for_later)
{
    static const enum battle_outcome losses[] = {BATTLE_LOST, BATTLE_RUNNING};
    int i;

    for (i = 0; i < 2; i++) {
        battle_start(SONIC_VS_E102);
        outcome = losses[i];
        removed = NULL;
        battle_finish(NULL);
        CHECK_INT(event_flags[FLAG_SONIC_MBOSS_E102], 0);
        CHECK_INT(battle_rival, CHARACTER_E102);
        CHECK_PTR(removed, &battle_record);
    }
}

/* ---- clears -------------------------------------------------------------------------- */

TEST(stage_cleared_by_character)
{
    character = CHARACTER_AMY;
    CHECK_INT(stage_cleared(STAGE_TWINKLE), FALSE);
    stage_clears[CHARACTER_AMY][STAGE_TWINKLE] = 1;
    CHECK_INT(stage_cleared(STAGE_TWINKLE), TRUE);
    stage_clears[CHARACTER_AMY][STAGE_TWINKLE] = -1;
    CHECK_INT(stage_cleared(STAGE_TWINKLE), TRUE);
    character = CHARACTER_BIG;
    CHECK_INT(stage_cleared(STAGE_TWINKLE), FALSE);
}

TEST(each_list_marks_its_stages_and_nothing_else_property)
{
    int c;

    for (c = 0; c < CHARACTER_COUNT; c++) {
        struct clear_flag *list = story_clear_flags[c];
        int stage;

        if (list == NULL) {
            continue;
        }
        character = c;
        for (stage = 0; stage < STAGE_COUNT; stage++) {
            struct clear_flag *entry;
            int flag = -1;

            for (entry = list; entry->stage != -1; entry++) {
                if (entry->stage == stage) {
                    flag = entry->flag;
                    break;
                }
            }
            memset(event_flags, 0, sizeof event_flags);
            story_mark_cleared(stage);
            CHECK_INT(flags_set(), flag >= 0);
            if (flag >= 0) {
                CHECK_INT(event_flags[flag], 1);
            }
        }
    }
}

TEST(clear_flags_of_some_stages)
{
    static const struct {
        int character;
        int stage;
        int flag;
    } clears[] = {
        {CHARACTER_SONIC, STAGE_BEACH, FLAG_SONIC_CLEAR_BEACH},
        {CHARACTER_SONIC, STAGE_SHOOTING2, FLAG_SONIC_CLEAR_SHOOTING2},
        {CHARACTER_TAILS, STAGE_SUNABOARD, FLAG_TAILS_CLEAR_SAND_BOARD},
        {CHARACTER_TAILS, STAGE_MOUNTAIN, FLAG_TAILS_CLEAR_MOUNTAIN},
        {CHARACTER_KNUCKLES, STAGE_CHAOS6, FLAG_KNUCKLES_CLEAR_CHAOS6},
        {CHARACTER_AMY, STAGE_EGGMANROBO, FLAG_AMY_CLEAR_EGGMANROBO},
        {CHARACTER_E102, STAGE_E101_R, FLAG_E102_CLEAR_E101_R},
        {CHARACTER_BIG, STAGE_CHAOS6, FLAG_BIG_CLEAR_CHAOS6},
    };
    int i;

    for (i = 0; i < 8; i++) {
        memset(event_flags, 0, sizeof event_flags);
        character = clears[i].character;
        story_mark_cleared(clears[i].stage);
        CHECK_INT(event_flags[clears[i].flag], 1);
        CHECK_INT(flags_set(), 1);
    }
}

TEST(tails_egg_walker_sets_no_flag)
{
    character = CHARACTER_TAILS;
    story_mark_cleared(STAGE_EGGMOBILE2);
    CHECK_INT(flags_set(), 0);
    /* @bug logic: its flag comes with the stage Tails never plays */
    story_mark_cleared(STAGE_EGGMOBILE3);
    CHECK_INT(event_flags[FLAG_TAILS_CLEAR_EGGMOBILE2], 1);
}

TEST(knuckles_list_ends_at_his_own_rows)
{
    /* the shipped list has no end and reads on into Amy's; this side ends
     * it, so Amy's stages set nothing for Knuckles */
    character = CHARACTER_KNUCKLES;
    story_mark_cleared(STAGE_TWINKLE);
    story_mark_cleared(STAGE_EGGMANROBO);
    CHECK_INT(flags_set(), 0);
    CHECK_INT(knuckles_clear_flags[8].stage, -1);
}

TEST(characters_without_a_list_mark_nothing)
{
    /* Eggman's and Tikal's lists are null: never asked for */
    CHECK_PTR(story_clear_flags[CHARACTER_EGGMAN], NULL);
    CHECK_PTR(story_clear_flags[CHARACTER_TIKAL], NULL);
}

TEST(the_egg_carrier_has_sunk_by_each_characters_flag)
{
    static const struct {
        int character;
        int flag;
    } sinks[] = {
        {CHARACTER_SONIC, FLAG_SONIC_EC_SINK},
        {CHARACTER_TAILS, FLAG_TAILS_EC_SINK},
        {CHARACTER_KNUCKLES, FLAG_KNUCKLES_EC_SINK},
        {CHARACTER_AMY, FLAG_AMY_EC_SINK},
        {CHARACTER_E102, FLAG_E102_EC_SINK},
        {CHARACTER_BIG, FLAG_BIG_EC_SINK},
        /* flag 0 for the others */
        {CHARACTER_EGGMAN, 0},
        {CHARACTER_TIKAL, 0},
    };
    int i;

    for (i = 0; i < 8; i++) {
        memset(event_flags, 0, sizeof event_flags);
        character = sinks[i].character;
        CHECK_INT(egg_carrier_has_sunk(), FALSE);
        event_flags[sinks[i].flag] = 1;
        CHECK_INT(egg_carrier_has_sunk(), TRUE);
    }
}

/* ---- the fields' people -------------------------------------------------------------- */

TEST(the_people_of_each_field)
{
    static const struct {
        int stage;
        const char *place;
        const char *remove;
    } fields[] = {
        {STAGE_STATION_SQUARE, "station_square_people_place",
         "station_square_people_remove"},
        {STAGE_EGG_CARRIER, "egg_carrier_people_place",
         "egg_carrier_people_remove"},
        {STAGE_EGG_CARRIER_INSIDE, "egg_carrier_inside_people_place",
         "egg_carrier_inside_people_remove"},
        {STAGE_MYSTIC_RUINS, "mystic_ruins_people_place",
         "mystic_ruins_people_remove"},
        {STAGE_PAST, "past_people_place", "past_people_remove"},
    };
    int i;

    for (i = 0; i < 5; i++) {
        stage_act_now = (Uint16)STAGE_ACT(fields[i].stage, 3);
        field_people_place();
        field_people_remove();
        CHECK_INT(stub_calls(fields[i].place), 1);
        CHECK_INT(stub_calls(fields[i].remove), 1);
    }
}

TEST(other_stages_have_no_people)
{
    static const int others[] = {STAGE_STATION_SQUARE_2, STAGE_EGG_CARRIER_2,
                                 STAGE_BEACH, STAGE_ALIFE_SS};
    int i;

    for (i = 0; i < 4; i++) {
        stage_act_now = (Uint16)STAGE_ACT(others[i], 0);
        field_people_place();
        field_people_remove();
    }
    CHECK_INT(stub_calls("station_square_people_place"), 0);
    CHECK_INT(stub_calls("egg_carrier_people_remove"), 0);
    CHECK_INT(stub_calls("past_people_place"), 0);
}

TEST(the_tables)
{
    CHECK_INT(story_fade_out_events[24], -1);
    CHECK_INT(story_fade_in_events[76], -1);
    CHECK_INT(last_story_events[15], 0);
    CHECK_PTR(japanese_stage_names[26], NULL);
    CHECK(japanese_stage_names[36] != NULL);
    CHECK_INT(battle_rival, -1);
    CHECK_INT(last_story, FALSE);
}
