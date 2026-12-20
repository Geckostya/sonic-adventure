/* message scripts and the message window, src/event/script.c: the tables a
 * pick reads, by stage and in the US by language, a script's words, its
 * branches and their runs of pages or lines, the events, flags and
 * characters a branch tests, the voice and the flag it sets, the message's
 * runner, which waits for the window and a frame's first step, and the
 * message's thread, run here in place: its pages, lines and timed lines,
 * the fades in, between and out with their alphas, the button and the cut
 * short, and its end, which frees the window */
#include "check.h"

#include <string.h>

#include "event/script.c"

/* ---- the stage, the character, events and flags ------------------------------ */

static Uint16 stage_act;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

static int character;

int get_character(void)
{
    return character;
}

static Bool played[64];

Bool event_was_played(int number)
{
    CHECK(number >= 0 && number < 64);
    return played[number];
}

/* ---- the voice -------------------------------------------------------------- */

static int voice_state = ADXT_STAT_STOP;
static int voices_requested;
static int voice_requested;
static int voice_stops;

void stream_request_voice(int voice)
{
    voices_requested++;
    voice_requested = voice;
}

void stream_stop_voice(void)
{
    voice_stops++;
}

Sint32 stream_voice_state(void)
{
    return voice_state;
}

/* ---- tasks, the heap and threads --------------------------------------------- */

static struct task tasks[4];
static int creates;
static Bool no_task;
static int create_level;
static int create_flags;
static struct task *destroyed[8];
static int destroys;

struct task *task_create(Uint16 flags, int level, void (*step)(struct task *))
{
    struct task *task;

    if (no_task) {
        return NULL;
    }
    task = &tasks[creates++ & 3];
    memset(task, 0, sizeof *task);
    task->step = step;
    create_flags = flags;
    create_level = level;
    return task;
}

void task_destroy(struct task *task)
{
    destroyed[destroys++ & 7] = task;
}

static struct message_request requests[4];
static int requests_made;
static Bool no_memory;

void *heap_calloc(int count, int size)
{
    CHECK_INT(count, 1);
    CHECK_INT(size, sizeof(struct message_request));
    if (no_memory) {
        return NULL;
    }
    memset(&requests[requests_made & 3], 0, sizeof requests[0]);
    return &requests[requests_made++ & 3];
}

static struct thread *made_thread = (struct thread *)0x1234;
static void *thread_entry;
static void *thread_arg;
static int thread_size = -1;
static int threads;
static void (*destructor)(void);

struct thread *thread_create(void *entry, void *arg, int size)
{
    threads++;
    thread_entry = entry;
    thread_arg = arg;
    thread_size = size;
    return made_thread;
}

void thread_set_destructor(struct thread *thread, void (*fn)(void))
{
    CHECK_PTR(thread, made_thread);
    destructor = fn;
}

/* each yield is a step: it logs the window's alphas, and at the step the
 * test names, presses a button or cuts the message short */
static int yields;
static int press_at = -1;
static int cut_at = -1;
static Uint8 text_alpha[256];
static Uint8 back_alpha[256];
static PDS_PERIPHERAL pad;

void thread_yield(void)
{
    if (yields < 256) {
        text_alpha[yields] = message_window.text_color.argb.a;
        back_alpha[yields] = message_window.back_color.argb.a;
    }
    yields++;
    lives_shown = 0;
    if (yields == press_at) {
        pad.press = pad_jump_buttons;
    } else if (yields == press_at + 1) {
        pad.press = 0;
    }
    if (yields == cut_at) {
        message_cut();
    }
}

/* ---- the window and pausing ------------------------------------------------- */

static int window_draws;
static int window_inits;
static int window_prints;
static const char *window_text;
static int window_queues;
static int window_clears;
static int queue_clears;
static int window_releases;
static int pause_offs;
static int pause_ons;

void bitmap_draw(struct bitmap *bitmap)
{
    CHECK_PTR(bitmap, &message_window);
    window_draws++;
}

void bitmap_init_window(struct bitmap *bitmap)
{
    CHECK_PTR(bitmap, &message_window);
    window_inits++;
    bitmap->mode = 0;
}

void bitmap_print(struct bitmap *bitmap, const char *text)
{
    window_prints++;
    window_text = text;
}

void bitmap_queue(struct bitmap *bitmap)
{
    window_queues++;
}

void bitmap_clear(struct bitmap *bitmap)
{
    window_clears++;
}

void bitmap_clear_queue(void)
{
    queue_clears++;
}

void bitmap_release(struct bitmap *bitmap)
{
    CHECK_PTR(bitmap, &message_window);
    window_releases++;
}

void pause_disable(void)
{
    pause_offs++;
}

void pause_enable(void)
{
    pause_ons++;
}

/* ---- setup ----------------------------------------------------------------- */

static void setup(void)
{
    stage_act = STAGE_PRACTICE << 8;
    pad_jump_buttons = 0x4;
    pad_grab_buttons = 0x2;
    per_info[0] = &pad;
    frame_step = 0;
    memset(event_flags, 0, 64);
#ifdef SA_US
    us_language_8c754bfc = 0;
#endif
}

/* run the message the last message_start queued: the runner's two steps,
 * then its thread in place, then the thread's destructor */
static void run_message(void)
{
    struct task *task = &tasks[(creates - 1) & 3];

    task->step(task);
    task->step(task);
    CHECK_INT(threads, 1);
    ((void (*)(void *))thread_entry)(thread_arg);
    destructor();
}

/* ---- the scripts ------------------------------------------------------------- */

static char *page_texts[] = {"one", "two", "three", "four", "five"};
static struct script_page pages[] = {{"one", 3}, {"two", 0}, {NULL, 0},
                                     {"three", 4}, {NULL, 0},
                                     {"four", 1}, {NULL, 0}};
static char *lines[] = {"a", "b", NULL, "c", NULL, "d", NULL};

static Sint16 script[32];
static struct script_row rows[4];

/* the table's row 1, with words as its script and pages as its runs */
static void row(const Sint16 *words, int count)
{
    memcpy(script, words, count * sizeof(Sint16));
    rows[1].script = script;
    rows[1].runs = pages;
    script_set_table(rows);
}

static struct script_pages pick;

static Bool picks(void)
{
    pick.pages = (struct script_page *)1;
    pick.voice = 77;
    pick.flag = 77;
    return script_pick(1, &pick);
}

TEST(nothing_picks_without_a_table)
{
    setup();
    script_set_table(NULL);
    CHECK(!picks());
    CHECK_INT(pick.voice, 77);
}

TEST(an_empty_script_picks_its_first_run)
{
    static const Sint16 words[] = {SCRIPT_END};

    setup();
    row(words, 1);
    CHECK(picks());
    CHECK_PTR(pick.pages, pages);
    CHECK_INT(pick.voice, -1);
    CHECK_INT(pick.flag, -1);
}

TEST(a_null_script_picks_its_first_run_too)
{
    setup();
    rows[1].script = NULL;
    rows[1].runs = pages;
    script_set_table(rows);
    CHECK(picks());
    CHECK_PTR(pick.pages, pages);
    rows[1].runs = NULL;
    CHECK(picks());
    CHECK_PTR(pick.pages, NULL);
}

TEST(a_script_ends_at_its_first_branch)
{
    static const Sint16 words[] = {SCRIPT_VOICE, 12, SCRIPT_FLAG, 5,
                                   SCRIPT_BRANCH, SCRIPT_VOICE, 13,
                                   SCRIPT_END};

    setup();
    row(words, 8);
    CHECK(picks());
    CHECK_PTR(pick.pages, pages);
    CHECK_INT(pick.voice, 12);
    CHECK_INT(pick.flag, 5);
}

TEST(an_unknown_word_picks_nothing)
{
    static const Sint16 words[][2] = {{-8, SCRIPT_END}, {0, SCRIPT_END},
                                      {-100, SCRIPT_END}};
    int i;

    for (i = 0; i < 3; i++) {
        setup();
        row(words[i], 2);
        CHECK(!picks());
    }
}

TEST(a_character_branch_passes_for_its_characters)
{
    static const Sint16 words[] = {SCRIPT_CHARACTERS, 0x5, SCRIPT_VOICE, 3,
                                   SCRIPT_BRANCH, SCRIPT_VOICE, 4,
                                   SCRIPT_END};
    static const struct {
        int character;
        struct script_page *pages;
        int voice;
    } cases[] = {{0, &pages[0], 3}, {2, &pages[0], 3}, {1, &pages[3], 4},
                 {3, &pages[3], 4}};
    int i;

    for (i = 0; i < 4; i++) {
        setup();
        row(words, 8);
        character = cases[i].character;
        CHECK(picks());
        CHECK_PTR(pick.pages, cases[i].pages);
        CHECK_INT(pick.voice, cases[i].voice);
    }
}

TEST(a_failed_branch_with_none_after_picks_nothing)
{
    static const Sint16 words[] = {SCRIPT_CHARACTERS, 0x1, SCRIPT_END};

    setup();
    row(words, 3);
    character = 1;
    CHECK(!picks());
    character = 0;
    CHECK(picks());
}

TEST(branches_take_runs_in_turn)
{
    static const Sint16 words[] = {SCRIPT_CHARACTERS, 0x1, SCRIPT_BRANCH,
                                   SCRIPT_CHARACTERS, 0x2, SCRIPT_BRANCH,
                                   SCRIPT_END};

    setup();
    row(words, 7);
    character = 0;
    CHECK(picks());
    CHECK_PTR(pick.pages, &pages[0]);
    character = 1;
    CHECK(picks());
    CHECK_PTR(pick.pages, &pages[3]);
    /* the last branch has no test */
    character = 4;
    CHECK(picks());
    CHECK_PTR(pick.pages, &pages[5]);
}

TEST(events_pass_if_any_is_as_its_entry_says)
{
    static const Sint16 words[] = {SCRIPT_EVENTS, 3, 4 | SCRIPT_ON,
                                   SCRIPT_VOICE, 9, SCRIPT_BRANCH,
                                   SCRIPT_END};
    static const struct {
        Bool three;
        Bool four;
        Bool first;
    } cases[] = {{FALSE, FALSE, TRUE}, {TRUE, TRUE, TRUE},
                 {TRUE, FALSE, FALSE}, {FALSE, TRUE, TRUE}};
    int i;

    for (i = 0; i < 4; i++) {
        setup();
        row(words, 7);
        played[3] = cases[i].three;
        played[4] = cases[i].four;
        CHECK(picks());
        CHECK_PTR(pick.pages, cases[i].first ? &pages[0] : &pages[3]);
        CHECK_INT(pick.voice, cases[i].first ? 9 : -1);
    }
}

TEST(flags_pass_if_any_is_as_its_entry_says)
{
    static const Sint16 words[] = {SCRIPT_FLAGS, 7 | SCRIPT_ON, 8 | SCRIPT_ON,
                                   SCRIPT_FLAG, 2, SCRIPT_BRANCH,
                                   SCRIPT_FLAGS, 9, SCRIPT_BRANCH,
                                   SCRIPT_END};

    setup();
    row(words, 10);
    CHECK(picks());
    /* neither 7 nor 8 is set, and 9 is clear */
    CHECK_PTR(pick.pages, &pages[3]);
    CHECK_INT(pick.flag, -1);
    event_flags[8] = 1;
    CHECK(picks());
    CHECK_PTR(pick.pages, &pages[0]);
    CHECK_INT(pick.flag, 2);
    event_flags[8] = 0;
    event_flags[7] = 1;
    CHECK(picks());
    CHECK_PTR(pick.pages, &pages[0]);
    event_flags[7] = 0;
    event_flags[9] = 1;
    CHECK(picks());
    CHECK_PTR(pick.pages, &pages[5]);
}

TEST(tests_in_a_row_must_all_pass)
{
    static const Sint16 words[] = {SCRIPT_FLAGS, 1 | SCRIPT_ON, SCRIPT_EVENTS,
                                   2 | SCRIPT_ON, SCRIPT_CHARACTERS, 0x1,
                                   SCRIPT_BRANCH, SCRIPT_END};

    setup();
    row(words, 8);
    event_flags[1] = 1;
    played[2] = TRUE;
    character = 0;
    CHECK(picks());
    CHECK_PTR(pick.pages, &pages[0]);
    character = 1;
    CHECK(picks());
    CHECK_PTR(pick.pages, &pages[3]);
    character = 0;
    played[2] = FALSE;
    CHECK(picks());
    CHECK_PTR(pick.pages, &pages[3]);
}

TEST(a_failed_test_with_no_branch_after_picks_nothing)
{
    static const Sint16 events[] = {SCRIPT_EVENTS, 1 | SCRIPT_ON, SCRIPT_END};
    static const Sint16 flags[] = {SCRIPT_FLAGS, 1 | SCRIPT_ON, SCRIPT_END};

    setup();
    row(events, 3);
    CHECK(!picks());
    row(flags, 3);
    CHECK(!picks());
    event_flags[1] = 1;
    CHECK(picks());
}

TEST(a_voice_or_flag_read_in_a_failed_branch_stays)
{
    static const Sint16 words[] = {SCRIPT_VOICE, 5, SCRIPT_FLAG,
                                   3 | SCRIPT_ON, SCRIPT_CHARACTERS, 0x2,
                                   SCRIPT_BRANCH, SCRIPT_END};

    setup();
    row(words, 8);
    character = 0;
    CHECK(picks());
    CHECK_PTR(pick.pages, &pages[3]);
    CHECK_INT(pick.voice, 5);
    CHECK_INT(pick.flag, 3 | SCRIPT_ON);
}

TEST(a_branch_with_no_run_picks_no_pages)
{
    static const Sint16 words[] = {SCRIPT_CHARACTERS, 0x2, SCRIPT_BRANCH,
                                   SCRIPT_END};

    setup();
    row(words, 4);
    rows[1].runs = NULL;
    character = 0;
    CHECK(picks());
    CHECK_PTR(pick.pages, NULL);
}

TEST(stage_tables_come_before_the_fields)
{
    static const Sint16 words[] = {SCRIPT_END};

    setup();
    row(words, 1);
    stage_act = (STAGE_BEACH << 8) | 3;
    /* the stage's own table, all zero here, picks a null script with no
     * runs */
    CHECK(picks());
    CHECK_PTR(pick.pages, NULL);
    stage_act = (STAGE_ALIFE_SS << 8);
    CHECK(picks());
    CHECK_PTR(pick.pages, NULL);
    stage_act = (STAGE_SHELTER << 8);
    CHECK(picks());
    CHECK_PTR(pick.pages, NULL);
    stage_act = (11 << 8);
    CHECK(picks());
    CHECK_PTR(pick.pages, pages);
    stage_act = (STAGE_COUNT - 1) << 8;
    CHECK(picks());
    CHECK_PTR(pick.pages, pages);
}

TEST(the_stage_tables)
{
#ifdef SA_US
    int language;

    for (language = 0; language < LANGUAGES; language++) {
        CHECK_PTR(stage_scripts[STAGE_BEACH][language],
                  beach_script_table + (language * BEACH_SCRIPT_ROWS));
        CHECK_PTR(stage_scripts[STAGE_SHELTER][language],
                  shelter_script_table + (language * SHELTER_SCRIPT_ROWS));
        CHECK_PTR(stage_scripts[STAGE_ALIFE_SS][language],
                  station_square_garden_script_table + (language * 7));
        CHECK_PTR(stage_scripts[STAGE_ALIFE_EG][language],
                  egg_carrier_garden_script_table + (language * 2));
        CHECK_PTR(stage_scripts[STAGE_PRACTICE][language], NULL);
        CHECK_PTR(stage_scripts[STAGE_ALIFE_RACE][language], NULL);
    }
#else
    CHECK_PTR(stage_scripts[STAGE_BEACH], beach_script_table);
    CHECK_PTR(stage_scripts[STAGE_SHELTER], shelter_script_table);
    CHECK_PTR(stage_scripts[STAGE_FINAL], final_script_table);
    CHECK_PTR(stage_scripts[STAGE_ALIFE_MR], mystic_ruins_garden_script_table);
    CHECK_PTR(stage_scripts[STAGE_PRACTICE], NULL);
    CHECK_PTR(stage_scripts[STAGE_NONE], NULL);
#endif
}

#ifdef SA_US
TEST(us_the_language_picks_the_stages_table)
{
    static const Sint16 words[] = {SCRIPT_END};

    setup();
    row(words, 1);
    us_language_8c754bfc = 4;
    stage_act = STAGE_BEACH << 8;
    CHECK(picks());
    CHECK_PTR(pick.pages, NULL);
    stage_act = STAGE_PRACTICE << 8;
    CHECK(picks());
    CHECK_PTR(pick.pages, pages);
}
#endif

/* ---- lines ---------------------------------------------------------------------- */

static struct script_lines picked_lines;

static Bool picks_lines(void)
{
    picked_lines.lines = (char **)1;
    picked_lines.flag = 77;
    return script_pick_lines(1, &picked_lines);
}

TEST(lines_pick_from_the_lines_table)
{
    static const Sint16 words[] = {SCRIPT_CHARACTERS, 0x2, SCRIPT_FLAG, 6,
                                   SCRIPT_BRANCH, SCRIPT_CHARACTERS, 0x1,
                                   SCRIPT_BRANCH, SCRIPT_END};

    setup();
    script_set_lines_table(NULL);
    CHECK(!picks_lines());
    CHECK_PTR(picked_lines.lines, (char **)1);
    memcpy(script, words, sizeof words);
    rows[2].script = script;
    rows[2].runs = lines;
    rows[1] = rows[2];
    script_set_lines_table(rows);
    character = 1;
    CHECK(picks_lines());
    CHECK_PTR(picked_lines.lines, lines);
    CHECK_INT(picked_lines.flag, 6);
    character = 0;
    CHECK(picks_lines());
    CHECK_PTR(picked_lines.lines, &lines[3]);
    /* the repair: with no SCRIPT_FLAG read, the flag is -1 */
    CHECK_INT(picked_lines.flag, -1);
    character = 2;
    CHECK(picks_lines());
    CHECK_PTR(picked_lines.lines, &lines[5]);
    /* the field's table is no lines table */
    script_set_lines_table(NULL);
    script_set_table(rows);
    CHECK(!picks_lines());
}

TEST(lines_with_no_run_or_no_pass)
{
    static const Sint16 words[] = {SCRIPT_CHARACTERS, 0x2, SCRIPT_END};

    setup();
    memcpy(script, words, sizeof words);
    rows[1].script = script;
    rows[1].runs = NULL;
    script_set_lines_table(rows);
    character = 1;
    CHECK(picks_lines());
    CHECK_PTR(picked_lines.lines, NULL);
    character = 0;
    CHECK(!picks_lines());
}

TEST(next_run_needs_a_run)
{
    CHECK_PTR(script_next_run(NULL, RUNS_PAGES), NULL);
    CHECK_PTR(script_next_run(NULL, RUNS_LINES), NULL);
    CHECK_PTR(script_next_run(pages, 2), NULL);
    CHECK_PTR(script_next_run(pages, RUNS_PAGES), &pages[3]);
    CHECK_PTR(script_next_run(lines, RUNS_LINES), &lines[3]);
}

/* ---- showing a pick ----------------------------------------------------------- */

TEST(show_requests_the_voice_and_queues_the_pages)
{
    struct script_pages shown = {pages, 21, 3 | SCRIPT_ON};
    struct message_request *request;

    setup();
    script_show(&shown);
    CHECK_INT(voices_requested, 1);
    CHECK_INT(voice_requested, 21);
    CHECK_INT(creates, 1);
    CHECK_INT(create_level, 6);
    CHECK_INT(create_flags, 0);
    request = tasks[0].extra;
    CHECK_PTR(request, &requests[0]);
    CHECK(request->run == (void *)run_pages);
    CHECK_PTR(request->arg, pages);
    CHECK_INT(request->voice, TRUE);
    CHECK_INT(request->ready, FALSE);
    CHECK_INT(event_flags[3], 1);
    CHECK_INT(message_cut_short, TRUE);
    CHECK_INT(voice_stops, 1);
}

TEST(show_without_a_voice_or_pages)
{
    struct script_pages shown = {NULL, -1, 3};

    setup();
    event_flags[3] = 1;
    script_show(&shown);
    CHECK_INT(voices_requested, 0);
    CHECK_INT(creates, 0);
    CHECK_INT(event_flags[3], 0);
    /* voice 0 is a voice */
    shown.pages = pages;
    shown.voice = 0;
    script_show(&shown);
    CHECK_INT(voices_requested, 1);
    CHECK_INT(requests[0].voice, TRUE);
}

TEST(a_flag_below_0_is_none)
{
    struct script_pages shown = {NULL, -1, -1};
    int i;

    setup();
    memset(event_flags, 0x55, 64);
    script_show(&shown);
    shown.flag = -2;
    script_show(&shown);
    for (i = 0; i < 64; i++) {
        CHECK_INT(event_flags[i], 0x55);
    }
    shown.flag = 0;
    script_show(&shown);
    CHECK_INT(event_flags[0], 0);
    shown.flag = SCRIPT_ON;
    script_show(&shown);
    CHECK_INT(event_flags[0], 1);
}

TEST(show_lines_queues_unvoiced)
{
    struct script_lines shown = {lines, 9 | SCRIPT_ON};

    setup();
    script_show_lines(&shown);
    CHECK(requests[0].run == (void *)run_lines);
    CHECK_PTR(requests[0].arg, lines);
    CHECK_INT(requests[0].voice, FALSE);
    CHECK_INT(event_flags[9], 1);
    shown.lines = NULL;
    shown.flag = 9;
    script_show_lines(&shown);
    CHECK_INT(creates, 1);
    CHECK_INT(event_flags[9], 0);
}

TEST(timed_lines_queue_unvoiced)
{
    setup();
    message_show_timed(lines);
    CHECK(requests[0].run == (void *)run_timed);
    CHECK_PTR(requests[0].arg, lines);
    CHECK_INT(requests[0].voice, FALSE);
#ifdef SA_US
    message_show_timed_steps(lines, 9);
    CHECK(requests[1].run == (void *)run_timed_steps);
    CHECK_INT(message_timed_steps, 9);
#endif
}

TEST(a_message_with_no_task_or_memory_is_dropped)
{
    Uint8 shown = 0;

    setup();
    no_task = TRUE;
    message_set_shown(&shown);
    message_show_timed(lines);
    CHECK_INT(requests_made, 0);
    CHECK_INT(shown, 0);
    CHECK_INT(message_cut_short, TRUE);
    CHECK_INT(voice_stops, 1);
    no_task = FALSE;
    no_memory = TRUE;
    message_show_timed(lines);
    CHECK_INT(destroys, 1);
    CHECK_PTR(destroyed[0], &tasks[0]);
    CHECK_INT(shown, 0);
    CHECK_PTR(message_shown_next, &shown);
}

TEST(the_shown_flag_goes_to_the_next_message)
{
    Uint8 shown = 0;

    setup();
    message_set_shown(&shown);
    message_show_timed(lines);
    CHECK_INT(shown, 1);
    CHECK_PTR(requests[0].shown, &shown);
    CHECK_PTR(message_shown_next, NULL);
    message_show_timed(lines);
    CHECK_PTR(requests[1].shown, NULL);
}

/* ---- the runner -------------------------------------------------------------- */

TEST(the_runner_takes_the_window_then_starts_on_a_frames_first_step)
{
    Uint8 shown = 0;
    struct task *task;

    setup();
    script_set_table(NULL);
    message_set_shown(&shown);
    script_show(&(struct script_pages){pages, 4, -1});
    task = &tasks[0];
    task->step(task);
    CHECK_INT(message_holding, TRUE);
    CHECK_INT(message_voiced, TRUE);
    CHECK_PTR(message_shown, &shown);
    CHECK_INT(requests[0].ready, TRUE);
    CHECK_INT(threads, 0);
    /* not on a frame's later step */
    frame_step = 1;
    task->step(task);
    CHECK_INT(threads, 0);
    CHECK_INT(message_cut_short, TRUE);
    frame_step = 0;
    task->step(task);
    CHECK_INT(threads, 1);
    CHECK(thread_entry == (void *)run_pages);
    CHECK_PTR(thread_arg, pages);
    CHECK_INT(thread_size, 0);
    CHECK(destructor == message_end);
    CHECK_INT(destroys, 1);
    CHECK_PTR(destroyed[0], task);
    CHECK_INT(message_cut_short, FALSE);
}

TEST(a_runner_waits_while_another_holds_the_window)
{
    struct task *task;

    setup();
    script_set_table(NULL);
    message_show_timed(lines);
    task = &tasks[0];
    message_holding = TRUE;
    task->step(task);
    task->step(task);
    CHECK_INT(requests[0].ready, FALSE);
    CHECK_INT(threads, 0);
    message_holding = FALSE;
    task->step(task);
    CHECK_INT(requests[0].ready, TRUE);
    CHECK_INT(message_voiced, FALSE);
    CHECK_PTR(message_shown, NULL);
}

TEST(set_table_lets_go_of_the_window)
{
    setup();
    message_holding = TRUE;
    message_voiced = TRUE;
    message_cut_short = TRUE;
    script_set_table(rows);
    CHECK_PTR(field_scripts, rows);
    CHECK_INT(message_holding, FALSE);
    CHECK_INT(message_voiced, FALSE);
    CHECK_INT(message_cut_short, FALSE);
    message_holding = TRUE;
    message_voiced = TRUE;
    message_cut_short = TRUE;
    script_set_lines_table(rows);
    CHECK_PTR(lines_scripts, rows);
    CHECK_INT(message_holding, FALSE);
    CHECK_INT(message_voiced, FALSE);
    CHECK_INT(message_cut_short, FALSE);
}

/* ---- busy and cut ------------------------------------------------------------- */

TEST(busy_while_a_voice_plays_or_a_message_holds)
{
    static const int playing[] = {1, 2, 3, 4, 6, -1};
    int i;

    setup();
    for (i = 0; i < 6; i++) {
        voice_state = playing[i];
        message_holding = FALSE;
        CHECK(message_busy());
    }
    voice_state = ADXT_STAT_STOP;
    CHECK(!message_busy());
    message_holding = TRUE;
    CHECK(message_busy());
    CHECK_INT(voice_stops, 0);
    voice_state = ADXT_STAT_PLAYEND;
    CHECK(message_busy());
    CHECK_INT(voice_stops, 1);
    message_holding = FALSE;
    CHECK(!message_busy());
    CHECK_INT(voice_stops, 2);
}

TEST(cut_stops_the_voice)
{
    setup();
    message_cut();
    CHECK_INT(message_cut_short, TRUE);
    CHECK_INT(voice_stops, 1);
}

/* ---- the thread ---------------------------------------------------------------- */

TEST(a_page_opens_shows_its_steps_and_closes)
{
    static struct script_page one[] = {{"hello", 5}, {NULL, 0}};
    Uint8 shown = 0;
    int i;

    setup();
    message_set_shown(&shown);
    script_show(&(struct script_pages){one, -1, -1});
    run_message();
    CHECK_INT(window_inits, 1);
    CHECK_STR(window_text, "hello");
    CHECK_INT(window_queues, 1);
    /* 10 steps of the back's fade, 10 of the text's, 5 shown, 10 and 10 out
     * and 2 more */
    CHECK_INT(yields, 47);
    CHECK_INT(window_draws, 47);
    for (i = 0; i < 10; i++) {
        CHECK_INT(back_alpha[i], 12 * (i + 1));
        CHECK_INT(text_alpha[i], 0);
        CHECK_INT(back_alpha[10 + i], 0x80);
        CHECK_INT(text_alpha[10 + i], 24 * (i + 1));
        CHECK_INT(text_alpha[25 + i], 0xff - (24 * (i + 1)));
        CHECK_INT(back_alpha[25 + i], 0x80);
        CHECK_INT(text_alpha[35 + i], 0);
        CHECK_INT(back_alpha[35 + i], 0x80 - (12 * (i + 1)));
    }
    for (i = 20; i < 25; i++) {
        CHECK_INT(text_alpha[i], 0xff);
        CHECK_INT(back_alpha[i], 0x80);
    }
    CHECK_INT(back_alpha[45], 0);
    CHECK_INT(back_alpha[46], 0);
    CHECK_INT(lives_shown, -1);
    CHECK_INT(pause_offs, 1);
    CHECK_INT(pause_ons, 1);
    /* the end frees the window and clears the flag */
    CHECK_INT(queue_clears, 1);
    CHECK_INT(window_releases, 1);
    CHECK_INT(message_window_open, FALSE);
    CHECK_INT(message_holding, FALSE);
    CHECK_INT(shown, 0);
    CHECK_PTR(message_shown, NULL);
}

TEST(later_pages_fade_the_text_out_and_in)
{
    static struct script_page two[] = {{"one", 1}, {"two", 1}, {NULL, 0}};
    int i;

    setup();
    script_show(&(struct script_pages){two, -1, -1});
    run_message();
    CHECK_INT(window_inits, 1);
    CHECK_INT(window_clears, 1);
    CHECK_INT(window_prints, 2);
    CHECK_STR(window_text, "two");
    CHECK_INT(window_queues, 2);
    CHECK_INT(yields, 20 + 1 + 14 + 1 + 22);
    for (i = 0; i < 7; i++) {
        CHECK_INT(text_alpha[21 + i], 0xff - (32 * (i + 1)));
        CHECK_INT(text_alpha[28 + i], 0x1f + (32 * (i + 1)));
    }
}

TEST(a_page_of_0_steps_waits_for_a_button)
{
    static struct script_page wait[] = {{"wait", 0}, {NULL, 0}};
    static const Uint32 buttons[] = {0x4, 0x2, 0x6};
    int i;

    for (i = 0; i < 3; i++) {
        setup();
        yields = creates = threads = 0;
        script_show(&(struct script_pages){wait, -1, -1});
        press_at = 30;
        pad_jump_buttons = buttons[i] & 0x4;
        pad_grab_buttons = buttons[i] & 0x2;
        if (pad_jump_buttons == 0) {
            pad_jump_buttons = 0x2;
        }
        run_message();
        CHECK_INT(yields, 30 + 22);
        message_window_open = FALSE;
    }
}

TEST(other_buttons_dont_end_the_wait)
{
    static struct script_page wait[] = {{"wait", 0}, {NULL, 0}};

    setup();
    script_show(&(struct script_pages){wait, -1, -1});
    pad.press = 0x1;
    cut_at = 100;
    run_message();
    CHECK_INT(yields, 100);
    pad.press = 0;
}

TEST(a_cut_ends_the_message_at_once)
{
    static struct script_page three[] = {
        {"one", 50}, {"two", 50}, {"three", 50}, {NULL, 0}};

    setup();
    script_show(&(struct script_pages){three, -1, -1});
    cut_at = 30;
    run_message();
    /* no more steps once cut, and the window closes without any */
    CHECK_INT(yields, 30);
    CHECK_INT(window_prints, 1);
    CHECK_INT(text_alpha[29], 0xff);
    CHECK_INT(message_window.text_color.argb.a, 0);
    CHECK_INT(message_window.back_color.argb.a, 0);
    CHECK_INT(window_releases, 1);
    CHECK_INT(pause_ons, 1);
}

TEST(a_cut_in_the_fade_in_still_sets_the_alphas)
{
    static struct script_page one[] = {{"one", 5}, {NULL, 0}};

    setup();
    script_show(&(struct script_pages){one, -1, -1});
    cut_at = 3;
    thread_entry = NULL;
    {
        struct task *task = &tasks[0];

        task->step(task);
        task->step(task);
    }
    /* run the open alone */
    message_cut_short = FALSE;
    message_window.back_color.argb.a = 0;
    message_open(&message_window);
    CHECK_INT(yields, 3);
    CHECK_INT(message_window.back_color.argb.a, 0x80);
    CHECK_INT(message_window.text_color.argb.a, 0xff);
}

TEST(a_message_cut_before_its_thread_shows_nothing)
{
    setup();
    script_show(&(struct script_pages){pages, -1, -1});
    tasks[0].step(&tasks[0]);
    tasks[0].step(&tasks[0]);
    message_cut();
    ((void (*)(void *))thread_entry)(thread_arg);
    destructor();
    CHECK_INT(yields, 0);
    CHECK_INT(window_prints, 0);
    CHECK_INT(window_inits, 0);
    CHECK_INT(window_releases, 0);
    CHECK_INT(queue_clears, 1);
    CHECK_INT(pause_offs, 1);
    CHECK_INT(pause_ons, 1);
    CHECK_INT(message_holding, FALSE);
}

TEST(the_window_draws_only_on_a_frames_first_step)
{
    static struct script_page one[] = {{"one", 5}, {NULL, 0}};

    setup();
    script_show(&(struct script_pages){one, -1, -1});
    tasks[0].step(&tasks[0]);
    tasks[0].step(&tasks[0]);
    frame_step = 1;
    ((void (*)(void *))thread_entry)(thread_arg);
    destructor();
    CHECK_INT(yields, 47);
    CHECK_INT(window_draws, 0);
}

TEST(a_voiced_message_takes_the_event_mode)
{
    static struct script_page one[] = {{"one", 1}, {NULL, 0}};

    setup();
    script_show(&(struct script_pages){one, 3, -1});
    tasks[0].step(&tasks[0]);
    tasks[0].step(&tasks[0]);
    ((void (*)(void *))thread_entry)(thread_arg);
    CHECK_INT(message_window.mode, TRUE);
    destructor();
    script_show(&(struct script_pages){one, -1, -1});
    tasks[1].step(&tasks[1]);
    tasks[1].step(&tasks[1]);
    ((void (*)(void *))thread_entry)(thread_arg);
    CHECK_INT(message_window.mode, 0);
}

TEST(lines_each_wait_for_a_button)
{
    static char *two[] = {"x", "y", NULL};

    setup();
    script_show_lines(&(struct script_lines){two, -1});
    /* the first line's wait ends at the press, on step 25. the second
     * line's fades take 14 steps, and it waits on until the cut */
    press_at = 25;
    cut_at = 100;
    run_message();
    CHECK_INT(window_prints, 2);
    CHECK_INT(yields, 100);
    CHECK_INT(text_alpha[38], 0xff);
}

TEST(lines_show_until_each_button)
{
    static char *two[] = {"x", "y", NULL};

    setup();
    script_show_lines(&(struct script_lines){two, -1});
    tasks[0].step(&tasks[0]);
    tasks[0].step(&tasks[0]);
    pad.press = pad_grab_buttons;
    ((void (*)(void *))thread_entry)(thread_arg);
    destructor();
    /* with the button held, each line waits one step */
    CHECK_INT(window_prints, 2);
    CHECK_STR(window_text, "y");
    CHECK_INT(yields, 20 + 1 + 14 + 1 + 22);
    pad.press = 0;
}

TEST(timed_lines_show_60_steps_each)
{
    static char *two[] = {"x", "y", NULL};

    setup();
    message_show_timed(two);
    run_message();
    CHECK_INT(window_prints, 2);
    CHECK_INT(yields, 20 + 60 + 14 + 60 + 22);
}

#ifdef SA_US
TEST(us_timed_lines_show_their_steps_each)
{
    static char *two[] = {"x", "y", NULL};

    setup();
    message_show_timed_steps(two, 5);
    run_message();
    CHECK_INT(window_prints, 2);
    CHECK_INT(yields, 20 + 5 + 14 + 5 + 22);
    yields = threads = 0;
    message_show_timed_steps(two, 0);
    run_message();
    CHECK_INT(yields, 20 + 14 + 22);
}
#endif

TEST(an_empty_run_shows_nothing_and_releases_nothing)
{
    static char *none[] = {NULL};
    static struct script_page no_pages[] = {{NULL, 0}};

    setup();
    message_show_timed(none);
    run_message();
    script_show(&(struct script_pages){no_pages, -1, -1});
    threads = 0;
    run_message();
    script_show_lines(&(struct script_lines){none, -1});
    threads = 0;
    run_message();
    CHECK_INT(yields, 0);
    CHECK_INT(window_releases, 0);
    CHECK_INT(pause_offs, 3);
    CHECK_INT(pause_ons, 3);
}

TEST(fades_keep_within_0_and_ff)
{
    setup();
    message_cut_short = TRUE;
    message_window.text_color.argb.a = 200;
    message_fade_text(&message_window, 3, 100);
    CHECK_INT(message_window.text_color.argb.a, 0xff);
    message_window.text_color.argb.a = 50;
    message_fade_text(&message_window, 1, -100);
    CHECK_INT(message_window.text_color.argb.a, 0);
    message_window.text_color.argb.a = 100;
    message_fade_text(&message_window, 1, -100);
    CHECK_INT(message_window.text_color.argb.a, 0);
    message_window.text_color.argb.a = 155;
    message_fade_text(&message_window, 1, 100);
    CHECK_INT(message_window.text_color.argb.a, 0xff);
    message_window.back_color.argb.a = 200;
    message_fade_back(&message_window, 2, 30);
    CHECK_INT(message_window.back_color.argb.a, 0xff);
    message_window.back_color.argb.a = 10;
    message_fade_back(&message_window, 1, -11);
    CHECK_INT(message_window.back_color.argb.a, 0);
    message_window.back_color.argb.a = 11;
    message_fade_back(&message_window, 1, -11);
    CHECK_INT(message_window.back_color.argb.a, 0);
    message_window.back_color.argb.a = 254;
    message_fade_back(&message_window, 1, 1);
    CHECK_INT(message_window.back_color.argb.a, 0xff);
    message_fade_back(&message_window, 0, -100);
    CHECK_INT(message_window.back_color.argb.a, 0xff);
    CHECK_INT(yields, 0);
}
