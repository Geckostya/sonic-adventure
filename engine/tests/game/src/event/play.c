/* playing events, src/event/play.c: the module's load and unload, the
 * event's thread from its start to its end or a skip, control and the
 * messages, the counting tasks around an event that bring the draw and the
 * field's music back, the music lists, the waits, the message window, the
 * calls a script makes on its actors and players, the pad recordings, the
 * eases with their unknown kinds, and the event camera: its path, follow
 * modes, looks and field of view */
#include "check.h"

#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "event/play.c"

/* ---- the trace ------------------------------------------------------------ */

static char trace[16384];

static void add(const char *format, ...)
{
    size_t used = strlen(trace);
    va_list args;

    if (used + 96 > sizeof trace) {
        return;
    }
    if (used != 0) {
        trace[used++] = ' ';
    }
    va_start(args, format);
    vsnprintf(trace + used, sizeof trace - used, format, args);
    va_end(args);
}

/* ---- threads -------------------------------------------------------------- */

/* each fake thread is its own data: 512 bytes, as big as any thread here
 * needs */
static _Alignas(16) char thread_slots[6][512];
static struct thread *current_thread = (struct thread *)thread_slots[0];
static int statuses[6];
static int slot_next = 1;
static Bool create_fails;
static void *created_entry;
static void *created_arg;
static void (*destructor_set)(void);
static int yields;
static void (*on_yield)(void);

static int slot_of(struct thread *thread)
{
    if (thread == NULL) {
        thread = current_thread;
    }
    return (int)(((char *)thread - thread_slots[0]) / 512);
}

void *thread_get_data(struct thread *thread)
{
    return thread != NULL ? (void *)thread : (void *)current_thread;
}

struct thread *thread_create(void *entry, void *arg, int size)
{
    add("thread_create:%d", size);
    if (create_fails) {
        return NULL;
    }
    created_entry = entry;
    created_arg = arg;
    memset(thread_slots[slot_next], 0x5a, 512);
    return (struct thread *)thread_slots[slot_next++];
}

struct thread *thread_create_child(struct thread *parent, void *entry,
                                   void *arg, int size)
{
    add("child:%s:%d", parent == NULL ? "current" : "?", size);
    if (create_fails) {
        return NULL;
    }
    created_entry = entry;
    created_arg = arg;
    return (struct thread *)thread_slots[slot_next++];
}

void thread_start(struct thread *thread, void *entry, void *arg)
{
    add("thread_start:%d", slot_of(thread));
    created_entry = entry;
    created_arg = arg;
}

void thread_destroy(struct thread *thread)
{
    add("thread_destroy:%d", slot_of(thread));
}

void thread_set_status(struct thread *thread, int status)
{
    statuses[slot_of(thread)] = status;
    add("status:%d", status);
}

/* the choice thread's statuses: 0 until choose_after more reads */
static struct thread *choice_thread = (struct thread *)thread_slots[5];
static int choose_after;
static int chosen_value;

int thread_get_status(struct thread *thread)
{
    if (thread == choice_thread) {
        return choose_after-- > 0 ? 0 : chosen_value;
    }
    return statuses[slot_of(thread)];
}

void thread_set_destructor(struct thread *thread, void (*destructor)(void))
{
    destructor_set = destructor;
}

void thread_yield(void)
{
    yields++;
    if (on_yield != NULL) {
        on_yield();
    }
}

/* ---- the bitmap window ---------------------------------------------------- */

static Uint16 window_pixels[16];
static int play_ticks;

void bitmap_init_window(struct bitmap *bitmap)
{
    add("init_window");
    bitmap->pixels = window_pixels;
}

void bitmap_release(struct bitmap *bitmap)
{
    add("bm_release");
    bitmap->pixels = NULL;
}

void bitmap_clear(struct bitmap *bitmap)
{
    add("bm_clear");
}

static int printed_alpha = -1;

void bitmap_print(struct bitmap *bitmap, const char *text)
{
    printed_alpha = bitmap->text_color.argb.a;
    add("print:%s", text);
}

void bitmap_queue(struct bitmap *bitmap)
{
    add("queue");
}

void bitmap_draw(struct bitmap *bitmap)
{
    add("draw");
}

/* each fade takes 10 steps of play time */
void bitmap_fade_in(struct bitmap *bitmap)
{
    add("fade_in");
    bitmap->back_color.argb.a = bitmap->text_color.argb.a = 255;
    play_ticks += 10;
}

void bitmap_fade_out(struct bitmap *bitmap)
{
    add("fade_out");
    play_ticks += 10;
}

void bitmap_fade_in_text(struct bitmap *bitmap)
{
    add("fade_in_text");
    bitmap->text_color.argb.a = 255;
    play_ticks += 10;
}

void bitmap_fade_out_text(struct bitmap *bitmap)
{
    add("fade_out_text");
    bitmap->text_color.argb.a = 0;
    play_ticks += 10;
}

struct thread *bitmap_choose(const char *text)
{
    add("choose:%s", text);
    return choice_thread;
}

int play_time_get(void)
{
    return play_ticks;
}

/* ---- the game ------------------------------------------------------------- */

int string_vformat(char *buffer, const char *format, va_list args)
{
    if (format == NULL) {
        return sprintf(buffer, "(null)");
    }
    return vsprintf(buffer, format, args);
}

int string_format(char *buffer, const char *format, ...)
{
    va_list args;
    int n;

    va_start(args, format);
    n = vsprintf(buffer, format, args);
    va_end(args);
    return n;
}

void stream_destroy(void)
{
    add("stream_destroy");
}

void stream_reset(void)
{
    add("stream_reset");
}

void stream_request_music(int music)
{
    add("music:%d", music);
}

void stream_request_voice(int voice)
{
    add("voice:%d", voice);
}

void stream_stop_voice(void)
{
    add("stop_voice");
}

static Sint32 voice_states[8];
static int voice_reads;

Sint32 stream_voice_state(void)
{
    return voice_states[voice_reads++ & 7];
}

void frame_pacing_init(int interval, int steps)
{
    add("pacing:%d,%d", interval, steps);
}

void field_people_remove(void)
{
    add("people_remove");
}

void field_people_place(void)
{
    add("people_place");
}

void sound_load_voice(void)
{
    add("load_voice");
}

static int stops;
static int first_stop = -1;
static int last_stop;

void sound_stop_id(int id)
{
    if (stops++ == 0) {
        first_stop = id;
    }
    last_stop = id;
}

static struct task count_tasks[4];
static struct task_work count_works[4];
static int count_task_next;

static const char *step_name(void (*step)(struct task *task))
{
    return step == event_end_step     ? "end_step"
           : step == event_music_step ? "music_step"
           : step == event_start_step ? "start_step"
#ifdef SA_US
           : step == event_music_reset_step ? "reset_step"
#endif
                                            : "step?";
}

static struct task fake_players[2];
static struct task_work player_works[2];

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task = &count_tasks[count_task_next & 3];

    add("create:%s:%d:%d", step_name(step), flags, level);
    memset(task, 0, sizeof *task);
    task->work = &count_works[count_task_next & 3];
    memset(task->work, 0, sizeof *task->work);
    task->step = step;
    count_task_next++;
    return task;
}

void task_destroy(struct task *task)
{
    add("destroy");
}

void task_kill(struct task *task)
{
    add("kill:%s", task == &fake_players[0]   ? "p0"
                   : task == &fake_players[1] ? "p1"
                                              : "task");
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    add("pvm:%s", name);
}

static NJS_TEXLIST tex_a, tex_b;

Sint32 njLoadTexture(NJS_TEXLIST *texlist)
{
    add("load:%s", texlist == &tex_a ? "a" : texlist == &tex_b ? "b" : "?");
    return 7;
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    add("release:%s", texlist == &tex_a ? "a" : texlist == &tex_b ? "b" : "?");
    return 9;
}

Bool npc_leave(void)
{
    add("npc_leave");
    return TRUE;
}

struct task *npc_return(void)
{
    add("npc_return");
    return NULL;
}

void particle_release_all(void)
{
    add("particles");
}

void njSetPerspective(Angle ang)
{
    add("fov:%d", (int)ang);
}

static Bool read_fails;
static void entry(int phase);
static struct texture_pvm module_textures[] = {
    {"ev_a", &tex_a},
    {NULL, &tex_b},
    {"never", NULL},
};

/* a read puts a module head at dest */
int loader_read_prs(char *name, void *dest)
{
    add("prs:%s", name);
    if (read_fails) {
        return -1;
    }
    ((struct event_module *)dest)->entry = entry;
    ((struct event_module *)dest)->textures = module_textures;
    return 0;
}

void njWaitVSync(void)
{
    add("vsync");
}

void syCachePurgeAll(void)
{
    add("purge");
}

void message_cut(void)
{
    add("message_cut");
}

void pad_enable(void)
{
    add("pads_on");
}

void pad_disable(void)
{
    add("pads_off");
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    add("override:%s:%d:%d", step == camera_step_event ? "event" : "?",
        adjust, type);
}

void camera_restore(void)
{
    add("camera_restore");
}

int skip_wait(int left)
{
    add("skip_wait:%d", left);
    return 1;
}

static struct task actor_task;
static struct task_work actor_work;

struct task *event_actor_create(void)
{
    add("actor");
    memset(&actor_work, 0, sizeof actor_work);
    actor_task.work = &actor_work;
    return &actor_task;
}

static struct task *players[2];

struct task *player_get_task(Uint8 player)
{
    return player < 2 ? players[player] : NULL;
}

Bool player_set_history(Uint8 player, int steps, NJS_POINT3 *pos,
                        struct angles *ang)
{
    add("history:%d:%d:%g,%g,%g:%s", player, steps, pos->x, pos->y, pos->z,
        ang == NULL ? "null" : "ang");
    return TRUE;
}

void player_set_mode(Uint8 player, Uint8 mode)
{
    add("mode:%d:%d", player, mode);
}

void player_set_speed(Uint8 player, Float x, Float y, Float z)
{
    add("speed:%d:%g,%g,%g", player, x, y, z);
}

static struct player record;

struct player *player_get(Uint8 player)
{
    return &record;
}

void event_mouth_start(struct task_work *work, const char *text)
{
    add("mouth:%s", text);
}

void event_mouth_stop(struct task_work *work)
{
    add("mouth_stop");
}

void event_motions_add_action(struct task_work *work, NJS_ACTION *action,
                              NJS_TEXLIST *texlist, Float speed, int flags,
                              int blend)
{
    add("add_action:%g:%d:%d", speed, flags, blend);
}

void event_motions_add(struct task_work *work, NJS_OBJECT *object,
                       NJS_MOTION *motion, NJS_TEXLIST *texlist, Float speed,
                       int flags, int blend)
{
    add("add_motion:%g:%d:%d", speed, flags, blend);
}

void event_motions_clear(struct task_work *work)
{
    add("motions_clear");
}

void event_paths_add(struct task_work *work, struct event_path *path,
                     Float speed, int flags)
{
    add("add_path:%g:%d", speed, flags);
}

void event_paths_clear(struct task_work *work)
{
    add("paths_clear");
}

static Uint16 stage_act;

Uint16 stage_get_stage_act(void)
{
    return stage_act;
}

Float njFraction(Float n)
{
    return n - floorf(n);
}

/* ---- helpers -------------------------------------------------------------- */

static struct task_work camera;
static struct event_work actor_event;
static struct collision_work actor_collision;
static struct collision_shape actor_shape;

static struct event_thread *current(void)
{
    return (struct event_thread *)current_thread;
}

static void setup(void)
{
    memset(thread_slots, 0, sizeof thread_slots);
    memset(statuses, 0, sizeof statuses);
    current_thread = (struct thread *)thread_slots[0];
    slot_next = 1;
    camera_work = &camera;
    event_init();
    memset(&loaded_event, 0, sizeof loaded_event);
    trace[0] = '\0';
    yields = 0;
    on_yield = NULL;
    count_task_next = 0;
}

/* an event whose thread is the current one */
static struct event *playing(void)
{
    loaded_event.thread = current_thread;
    current()->event = &loaded_event;
    return &loaded_event;
}

static void run_steps(struct task *task, int count)
{
    while (count-- > 0) {
        task->step(task);
    }
}

/* ---- control and the messages --------------------------------------------- */

TEST(the_start_forgets_everything)
{
    events_played[3] = 1;
    events_played[EVENT_COUNT - 1] = 1;
    messages_shown = 0;
    event_current = 9;
    module_loaded = 1;
    event_module = (struct event_module *)8;
    event_controlling = &loaded_event;
    event_init();
    CHECK_INT(events_played[3], 0);
    CHECK_INT(events_played[EVENT_COUNT - 1], 0);
    CHECK_INT(messages_shown, 1);
    CHECK_INT(event_current, -1);
    CHECK_INT(module_loaded, 0);
    CHECK_PTR(event_module, NULL);
    CHECK_PTR(event_controlling, NULL);
}

TEST(y_toggles_the_messages_while_an_event_has_control)
{
    static PDS_PERIPHERAL pad;

    setup();
    per_info[0] = &pad;
    pad.press = PDD_DGT_TY;
    event_toggle_messages();
    CHECK_INT(messages_shown, 1);
    event_controlling = &loaded_event;
    event_toggle_messages();
    CHECK_INT(messages_shown, 0);
    event_toggle_messages();
    CHECK_INT(messages_shown, 1);
    pad.press = PDD_DGT_TA | PDD_DGT_TX;
    event_toggle_messages();
    CHECK_INT(messages_shown, 1);
    pad.press = PDD_DGT_TY | PDD_DGT_TA;
    event_toggle_messages();
    CHECK_INT(messages_shown, 0);
}

TEST(the_pads)
{
    setup();
    event_pads_off();
    event_pads_on();
    CHECK_STR(trace, "pads_off pads_on");
}

TEST(control_is_taken_once_and_released_by_its_holder)
{
    static struct event other;

    setup();
    playing();
    CHECK(!event_in_control());
    event_take_control();
    CHECK_PTR(event_controlling, &loaded_event);
    CHECK(event_in_control());
    /* another event can't take it, or release it */
    current()->event = &other;
    event_take_control();
    CHECK_PTR(event_controlling, &loaded_event);
    event_release_control();
    CHECK_PTR(event_controlling, &loaded_event);
    current()->event = &loaded_event;
    event_release_control();
    CHECK_PTR(event_controlling, NULL);
    CHECK(!event_in_control());
}

TEST(a_threads_end_gives_back_what_its_event_held)
{
    static struct event other;

    setup();
    playing();
    event_controlling = &loaded_event;
    event_camera.owner = &loaded_event;
    current()->window.pixels = window_pixels;
    event_thread_destroy();
    CHECK_STR(trace, "bm_release camera_restore");
    CHECK_PTR(event_controlling, NULL);
    CHECK_PTR(event_camera.owner, NULL);
    CHECK_PTR(loaded_event.thread, NULL);
    /* what another event holds stays */
    playing();
    trace[0] = '\0';
    event_controlling = &other;
    event_camera.owner = &other;
    event_thread_destroy();
    CHECK_STR(trace, "bm_release");
    CHECK_PTR(event_controlling, &other);
    CHECK_PTR(event_camera.owner, &other);
    CHECK_PTR(loaded_event.thread, NULL);
}

/* ---- the counting tasks --------------------------------------------------- */

TEST(the_start_keeps_the_draw_off_16_steps)
{
    struct task *task;

    setup();
    task = task_create(TASK_WORK, 0, event_start_step);
    trace[0] = '\0';
    draw_off = FALSE;
    task->work->timer = 50;
    task->step(task);
    CHECK_INT(task->work->mode, COUNT_STEPS);
    CHECK_INT(task->work->timer, 0);
    CHECK_INT(draw_off, FALSE);
    run_steps(task, START_STEPS - 1);
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(task->work->timer, START_STEPS - 1);
    CHECK_STR(trace, "");
    task->step(task);
    CHECK_INT(draw_off, FALSE);
    CHECK_STR(trace, "destroy");
}

TEST(the_end_brings_the_draw_back_after_7_steps_and_ends_after_8)
{
    struct task *task;

    setup();
    task = task_create(TASK_WORK, 0, event_end_step);
    trace[0] = '\0';
    task->work->timer = 50;
    draw_off = TRUE;
    event_ending = -1;
    task->step(task);
    CHECK_INT(task->work->timer, 0);
    CHECK_INT(task->work->mode, COUNT_STEPS);
    run_steps(task, END_DRAW_STEPS - 1);
    CHECK_INT(draw_off, TRUE);
    task->step(task);
    CHECK_INT(draw_off, FALSE);
    CHECK_INT(event_ending, -1);
    draw_off = TRUE;
    CHECK_STR(trace, "");
    task->step(task);
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(event_ending, 0);
    CHECK_STR(trace, "destroy");
}

static const char *music_after(int stage, int act, int later_act)
{
    struct task *task;

    setup();
    stage_act = (Uint16)(stage << 8 | act);
    task = task_create(TASK_WORK, 0, event_music_step);
    task->work->timer = 50;
    task->step(task);
    stage_act = (Uint16)(stage << 8 | later_act);
    run_steps(task, MUSIC_STEPS - 1);
    trace[0] = '\0';
    task->step(task);
    return trace;
}

TEST(the_fields_music_starts_again_after_8_steps)
{
    char expected[64];

    snprintf(expected, sizeof expected, "stream_reset music:%d destroy",
             MUSIC_S_SQUARE);
    CHECK_STR(music_after(STAGE_STATION_SQUARE, 3, 3), expected);
    CHECK_STR(music_after(STAGE_STATION_SQUARE, 0, 0), expected);
    snprintf(expected, sizeof expected, "stream_reset music:%d destroy",
             MUSIC_EGCARER1);
    CHECK_STR(music_after(STAGE_EGG_CARRIER, 0, 0), expected);
    CHECK_STR(music_after(STAGE_EGG_CARRIER_2, 0, 0), expected);
    CHECK_STR(music_after(STAGE_EGG_CARRIER_3, 0, 0), expected);
    CHECK_STR(music_after(STAGE_EGG_CARRIER_INSIDE, 4, 4), expected);
    snprintf(expected, sizeof expected, "stream_reset music:%d destroy",
             MUSIC_MSTCLN);
    CHECK_STR(music_after(STAGE_MYSTIC_RUINS, MYSTIC_RUINS_STATION,
                          MYSTIC_RUINS_STATION),
              expected);
    CHECK_STR(music_after(STAGE_MYSTIC_RUINS, MYSTIC_RUINS_ISLAND,
                          MYSTIC_RUINS_ISLAND),
              expected);
    CHECK_STR(music_after(STAGE_MYSTIC_RUINS, MYSTIC_RUINS_JUNGLE,
                          MYSTIC_RUINS_JUNGLE),
              expected);
    snprintf(expected, sizeof expected, "stream_reset music:%d destroy",
             MUSIC_FINALEG1);
    CHECK_STR(music_after(STAGE_MYSTIC_RUINS, MYSTIC_RUINS_BASE,
                          MYSTIC_RUINS_BASE),
              expected);
    /* the ruins' other acts, the past and any other stage play nothing */
    CHECK_STR(music_after(STAGE_MYSTIC_RUINS, 4, 4), "destroy");
    CHECK_STR(music_after(STAGE_PAST, 0, 0), "destroy");
    CHECK_STR(music_after(STAGE_BEACH, 0, 0), "destroy");
}

TEST(no_music_when_the_act_changed_or_an_event_plays)
{
    struct task *task;

    CHECK_STR(music_after(STAGE_STATION_SQUARE, 3, 4), "destroy");
    /* only the act's byte counts: another stage with the same act plays
     * that stage's music */
    setup();
    stage_act = (Uint16)(STAGE_BEACH << 8 | 1);
    task = task_create(TASK_WORK, 0, event_music_step);
    task->step(task);
    CHECK_INT(task->work->submode, 1);
    stage_act = (Uint16)(STAGE_STATION_SQUARE << 8 | 1);
    run_steps(task, MUSIC_STEPS - 1);
    trace[0] = '\0';
    task->step(task);
    CHECK(strncmp(trace, "stream_reset music:", 19) == 0);
    /* an event playing */
    setup();
    stage_act = STAGE_STATION_SQUARE << 8;
    task = task_create(TASK_WORK, 0, event_music_step);
    task->step(task);
    event_current = 5;
    run_steps(task, MUSIC_STEPS - 1);
    trace[0] = '\0';
    task->step(task);
    CHECK_STR(trace, "destroy");
    /* event 0 plays too */
    setup();
    stage_act = STAGE_STATION_SQUARE << 8;
    task = task_create(TASK_WORK, 0, event_music_step);
    task->step(task);
    event_current = 0;
    run_steps(task, MUSIC_STEPS - 1);
    trace[0] = '\0';
    task->step(task);
    CHECK_STR(trace, "destroy");
}

#ifdef SA_US
TEST(us_after_event_0x166_only_the_streams_reset)
{
    struct task *task;

    setup();
    stage_act = STAGE_STATION_SQUARE << 8 | 2;
    task = task_create(TASK_WORK, 0, event_music_reset_step);
    task->work->timer = 50;
    task->step(task);
    CHECK_INT(task->work->submode, 2);
    CHECK_INT(task->work->timer, 0);
    run_steps(task, MUSIC_STEPS - 1);
    trace[0] = '\0';
    task->step(task);
    CHECK_STR(trace, "stream_reset destroy");
    /* not when the act changed, or an event plays */
    task = task_create(TASK_WORK, 0, event_music_reset_step);
    task->step(task);
    stage_act = STAGE_STATION_SQUARE << 8 | 3;
    trace[0] = '\0';
    run_steps(task, MUSIC_STEPS);
    CHECK_STR(trace, "destroy");
    stage_act = STAGE_STATION_SQUARE << 8 | 2;
    task = task_create(TASK_WORK, 0, event_music_reset_step);
    task->step(task);
    event_current = 1;
    trace[0] = '\0';
    run_steps(task, MUSIC_STEPS);
    CHECK_STR(trace, "destroy");
}
#endif

/* ---- the music lists ------------------------------------------------------ */

TEST(the_field_music_plays_unless_the_event_is_listed)
{
    size_t i;

    setup();
    CHECK(event_check_music());
    for (i = 0; music_events[i] >= 0; i++) {
        event_current = music_events[i];
        CHECK(!event_check_music());
    }
    CHECK_INT((int)i, 43);
    /* an event the list lacks: the port stops at the end of the list */
    event_current = 0x0002;
    CHECK(event_check_music());
    event_current = 0x00f4;
    CHECK(event_check_music());
    event_current = 0;
    CHECK(event_check_music());
}

TEST(the_leave_puts_the_game_back)
{
    setup();
    event_current = 0x0002;
    event_ending = 0;
    event_leave();
    CHECK_STR(trace, "stream_destroy pacing:2,2 load_voice people_place "
                     "create:end_step:2:0 create:music_step:2:0");
    CHECK_INT(event_ending, -1);
    CHECK_INT(event_current, -1);
}

TEST(after_a_kept_event_the_music_isnt_started)
{
    static const int kept[] = {0x001a, 0x004b, 0x00c1, 0x0028,
                               0x0038, 0x008a, 0x0166};
    size_t i;

    for (i = 0; i < sizeof kept / sizeof kept[0]; i++) {
        setup();
        event_current = kept[i];
        event_leave();
        CHECK(strstr(trace, "music_step") == NULL);
        CHECK(strstr(trace, "end_step") != NULL);
#ifdef SA_US
        CHECK_INT(strstr(trace, "create:reset_step:2:0") != NULL,
                  kept[i] == 0x166);
#endif
        CHECK_INT(event_current, -1);
    }
}

/* ---- loading -------------------------------------------------------------- */

static int phases[8];
static int phase_count;

static void entry(int phase)
{
    add("entry:%d", phase);
    phases[phase_count++ & 7] = phase;
}

/* the module's bytes, mapped once */
static int *module_words(void)
{
    static int *words;

    if (words == NULL) {
        words = host_map(0x0cb80000, EVENT_MODULE_SIZE);
    }
    return words;
}

/* the waits drawn since the trace was cleared */
static int count_of_draws(void)
{
    const char *at = trace;
    int count = 0;

    while ((at = strstr(at, "draw")) != NULL) {
        if ((at == trace || at[-1] == ' ') && (at[4] == ' ' || at[4] == '\0')) {
            count++;
        }
        at += 4;
    }
    return count;
}

TEST(a_module_is_read_and_loaded)
{
    int *word;

    setup();
    word = module_words();
    word[4] = 5;
    word[EVENT_MODULE_SIZE / 4 - 1] = 7;
    module_loaded = 0;
    event_load(0x1a);
    CHECK_STR(trace, "stream_destroy vsync prs:ev001A.prs purge pvm:ev_a "
                     "load:b entry:0 stream_reset");
    CHECK_PTR(event_module, (struct event_module *)0x0cb80000);
    CHECK_INT(module_loaded, 1);
    CHECK_PTR(loaded_event.entry, entry);
    CHECK_PTR(loaded_event.thread, NULL);
    CHECK_INT(loaded_event.number, 0x1a);
    CHECK_INT(phases[0], EVENT_LOAD);
    /* the module's bytes were zeroed before the read, to the last */
    CHECK_INT(word[4], 0);
    CHECK_INT(word[EVENT_MODULE_SIZE / 4 - 1], 0);
}

TEST(a_module_that_fails_to_read)
{
    int *word;

    setup();
    word = module_words();
    word[3] = 5;
    read_fails = TRUE;
    event_load(0x123);
    CHECK_STR(trace, "stream_destroy vsync prs:ev0123.prs stream_reset");
    CHECK_PTR(event_module, NULL);
    CHECK_INT(module_loaded, 0);
    CHECK_INT(word[3], 0);
    read_fails = FALSE;
}

TEST(a_number_below_0_takes_the_module_in_memory)
{
    struct event_module *loaded;

    setup();
    loaded = (struct event_module *)module_words();
    loaded->entry = entry;
    loaded->textures = module_textures + 1;
    module_words()[5] = 77;
    loaded_event.thread = current_thread;
    event_load(-1);
    CHECK_STR(trace, "purge load:b entry:0 stream_reset");
    CHECK_INT(loaded_event.number, -1);
    CHECK_PTR(loaded_event.thread, NULL);
    CHECK_PTR(loaded_event.entry, entry);
    CHECK_PTR(event_module, loaded);
    CHECK_INT(module_loaded, 1);
    /* nothing was zeroed */
    CHECK_INT(module_words()[5], 77);
}

TEST(the_unload_ends_the_thread_and_the_entry)
{
    setup();
    module_words();
    event_load(1);
    trace[0] = '\0';
    loaded_event.thread = (struct thread *)thread_slots[2];
    event_unload();
    CHECK_STR(trace, "thread_destroy:2 entry:3");
    CHECK_PTR(loaded_event.thread, NULL);
    CHECK_PTR(loaded_event.entry, NULL);
    CHECK_PTR(event_module, NULL);
    CHECK_INT(module_loaded, 0);
    /* again, nothing */
    trace[0] = '\0';
    module_loaded = 1;
    event_unload();
    CHECK_STR(trace, "");
    CHECK_INT(module_loaded, 0);
    /* a module without a thread or an entry */
    event_module = (struct event_module *)module_words();
    loaded_event.entry = NULL;
    event_unload();
    CHECK_STR(trace, "");
    CHECK_PTR(event_module, NULL);
}

/* ---- starting and skipping ------------------------------------------------ */

TEST(the_start_creates_the_thread)
{
    struct event_thread *data;

    setup();
    module_words();
    event_load(0x30);
    trace[0] = '\0';
    draw_off = FALSE;
    recording_on = TRUE;
    events_played[0x30] = 0;
    CHECK(!event_is_playing(0));
    event_start();
    CHECK_STR(trace, "create:start_step:2:0 thread_create:0 stream_destroy "
                     "stream_reset pacing:2,1 people_remove message_cut");
    CHECK_PTR(loaded_event.thread, (struct thread *)thread_slots[1]);
    CHECK_PTR(created_entry, (void *)event_play);
    CHECK_PTR(created_arg, (void *)entry);
    CHECK_PTR(destructor_set, event_thread_destroy);
    data = thread_get_data(loaded_event.thread);
    CHECK_PTR(data->event, &loaded_event);
    CHECK_PTR(data->window.pixels, NULL);
    CHECK_INT(data->window.mode, 0);
    CHECK_INT(data->window.text_color.color, 0);
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(events_played[0x30], 1);
    CHECK(event_was_played(0x30));
    CHECK(!event_was_played(0x31));
    CHECK_INT(event_current, 0x30);
    CHECK_INT(recording_on, FALSE);
    /* a new thread reads EVENT_LOAD, which plays */
    CHECK(event_is_playing(0));
}

TEST(a_start_without_a_thread)
{
    setup();
    module_words();
    event_load(0x31);
    create_fails = TRUE;
    event_start();
    CHECK_PTR(loaded_event.thread, NULL);
    CHECK_INT(event_current, 0x31);
    CHECK_INT(events_played[0x31], 1);
    CHECK(!event_is_playing(0));
    create_fails = FALSE;
}

TEST(a_start_while_playing_ends_the_event)
{
    setup();
    module_words();
    event_load(0x40);
    event_start();
    statuses[1] = EVENT_PLAY;
    trace[0] = '\0';
    recording_on = TRUE;
    event_start();
    CHECK_STR(trace, "stream_destroy pacing:2,2 load_voice people_place "
                     "create:end_step:2:0 create:music_step:2:0");
    CHECK_INT(event_current, -1);
    CHECK_INT(recording_on, FALSE);
    CHECK_INT(event_ending, -1);
}

TEST(a_thread_whose_status_is_none_starts_over)
{
    setup();
    module_words();
    event_load(0x40);
    event_start();
    statuses[1] = EVENT_NONE;
    trace[0] = '\0';
    created_entry = NULL;
    event_start();
    CHECK(strncmp(trace, "create:start_step:2:0 thread_start:1 ", 37) == 0);
    CHECK_PTR(created_entry, (void *)event_play);
    CHECK_PTR(created_arg, (void *)entry);
    CHECK_PTR(loaded_event.thread, (struct thread *)thread_slots[1]);
}

TEST(a_skip_restarts_the_controlling_event_at_its_end)
{
    setup();
    module_words();
    event_load(0x40);
    event_start();
    trace[0] = '\0';
    event_skip();
    CHECK_STR(trace, "");
    event_controlling = &loaded_event;
    statuses[1] = EVENT_LOAD;
    event_skip();
    CHECK_STR(trace, "");
    statuses[1] = EVENT_END;
    event_skip();
    CHECK_STR(trace, "");
    statuses[1] = EVENT_PLAY;
    event_skip();
    CHECK_STR(trace, "thread_start:1");
    CHECK_PTR(created_entry, (void *)event_skip_to_end);
    CHECK_PTR(created_arg, (void *)entry);
}

TEST(a_skip_of_an_event_without_a_thread)
{
    setup();
    module_words();
    event_load(0x40);
    trace[0] = '\0';
    event_controlling = &loaded_event;
    event_skip();
    CHECK_STR(trace, "");
}

/* ---- the thread ----------------------------------------------------------- */

static void play_thread(void (*run)(void (*entry)(int phase)))
{
    setup();
    module_words();
    event_load(0x50);
    event_start();
    current_thread = loaded_event.thread;
    event_controlling = &loaded_event;
    stops = 0;
    trace[0] = '\0';
    yields = 0;
    draw_off = FALSE;
    run(entry);
}

TEST(the_thread_plays_ends_and_puts_everything_back)
{
    char expected[512];

    play_thread(event_play);
    snprintf(expected, sizeof expected,
             "npc_leave status:1 entry:1 status:2 entry:2 particles "
             "release:a release:b stream_destroy pacing:2,2 load_voice "
             "people_place create:end_step:2:0 create:music_step:2:0 "
             "fov:%d npc_return",
             (int)FOV);
    CHECK_STR(trace, expected);
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(yields, 2);
    CHECK_INT(stops, EVENT_SOUND_PLAY_IDS);
    CHECK_INT(first_stop, (int)(intptr_t)current_thread);
    CHECK_INT(last_stop, (int)(intptr_t)current_thread + 31);
    CHECK_PTR(event_controlling, NULL);
    CHECK_INT(event_current, -1);
}

TEST(the_thread_keeps_another_events_control)
{
    static struct event other;

    setup();
    module_words();
    event_load(0x50);
    event_start();
    current_thread = loaded_event.thread;
    event_controlling = &other;
    event_play(entry);
    CHECK_PTR(event_controlling, &other);
}

TEST(the_skip_runs_from_the_end)
{
    char expected[512];

    play_thread(event_skip_to_end);
    snprintf(expected, sizeof expected,
             "status:2 entry:2 particles release:a release:b stream_destroy "
             "pacing:2,2 load_voice people_place create:end_step:2:0 "
             "create:music_step:2:0 fov:%d npc_return",
             (int)FOV);
    CHECK_STR(trace, expected);
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(stops, EVENT_SOUND_PLAY_IDS);
    CHECK_INT(first_stop, (int)(intptr_t)current_thread);
    CHECK_INT(last_stop, (int)(intptr_t)current_thread + 31);
    CHECK_INT(yields, 2);
    CHECK_INT(event_current, -1);
    /* the skip leaves control to the thread's destructor */
    CHECK_PTR(event_controlling, &loaded_event);
}

TEST(the_end_closes_an_open_window)
{
    setup();
    module_words();
    event_load(0x50);
    event_start();
    current_thread = loaded_event.thread;
    current()->window.pixels = window_pixels;
    trace[0] = '\0';
    event_skip_to_end(entry);
    CHECK(strstr(trace, "particles fade_out bm_release release:a") != NULL);
    current()->window.pixels = window_pixels;
    trace[0] = '\0';
    event_play(entry);
    CHECK(strstr(trace, "particles fade_out bm_release release:a") != NULL);
}

/* ---- waits and the window ------------------------------------------------- */

TEST(a_wait_draws_the_window_and_yields_each_step)
{
    setup();
    playing();
    event_wait(3);
    CHECK_STR(trace, "draw draw draw");
    CHECK_INT(yields, 3);
    trace[0] = '\0';
    event_wait(0);
    CHECK_STR(trace, "");
    CHECK_INT(yields, 3);
}

TEST(a_skips_wait_lasts_one_step)
{
    setup();
    playing();
    event_skipping = TRUE;
    event_wait(40);
    CHECK_STR(trace, "skip_wait:40 draw");
    CHECK_INT(yields, 1);
    event_skipping = FALSE;
}

TEST(the_first_message_opens_the_window)
{
    struct bitmap *window;

    setup();
    playing();
    window = &current()->window;
    event_message_show("hi");
    CHECK_STR(trace, "init_window bm_clear print:hi queue fade_in");
    CHECK_INT(window->mode, BITMAP_EVENT);
    /* the next fades the text out and in */
    trace[0] = '\0';
    event_message_show("there");
    CHECK_STR(trace, "fade_out_text bm_clear print:there queue fade_in_text");
    /* with the text already out, no fade out */
    trace[0] = '\0';
    window->text_color.argb.a = 0;
    event_message_show("again");
    CHECK_STR(trace, "bm_clear print:again queue fade_in_text");
    /* with the back out too, the whole window fades in */
    trace[0] = '\0';
    window->text_color.argb.a = 0;
    window->back_color.argb.a = 0;
    event_message_show("all");
    CHECK_STR(trace, "bm_clear print:all queue fade_in");
    /* a back still showing with the text out fades only the text in */
    trace[0] = '\0';
    window->text_color.argb.a = 0;
    window->back_color.argb.a = 1;
    event_message_show("one");
    CHECK_STR(trace, "bm_clear print:one queue fade_in_text");
}

TEST(a_new_window_starts_clear)
{
    struct bitmap *window;

    setup();
    playing();
    window = &current()->window;
    window->text_color.argb.a = 9;
    window->back_color.argb.a = 9;
    event_message_show("x");
    /* no text fade out, and the whole window fades in */
    CHECK_STR(trace, "init_window bm_clear print:x queue fade_in");
}

TEST(a_skip_shows_no_message)
{
    struct bitmap *window;

    setup();
    playing();
    window = &current()->window;
    window->text_color.argb.a = 9;
    window->back_color.argb.a = 9;
    event_skipping = TRUE;
    event_message_show("x");
    CHECK_STR(trace, "");
    CHECK_INT(window->text_color.argb.a, 0);
    CHECK_INT(window->back_color.argb.a, 0);
    CHECK_PTR(window->pixels, NULL);
    event_skipping = FALSE;
}

#ifdef SA_US
TEST(us_a_null_message_shows_nothing)
{
    setup();
    playing();
    event_message_show(NULL);
    event_message_printf(NULL);
    CHECK_STR(trace, "");
}
#endif

TEST(a_message_waits_what_the_fade_leaves)
{
    setup();
    playing();
    play_ticks = 100;
    event_message_wait(30, "a");
    /* the fade in took 10 of the 30 */
    CHECK_INT(count_of_draws(), 20);
    trace[0] = '\0';
    event_message_wait(20, "b");
    /* out and in took all 20 */
    CHECK_INT(count_of_draws(), 0);
    trace[0] = '\0';
    event_message_wait(21, "b");
    CHECK_INT(count_of_draws(), 1);
    trace[0] = '\0';
    event_message_wait(5, "c");
    CHECK_INT(count_of_draws(), 0);
    CHECK(strstr(trace, "print:c") != NULL);
}

TEST(a_formatted_message)
{
    setup();
    playing();
    event_message_printf("%d rings and %s", 42, "a ring");
    CHECK_STR(trace, "init_window bm_clear print:42 rings and a ring queue "
                     "fade_in");
}

TEST(a_formatted_message_and_wait)
{
    setup();
    playing();
    event_message_wait_printf(30, "%s!", "go");
#ifdef SA_US
    /* the US test is backwards: a format shows nothing and waits it all */
    CHECK_INT(count_of_draws(), 30);
    CHECK(strstr(trace, "print") == NULL);
#else
    CHECK(strncmp(trace, "init_window bm_clear print:go! queue fade_in", 44) ==
          0);
    CHECK_INT(count_of_draws(), 20);
#endif
    trace[0] = '\0';
    event_message_wait_printf(0, "%s", "x");
    CHECK_INT(count_of_draws(), 0);
}

TEST(the_window_closes)
{
    struct bitmap *window;

    setup();
    playing();
    window = &current()->window;
    event_message_close();
    CHECK_STR(trace, "");
    window->pixels = window_pixels;
    event_message_close();
    CHECK_STR(trace, "fade_out bm_release");
    CHECK_PTR(window->pixels, NULL);
    /* a skip clears it at once */
    trace[0] = '\0';
    window->pixels = window_pixels;
    window->text_color.argb.a = window->back_color.argb.a = 200;
    event_skipping = TRUE;
    event_message_close();
    CHECK_STR(trace, "bm_release");
    CHECK_INT(window->text_color.argb.a, 0);
    CHECK_INT(window->back_color.argb.a, 0);
    event_skipping = FALSE;
}

TEST(the_text_clears)
{
    struct bitmap *window;

    setup();
    playing();
    window = &current()->window;
    window->text_color.argb.a = 200;
    window->back_color.argb.a = 200;
    event_message_clear();
    CHECK_STR(trace, "fade_out_text");
    window->text_color.argb.a = 200;
    trace[0] = '\0';
    event_skipping = TRUE;
    event_message_clear();
    CHECK_STR(trace, "");
    CHECK_INT(window->text_color.argb.a, 0);
    CHECK_INT(window->back_color.argb.a, 200);
    event_skipping = FALSE;
}

TEST(a_choice_waits_for_its_answer)
{
    setup();
    playing();
    choose_after = 3;
    chosen_value = 2;
    CHECK_INT(event_message_choose("yes\nno"), 2);
    CHECK_STR(trace, "choose:yes\nno draw draw draw thread_destroy:5");
    CHECK_INT(yields, 3);
    trace[0] = '\0';
    choose_after = 0;
    chosen_value = -1;
    CHECK_INT(event_message_choose("q"), -1);
    CHECK_STR(trace, "choose:q thread_destroy:5");
}

/* ---- actors and players --------------------------------------------------- */

TEST(textures_pass_through)
{
    setup();
    CHECK_INT(event_load_texlist(&tex_a), 7);
    CHECK_INT(event_release_texlist(&tex_b), 9);
    CHECK_STR(trace, "load:a release:b");
}

TEST(an_actor_is_placed_in_its_slot)
{
    struct task *slot = NULL;

    setup();
    event_place_actor(&slot, 1.0F, 2.0F, 3.0F, 4, 5, 6);
    CHECK_STR(trace, "actor");
    CHECK_PTR(slot, &actor_task);
    CHECK_FLOAT(actor_work.pos.x, 1.0F);
    CHECK_FLOAT(actor_work.pos.y, 2.0F);
    CHECK_FLOAT(actor_work.pos.z, 3.0F);
    CHECK_INT(actor_work.ang.x, 4);
    CHECK_INT(actor_work.ang.y, 5);
    CHECK_INT(actor_work.ang.z, 6);
    /* again: the old one is killed first */
    trace[0] = '\0';
    event_place_actor(&slot, 0.0F, 0.0F, 0.0F, 0, 0, 0);
    CHECK_STR(trace, "kill:task actor");
}

static struct task *make_actor(void)
{
    add("made");
    memset(&actor_work, 0, sizeof actor_work);
    actor_task.work = &actor_work;
    return &actor_task;
}

TEST(a_task_is_placed_in_its_slot)
{
    struct task *slot = &fake_players[0];

    setup();
    event_place_task(&slot, make_actor, 7.0F, 8.0F, 9.0F, 0x100, 0x200, 0x300);
    CHECK_STR(trace, "kill:p0 made");
    CHECK_PTR(slot, &actor_task);
    CHECK_FLOAT(actor_work.pos.x, 7.0F);
    CHECK_FLOAT(actor_work.pos.y, 8.0F);
    CHECK_FLOAT(actor_work.pos.z, 9.0F);
    CHECK_INT(actor_work.ang.x, 0x100);
    CHECK_INT(actor_work.ang.y, 0x200);
    CHECK_INT(actor_work.ang.z, 0x300);
    slot = NULL;
    trace[0] = '\0';
    event_place_task(&slot, make_actor, 0.0F, 0.0F, 0.0F, 0, 0, 0);
    CHECK_STR(trace, "made");
}

TEST(kill_a_slots_task)
{
    struct task *slot = &fake_players[1];

    setup();
    event_kill_task(&slot);
    CHECK_PTR(slot, NULL);
    event_kill_task(&slot);
    CHECK_STR(trace, "kill:p1");
}

static struct task *actor(void)
{
    memset(&actor_work, 0, sizeof actor_work);
    memset(&actor_event, 0, sizeof actor_event);
    memset(&actor_collision, 0, sizeof actor_collision);
    memset(&actor_shape, 0, sizeof actor_shape);
    actor_task.work = &actor_work;
    actor_work.event = &actor_event;
    actor_work.collision = &actor_collision;
    actor_collision.shapes = &actor_shape;
    actor_collision.kind = 3;
    return &actor_task;
}

TEST(clearing_a_task_stops_everything)
{
    struct task *task;

    setup();
    event_clear_task(NULL);
    CHECK_STR(trace, "");
    task = actor();
    actor_event.look = EVENT_LOOK_POINT;
    actor_event.action = EVENT_ACTION_RUN;
    actor_event.speed = 3.0F;
    actor_event.accel = 1.0F;
    event_clear_task(task);
    CHECK_STR(trace, "motions_clear paths_clear mouth_stop");
    CHECK_INT(actor_event.look, EVENT_LOOK_NONE);
    CHECK_INT(actor_event.action, EVENT_ACTION_NONE);
    CHECK_FLOAT(actor_event.speed, 0.0F);
    CHECK_FLOAT(actor_event.accel, 0.0F);
}

TEST(set_a_tasks_place_angles_and_looks)
{
    struct task *task;

    setup();
    event_set_pos(NULL, 1.0F, 1.0F, 1.0F);
    event_set_ang(NULL, 1, 1, 1);
    event_set_flags(NULL, 1);
    event_set_offset(NULL, 1.0F, 1.0F, 1.0F);
    event_set_shadow(NULL, 1.0F);
    event_set_radius(NULL, 1.0F);
    fun_8c04d0c6(NULL, 3);
    task = actor();
    event_set_pos(task, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(actor_work.pos.x, 1.0F);
    CHECK_FLOAT(actor_work.pos.y, 2.0F);
    CHECK_FLOAT(actor_work.pos.z, 3.0F);
    CHECK_STR(trace, "");
    event_set_ang(task, 0x100, 0x1000, 0x300);
    CHECK_INT(actor_work.ang.x, 0x100);
    CHECK_INT(actor_work.ang.y, 0x3000);
    CHECK_INT(actor_work.ang.z, 0x300);
    event_set_ang(task, 0, 0x8000, 0);
    CHECK_INT(actor_work.ang.y, -0x4000);
    event_set_flags(task, 0x1ff);
    CHECK_INT(actor_event.flags, 0xff);
    event_set_offset(task, 4.0F, 5.0F, 6.0F);
    CHECK_FLOAT(actor_event.offset.x, 4.0F);
    CHECK_FLOAT(actor_event.offset.y, 5.0F);
    CHECK_FLOAT(actor_event.offset.z, 6.0F);
    CHECK_FLOAT(actor_shape.center.x, 4.0F);
    CHECK_FLOAT(actor_shape.center.y, 5.0F);
    CHECK_FLOAT(actor_shape.center.z, 6.0F);
    event_set_shadow(task, 2.5F);
    CHECK_FLOAT(actor_event.shadow, 2.5F);
    event_set_radius(task, 7.5F);
    CHECK_FLOAT(actor_shape.radius, 7.5F);
    fun_8c04d0c6(task, 0x12);
    CHECK_INT(actor_event.unk_01, 0x12);
}

TEST(a_players_place_goes_to_its_history)
{
    struct task *task;

    setup();
    task = actor();
    actor_collision.kind = COLLISION_PLAYER;
    PLAYER_VARS(&actor_work)->player = 1;
    event_set_pos(task, 1.0F, 2.0F, 3.0F);
    CHECK_STR(trace, "history:1:0:1,2,3:null");
    /* no collision, no history */
    trace[0] = '\0';
    actor_work.collision = NULL;
    event_set_pos(task, 1.0F, 2.0F, 3.0F);
    CHECK_STR(trace, "");
}

static void player_step(struct task *task)
{
}

TEST(a_player_is_created_only_where_there_is_none)
{
    setup();
    players[1] = NULL;
    event_create_player(1, player_step, 1.0F, 2.0F, 3.0F, 4, 0x1000, 6);
    CHECK_STR(trace, "create:step?:7:1");
    CHECK_INT(PLAYER_VARS(count_tasks[0].work)->player, 1);
    CHECK_FLOAT(count_works[0].pos.x, 1.0F);
    CHECK_FLOAT(count_works[0].pos.y, 2.0F);
    CHECK_FLOAT(count_works[0].pos.z, 3.0F);
    CHECK_INT(count_works[0].ang.x, 4);
    CHECK_INT(count_works[0].ang.y, 0x3000);
    CHECK_INT(count_works[0].ang.z, 6);
    CHECK_PTR(count_tasks[0].step, player_step);
    trace[0] = '\0';
    players[1] = &fake_players[1];
    event_create_player(1, player_step, 1.0F, 2.0F, 3.0F, 4, 5, 6);
    CHECK_STR(trace, "");
    CHECK_PTR(event_get_player(1), &fake_players[1]);
    players[1] = NULL;
}

TEST(kill_a_player)
{
    setup();
    players[0] = NULL;
    event_kill_player(0);
    CHECK_STR(trace, "");
    players[0] = &fake_players[0];
    event_kill_player(0);
    CHECK_STR(trace, "kill:p0");
    players[0] = NULL;
}

TEST(reset_a_player)
{
    static struct task held;
    static struct task_work held_work;

    setup();
    event_reset_player(0);
    CHECK_STR(trace, "");
    actor();
    fake_players[0].work = &player_works[0];
    memset(&player_works[0], 0, sizeof player_works[0]);
    player_works[0].event = &actor_event;
    players[0] = &fake_players[0];
    player_work[0] = &player_works[0];
    player_works[0].flags = PLAYER_HOLDING | SONIC_CHARGED | 0x1;
    held.work = &held_work;
    held_work.flags = CARRY_HELD | 0x2;
    record.held = &held;
    actor_event.look = EVENT_LOOK_POINT;
    event_reset_player(0);
    CHECK_STR(trace, "motions_clear paths_clear mouth_stop mode:0:24 "
                     "speed:0:0,0,0");
    CHECK_INT(actor_event.look, EVENT_LOOK_NONE);
    CHECK_INT(player_works[0].flags, 0x1);
    CHECK_INT(held_work.flags, 0x2);
    CHECK_PTR(record.held, NULL);
    /* without PLAYER_HOLDING the held task stays */
    record.held = &held;
    held_work.flags = CARRY_HELD;
    event_reset_player(0);
    CHECK_PTR(record.held, &held);
    CHECK_INT(held_work.flags, CARRY_HELD);
    /* the charge is cleared only for the task of slot 0 */
    players[1] = &fake_players[1];
    fake_players[1].work = &player_works[1];
    memset(&player_works[1], 0, sizeof player_works[1]);
    player_works[1].event = &actor_event;
    player_work[1] = &player_works[1];
    PLAYER_VARS(&player_works[1])->player = 1;
    player_works[1].flags = SONIC_CHARGED | 0x1;
    event_reset_player(1);
    CHECK_INT(player_works[1].flags, SONIC_CHARGED | 0x1);
    PLAYER_VARS(&player_works[1])->player = 0;
    event_reset_player(1);
    CHECK_INT(player_works[1].flags, 0x1);
    players[0] = players[1] = NULL;
    player_work[0] = player_work[1] = NULL;
}

TEST(motions_and_paths_pass_through)
{
    static NJS_ACTION action;
    static NJS_OBJECT object;
    static NJS_MOTION motion;
    struct task *task;

    setup();
    event_play_action(NULL, &action, &tex_a, 1.0F, 1, 1);
    event_play_motion(NULL, &object, &motion, &tex_a, 1.0F, 1, 1);
    event_clear_motions(NULL);
    event_play_path(NULL, NULL, 1.0F, 1);
    event_clear_paths(NULL);
    event_wait_motions(NULL);
    event_wait_paths(NULL);
    event_talk_start(NULL, "x");
    event_talk_stop(NULL);
    CHECK_STR(trace, "");
    task = actor();
    event_play_action(task, &action, &tex_a, 0.5F, 2, 3);
    event_play_motion(task, &object, &motion, &tex_a, 1.5F, 4, 5);
    event_clear_motions(task);
    event_play_path(task, NULL, 2.5F, 6);
    event_clear_paths(task);
    event_talk_start(task, "hello");
    event_talk_stop(task);
    CHECK_STR(trace, "add_action:0.5:2:3 add_motion:1.5:4:5 motions_clear "
                     "add_path:2.5:6 paths_clear mouth:hello mouth_stop");
}

static int left_before_done;

static void finish_after(void)
{
    if (--left_before_done == 0) {
        actor_event.motions = NULL;
        actor_event.paths = NULL;
        actor_event.action = EVENT_ACTION_NONE;
        event_camera.follow = EVENT_CAMERA_FOLLOW_NONE;
    }
}

TEST(waits_for_motions_paths_and_actions)
{
    struct task *task;

    setup();
    playing();
    task = actor();
    actor_event.motions = (struct event_motion *)1;
    left_before_done = 3;
    on_yield = finish_after;
    event_wait_motions(task);
    CHECK_INT(yields, 3);
    actor_event.paths = (struct event_path_entry *)1;
    left_before_done = 2;
    event_wait_paths(task);
    CHECK_INT(yields, 5);
    actor_event.action = EVENT_ACTION_DONE;
    left_before_done = 3;
    event_run_wait(task);
    CHECK_INT(yields, 8);
    event_run_wait(NULL);
    event_wait_motions(task);
    event_wait_paths(task);
    event_run_wait(task);
    CHECK_INT(yields, 8);
}

TEST(a_skip_waits_one_step_for_motions_and_paths)
{
    struct task *task;

    setup();
    playing();
    task = actor();
    actor_event.motions = (struct event_motion *)1;
    actor_event.paths = (struct event_path_entry *)1;
    event_skipping = TRUE;
    event_wait_motions(task);
    event_wait_paths(task);
    CHECK_INT(yields, 2);
    CHECK_STR(trace, "skip_wait:1 draw skip_wait:1 draw");
    event_skipping = FALSE;
}

TEST(looks)
{
    struct task *task;

    setup();
    event_look_clear(NULL);
    event_look_at_task(NULL, NULL, 0, 0, 0);
    event_look_at(NULL, 0, 0, 0);
    event_look_angles(NULL, 0, 0, 0);
    task = actor();
    event_look_at_task(task, &fake_players[0], 1.0F, 2.0F, 3.0F);
    CHECK_INT(actor_event.look, EVENT_LOOK_TASK);
    CHECK_PTR(actor_event.look_task, &fake_players[0]);
    CHECK_FLOAT(actor_event.look_pos.x, 1.0F);
    CHECK_FLOAT(actor_event.look_pos.y, 2.0F);
    CHECK_FLOAT(actor_event.look_pos.z, 3.0F);
    event_look_at(task, 4.0F, 5.0F, 6.0F);
    CHECK_INT(actor_event.look, EVENT_LOOK_POINT);
    CHECK_FLOAT(actor_event.look_pos.x, 4.0F);
    CHECK_FLOAT(actor_event.look_pos.y, 5.0F);
    CHECK_FLOAT(actor_event.look_pos.z, 6.0F);
    event_look_angles(task, 7, 8, 9);
    CHECK_INT(actor_event.look, EVENT_LOOK_ANGLES);
    CHECK_INT(actor_event.look_ang.x, 7);
    CHECK_INT(actor_event.look_ang.y, 8);
    CHECK_INT(actor_event.look_ang.z, 9);
    event_look_clear(task);
    CHECK_INT(actor_event.look, EVENT_LOOK_NONE);
}

TEST(runs_and_turns)
{
    struct task *task;

    setup();
    event_run_clear(NULL);
    event_run_to(NULL, 0, 0, 0);
    event_run_to_speed(NULL, 0, 0, 0, 0, 0);
    event_turn_by(NULL, 0, 0, 0);
    event_turn_to(NULL, 0);
    task = actor();
    actor_event.speed = 9.0F;
    actor_event.accel = 9.0F;
    event_run_to(task, 1.0F, 2.0F, 3.0F);
    CHECK_INT(actor_event.action, EVENT_ACTION_RUN);
    CHECK_FLOAT(actor_event.move.pos.x, 1.0F);
    CHECK_FLOAT(actor_event.move.pos.y, 2.0F);
    CHECK_FLOAT(actor_event.move.pos.z, 3.0F);
    CHECK_FLOAT(actor_event.speed, 0.0F);
    CHECK_FLOAT(actor_event.accel, 0.0F);
    actor_event.action = EVENT_ACTION_NONE;
    event_run_to_speed(task, 4.0F, 5.0F, 6.0F, 7.0F, 8.0F);
    CHECK_INT(actor_event.action, EVENT_ACTION_RUN);
    CHECK_FLOAT(actor_event.move.pos.x, 4.0F);
    CHECK_FLOAT(actor_event.move.pos.y, 5.0F);
    CHECK_FLOAT(actor_event.move.pos.z, 6.0F);
    CHECK_FLOAT(actor_event.speed, 7.0F);
    CHECK_FLOAT(actor_event.accel, 8.0F);
    event_turn_by(task, 1, 2, 3);
    CHECK_INT(actor_event.action, EVENT_ACTION_TURN_BY);
    CHECK_INT(actor_event.move.ang.x, 1);
    CHECK_INT(actor_event.move.ang.y, 2);
    CHECK_INT(actor_event.move.ang.z, 3);
    event_turn_to(task, 0x4000);
    CHECK_INT(actor_event.action, EVENT_ACTION_TURN_TO);
    CHECK_INT(actor_event.move.ang.y, 0x4000);
    CHECK_INT(actor_event.move.ang.x, 1);
    event_run_clear(task);
    CHECK_INT(actor_event.action, EVENT_ACTION_NONE);
    CHECK_FLOAT(actor_event.speed, 0.0F);
    CHECK_FLOAT(actor_event.accel, 0.0F);
}

/* ---- pads ----------------------------------------------------------------- */

static const struct event_pad_key keys[] = {
    {PDD_DGT_TA, 64, 255},
    {0, -64, 0},
    {PDD_DGT_TB | PDD_DGT_KU, 0, 51},
};
static const struct event_pad_recording recording = {keys, 3};

TEST(a_pad_recording_starts_on_a_thread_of_its_own)
{
    struct pad_thread *data;

    setup();
    playing();
    pad_records[0].old = PDD_DGT_ST | PDD_DGT_TX;
    pad_records[2].id = 99;
    pad_sticks[2].ang = 5;
    pad_sticks[2].stroke = 5.0F;
    event_play_pad(2, &recording);
    CHECK_STR(trace, "draw child:current:0 draw");
    CHECK_INT(yields, 2);
    CHECK_PTR(created_entry, (void *)event_pad_thread);
    data = thread_get_data((struct thread *)thread_slots[1]);
    CHECK_INT(data->port, 2);
    CHECK_PTR(data->recording, &recording);
    /* the port reads no buttons but start until the thread runs */
    CHECK_INT(pad_records[2].on, PDD_DGT_ST);
    CHECK_INT(pad_records[2].off, ~(Uint32)PDD_DGT_ST);
    CHECK_INT(pad_records[2].press, 0);
    CHECK_INT(pad_records[2].release, PDD_DGT_TX);
    CHECK_INT(pad_sticks[2].ang, 0);
    CHECK_FLOAT(pad_sticks[2].stroke, 0.0F);
#ifdef SA_US
    CHECK_INT(pad_records[2].id, 99);
#else
    CHECK_INT(pad_records[2].id, PDD_DEV_CONTROLLER);
#endif
    /* without a thread, the port is still cleared */
    create_fails = TRUE;
    pad_records[3].on = PDD_DGT_TA;
    event_play_pad(3, &recording);
    CHECK_INT(pad_records[3].on, PDD_DGT_ST);
    create_fails = FALSE;
}

static int key_checks;

static void check_key(void)
{
    if (key_checks == 0) {
        CHECK_INT(pad_records[1].on, PDD_DGT_TA | PDD_DGT_ST);
        CHECK_INT(pad_records[1].off, ~(Uint32)(PDD_DGT_TA | PDD_DGT_ST));
        CHECK_INT(pad_records[1].press, PDD_DGT_TA);
        CHECK_INT(pad_records[1].release, 0);
        CHECK_INT(pad_sticks[1].ang, 64 << 8);
        CHECK_FLOAT(pad_sticks[1].stroke, 1.0F);
    } else if (key_checks == 1) {
        CHECK_INT(pad_records[1].on, PDD_DGT_ST);
        CHECK_INT(pad_sticks[1].ang, -64 << 8);
        CHECK_FLOAT(pad_sticks[1].stroke, 0.0F);
    } else {
        CHECK_INT(pad_records[1].on, PDD_DGT_TB | PDD_DGT_KU | PDD_DGT_ST);
        CHECK_NEAR(pad_sticks[1].stroke, 0.2F, 1e-6F);
    }
    key_checks++;
}

TEST(the_pad_thread_plays_a_key_a_step)
{
    struct pad_thread *data;

    setup();
    current_thread = (struct thread *)thread_slots[3];
    data = thread_get_data(NULL);
    data->port = 1;
    data->recording = &recording;
    pad_records[0].old = PDD_DGT_ST;
    on_yield = check_key;
    key_checks = 0;
    event_pad_thread();
    CHECK_INT(key_checks, 3);
    CHECK_INT(yields, 3);
    /* a skip drops it */
    key_checks = 0;
    yields = 0;
    event_skipping = TRUE;
    event_pad_thread();
    CHECK_INT(yields, 0);
    event_skipping = FALSE;
}

static void release_start(void)
{
    if (--left_before_done == 0) {
        pad_records[2].on = 0;
    } else if (left_before_done == 1) {
        pad_records[2].old = 0;
    }
}

TEST(wait_until_start_is_let_go)
{
    setup();
    playing();
    pad_records[2].on = 0;
    pad_records[2].old = 0;
    event_wait_start_released(2);
    CHECK_INT(yields, 0);
    pad_records[2].on = PDD_DGT_ST | PDD_DGT_TA;
    pad_records[2].old = PDD_DGT_ST;
    left_before_done = 3;
    on_yield = release_start;
    event_wait_start_released(2);
    CHECK_INT(yields, 3);
    /* other buttons don't hold it */
    pad_records[2].on = PDD_DGT_TA;
    event_wait_start_released(2);
    CHECK_INT(yields, 3);
}

/* ---- eases ---------------------------------------------------------------- */

TEST(an_even_ease)
{
    CHECK_INT(event_ease_int(EVENT_EASE_LINEAR, 4, 0, 10, 50), 10);
    CHECK_INT(event_ease_int(EVENT_EASE_LINEAR, 4, 1, 10, 50), 20);
    CHECK_INT(event_ease_int(EVENT_EASE_LINEAR, 4, 4, 10, 50), 50);
    CHECK_INT(event_ease_int(EVENT_EASE_LINEAR, 3, 1, 0, 10), 3);
    CHECK_INT(event_ease_int(EVENT_EASE_LINEAR, 3, 1, 10, 0), 7);
    CHECK_FLOAT(event_ease_float(EVENT_EASE_LINEAR, 4, 1, 10.0F, 50.0F),
                20.0F);
    CHECK_FLOAT(event_ease_float(EVENT_EASE_LINEAR, 4, 3, 50.0F, 10.0F),
                20.0F);
    CHECK_INT(event_ease_ang(EVENT_EASE_LINEAR, 4, 1, 0, 0x4000), 0x1000);
    CHECK_INT(event_ease_ang(EVENT_EASE_LINEAR, 4, 4, 0, 0x4000), 0x4000);
    CHECK_INT(event_ease_ang(EVENT_EASE_LINEAR, 3, 1, 0x100, 0), 0xab);
}

TEST(a_smooth_ease)
{
    CHECK_INT(event_ease_int(EVENT_EASE_SMOOTH, 4, 0, 10, 50), 10);
    CHECK_INT(event_ease_int(EVENT_EASE_SMOOTH, 4, 2, 10, 50), 30);
    CHECK_INT(event_ease_int(EVENT_EASE_SMOOTH, 4, 4, 10, 50), 50);
    /* slow at the start: cos of an eighth turn */
    CHECK_INT(event_ease_int(EVENT_EASE_SMOOTH, 4, 1, 0, 1000), 146);
    CHECK_INT(event_ease_int(EVENT_EASE_SMOOTH, 4, 3, 0, 1000), 854);
    CHECK_NEAR(event_ease_float(EVENT_EASE_SMOOTH, 4, 1, 0.0F, 1000.0F),
               146.4466F, 0.01F);
    CHECK_NEAR(event_ease_float(EVENT_EASE_SMOOTH, 4, 4, 0.0F, 1000.0F),
               1000.0F, 0.01F);
    CHECK_NEAR(event_ease_float(EVENT_EASE_SMOOTH, 4, 1, 1000.0F, 0.0F),
               853.5534F, 0.01F);
    CHECK_INT(event_ease_ang(EVENT_EASE_SMOOTH, 4, 2, 0, 0x4000), 0x2000);
    CHECK_INT(event_ease_ang(EVENT_EASE_SMOOTH, 4, 1, 0, 1000), 146);
    /* the + 0.5 rounds a fall toward its start: 1000 - 145.9 is 855, not
     * the 854 a rise of 146.4 reaches from the other end */
    CHECK_INT(event_ease_ang(EVENT_EASE_SMOOTH, 4, 1, 1000, 0), 855);
    CHECK_INT(event_ease_int(EVENT_EASE_SMOOTH, 4, 1, 1000, 0), 855);
    /* so a fall's last step lands one short of its end */
    CHECK_INT(event_ease_int(EVENT_EASE_SMOOTH, 4, 4, 1001, 0), 1);
    CHECK_INT(event_ease_ang(EVENT_EASE_SMOOTH, 4, 4, 1001, 0), 1);
    CHECK_INT(event_ease_int(EVENT_EASE_SMOOTH, 4, 4, 0, 1001), 1001);
}

TEST(an_angle_eases_the_short_way)
{
    CHECK_INT(event_ease_ang(EVENT_EASE_LINEAR, 2, 1, 0xf000, 0x11000),
              0x10000);
    CHECK_INT(event_ease_ang(EVENT_EASE_LINEAR, 2, 1, 0x7000, -0x7000),
              0x8000);
    CHECK_INT(event_ease_ang(EVENT_EASE_SMOOTH, 2, 1, 0x7000, -0x7000),
              0x8000);
    /* an int eases the long way */
    CHECK_INT(event_ease_int(EVENT_EASE_LINEAR, 2, 1, 0x7000, -0x7000), 0);
    CHECK_INT(event_ease_int(EVENT_EASE_SMOOTH, 2, 1, 0x7000, -0x7000), 1);
}

TEST(an_unknown_ease_is_even)
{
    CHECK_INT(event_ease_int((enum event_ease)7, 4, 2, 10, 50), 30);
    CHECK_FLOAT(event_ease_float((enum event_ease)7, 4, 2, 10.0F, 50.0F),
                30.0F);
    CHECK_INT(event_ease_ang((enum event_ease)7, 4, 2, 0, 0x4000), 0x2000);
    CHECK_INT(event_ease_ang((enum event_ease)7, 2, 1, 0x7000, -0x7000),
              0x8000);
}

/* ---- the event camera ----------------------------------------------------- */

TEST(the_camera_is_taken_from_where_it_is)
{
    setup();
    playing();
    camera.pos.x = 1.0F;
    camera.pos.y = 2.0F;
    camera.pos.z = 3.0F;
    camera.ang.x = 0x11;
    camera.ang.y = 0x1234;
    camera.ang.z = 0x22;
    memset(&event_camera, 0x7f, sizeof event_camera);
    event_camera_hold = 1;
    event_camera_take();
    CHECK_STR(trace, "override:event:0:0");
    CHECK_PTR(event_camera.owner, &loaded_event);
    CHECK_FLOAT(event_camera.pos.x, 1.0F);
    CHECK_FLOAT(event_camera.pos.y, 2.0F);
    CHECK_FLOAT(event_camera.pos.z, 3.0F);
    CHECK_FLOAT(event_camera.pos_from.y, 2.0F);
    CHECK_FLOAT(event_camera.pos_to.z, 3.0F);
    CHECK_INT(event_camera.ang.x, 0x11);
    CHECK_INT(event_camera.ang.y, 0x1234);
    CHECK_INT(event_camera.ang.z, 0x22);
    CHECK_INT(event_camera.ang_from.y, 0x1234);
    CHECK_INT(event_camera.ang_to.y, 0x1234);
    CHECK_INT(event_camera.look, EVENT_CAMERA_LOOK_NONE);
    CHECK_INT(event_camera.fov, FOV);
    CHECK_INT(event_camera.follow, 0);
    CHECK_INT(event_camera.pos_steps, 0);
    CHECK_INT(event_camera.fov_steps, 0);
    CHECK_INT(event_camera.unk_8c[11], 0);
    CHECK_PTR(event_camera.path, NULL);
    CHECK_INT(event_camera_hold, 0);
}

TEST(the_camera_is_given_back_by_its_owner)
{
    static struct event other;

    setup();
    playing();
    event_camera.owner = &other;
    event_camera_release();
    CHECK_STR(trace, "");
    CHECK_PTR(event_camera.owner, &other);
    event_camera.owner = &loaded_event;
    event_camera_release();
    CHECK_STR(trace, "camera_restore");
    CHECK_PTR(event_camera.owner, NULL);
}

static void camera_at_origin(void)
{
    setup();
    playing();
    memset(&camera, 0, sizeof camera);
    event_camera_take();
    trace[0] = '\0';
}

TEST(the_camera_moves_to_a_place)
{
    camera_at_origin();
    event_camera_set_pos(EVENT_EASE_LINEAR, 4, 40.0F, 0.0F, -8.0F);
    CHECK_INT(event_camera.pos_steps, 4);
    CHECK_INT(event_camera.pos_step, 0);
    CHECK_FLOAT(event_camera.pos.x, 0.0F);
    event_camera_step();
    CHECK_FLOAT(event_camera.pos.x, 10.0F);
    CHECK_FLOAT(event_camera.pos.z, -2.0F);
    CHECK_FLOAT(camera.pos.x, 10.0F);
    CHECK_FLOAT(camera.pos.z, -2.0F);
    event_camera_step();
    event_camera_step();
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 40.0F);
    CHECK_INT(event_camera.pos_step, 4);
    /* past the end it stays on pos_to, which it follows */
    event_camera.pos_to.x = 50.0F;
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 50.0F);
    CHECK_INT(event_camera.pos_step, 4);
    /* 0 steps arrives at once */
    event_camera_set_pos(EVENT_EASE_SMOOTH, 0, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(event_camera.pos.x, 1.0F);
    CHECK_FLOAT(event_camera.pos.y, 2.0F);
    CHECK_FLOAT(event_camera.pos.z, 3.0F);
    CHECK_FLOAT(event_camera.pos_from.x, 50.0F);
    CHECK_INT(event_camera.pos_ease, EVENT_EASE_SMOOTH);
    CHECK_STR(trace, "");
}

TEST(a_smooth_move_of_the_camera)
{
    camera_at_origin();
    event_camera_set_pos(EVENT_EASE_SMOOTH, 4, 1000.0F, 0.0F, 0.0F);
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 146.4466F, 0.01F);
}

TEST(a_held_camera_stays)
{
    camera_at_origin();
    event_camera_set_pos(EVENT_EASE_LINEAR, 4, 40.0F, 0.0F, 0.0F);
    event_camera_set_fov(EVENT_EASE_LINEAR, 2, 0x100);
    event_camera_hold = 1;
    camera.pos.x = 99.0F;
    camera.ang.y = 99;
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 0.0F);
    CHECK_INT(camera.ang.y, 0);
    CHECK_INT(event_camera.pos_step, 0);
    CHECK_INT(event_camera.fov_step, 0);
    CHECK_STR(trace, "");
    event_camera_hold = 0;
}

TEST(the_camera_moves_relative_to_a_task)
{
    struct task *task;

    camera_at_origin();
    task = actor();
    actor_work.pos.x = 100.0F;
    actor_work.pos.y = 10.0F;
    actor_work.ang.y = 0;
    event_camera_set_pos_offset(EVENT_EASE_LINEAR, 0, task, 1.0F, 2.0F, 3.0F);
    CHECK_FLOAT(event_camera.pos.x, 101.0F);
    CHECK_FLOAT(event_camera.pos.y, 12.0F);
    CHECK_FLOAT(event_camera.pos.z, 3.0F);
    /* local: turned by 90 - the task's heading, so a heading of 90 is
     * straight */
    actor_work.ang.y = 0x4000;
    event_camera_set_pos_local(EVENT_EASE_LINEAR, 0, task, 5.0F, 0.0F, 0.0F);
    CHECK_NEAR(event_camera.pos.x, 105.0F, 1e-4F);
    CHECK_NEAR(event_camera.pos.z, 0.0F, 1e-4F);
    event_camera_set_pos_heading(EVENT_EASE_LINEAR, 0, task, 5.0F, 7.0F,
                                 0.0F);
    CHECK_NEAR(event_camera.pos.x, 105.0F, 1e-4F);
    CHECK_NEAR(event_camera.pos.y, 17.0F, 1e-4F);
    /* a heading of 0 turns the offset a quarter */
    actor_work.ang.y = 0;
    event_camera_set_pos_heading(EVENT_EASE_LINEAR, 0, task, 5.0F, 0.0F,
                                 0.0F);
    CHECK_NEAR(event_camera.pos.x, 100.0F, 1e-4F);
    CHECK_NEAR(fabsf(event_camera.pos.z), 5.0F, 1e-4F);
    event_camera_set_pos_local(EVENT_EASE_LINEAR, 0, task, 5.0F, 0.0F, 0.0F);
    CHECK_NEAR(event_camera.pos.x, 100.0F, 1e-4F);
    CHECK_NEAR(fabsf(event_camera.pos.z), 5.0F, 1e-4F);
    /* local takes the roll and pitch too; heading doesn't */
    actor_work.ang.y = 0x4000;
    actor_work.ang.z = 0x4000;
    event_camera_set_pos_local(EVENT_EASE_LINEAR, 0, task, 5.0F, 0.0F, 0.0F);
    CHECK_NEAR(event_camera.pos.x, 100.0F, 1e-4F);
    CHECK_NEAR(fabsf(event_camera.pos.y - 10.0F), 5.0F, 1e-4F);
    event_camera_set_pos_heading(EVENT_EASE_LINEAR, 0, task, 5.0F, 0.0F,
                                 0.0F);
    CHECK_NEAR(event_camera.pos.x, 105.0F, 1e-4F);
    CHECK_NEAR(event_camera.pos.y, 10.0F, 1e-4F);
    actor_work.ang.z = 0;
    actor_work.ang.x = 0x4000;
    event_camera_set_pos_local(EVENT_EASE_LINEAR, 0, task, 0.0F, 0.0F, 5.0F);
    CHECK_NEAR(event_camera.pos.z, 0.0F, 1e-4F);
    CHECK_NEAR(fabsf(event_camera.pos.y - 10.0F), 5.0F, 1e-4F);
    event_camera_set_pos_heading(EVENT_EASE_LINEAR, 0, task, 0.0F, 0.0F,
                                 5.0F);
    CHECK_NEAR(event_camera.pos.z, 5.0F, 1e-4F);
    CHECK_NEAR(event_camera.pos.y, 10.0F, 1e-4F);
    /* a move over steps starts where the camera is */
    event_camera_set_pos_offset(EVENT_EASE_LINEAR, 2, task, 0.0F, 0.0F, 0.0F);
    CHECK_NEAR(event_camera.pos.z, 5.0F, 1e-4F);
    CHECK_INT(event_camera.pos_steps, 2);
}

TEST(the_camera_turns)
{
    camera_at_origin();
    event_camera_set_ang(EVENT_EASE_LINEAR, 2, 0x1000, 0x2000, 0x400);
    CHECK_INT(event_camera.ang_steps, 2);
    event_camera_step();
    CHECK_INT(camera.ang.x, 0x800);
    CHECK_INT(camera.ang.y, 0x1000);
    CHECK_INT(camera.ang.z, 0x200);
    event_camera_step();
    event_camera_step();
    CHECK_INT(camera.ang.x, 0x1000);
    CHECK_INT(camera.ang.y, 0x2000);
    CHECK_INT(camera.ang.z, 0x400);
    CHECK_INT(event_camera.ang_step, 2);
    event_camera_set_ang(EVENT_EASE_SMOOTH, 0, 1, 2, 3);
    CHECK_INT(event_camera.ang.x, 1);
    CHECK_INT(event_camera.ang.y, 2);
    CHECK_INT(event_camera.ang.z, 3);
    CHECK_INT(event_camera.ang_from.y, 0x2000);
    CHECK_INT(event_camera.ang_ease, EVENT_EASE_SMOOTH);
    /* past the end it follows ang_to */
    event_camera.ang_to.y = 7;
    event_camera_step();
    CHECK_INT(camera.ang.y, 7);
}

TEST(the_camera_looks_at_a_point)
{
    camera_at_origin();
    event_camera_look_at(EVENT_EASE_LINEAR, 0, 0.0F, 0.0F, -100.0F, 0x300);
    CHECK_INT(event_camera.look, EVENT_CAMERA_LOOK_POINT);
    CHECK_FLOAT(event_camera.look_pos.z, -100.0F);
    CHECK_INT(event_camera.ang.y, 0);
    CHECK_INT(event_camera.ang.x, 0);
    CHECK_INT(event_camera.ang.z, 0x300);
    event_camera_look_at(EVENT_EASE_LINEAR, 0, -100.0F, 0.0F, 0.0F, 0);
    CHECK(abs(event_camera.ang.y - 0x4000) <= 1);
    event_camera_look_at(EVENT_EASE_LINEAR, 0, 100.0F, 0.0F, 0.0F, 0);
    CHECK(abs(event_camera.ang.y + 0x4000) <= 1);
    event_camera_look_at(EVENT_EASE_LINEAR, 0, 0.0F, 100.0F, -100.0F, 0);
    CHECK(abs(event_camera.ang.x - 0x2000) <= 1);
    event_camera_look_at(EVENT_EASE_LINEAR, 0, 0.0F, -100.0F, -100.0F, 0);
    CHECK(abs(event_camera.ang.x + 0x2000) <= 1);
    /* over steps it turns there */
    event_camera_look_at(EVENT_EASE_LINEAR, 2, 0.0F, 0.0F, -100.0F, 0x400);
    CHECK(abs(event_camera.ang.x + 0x2000) <= 1);
    event_camera_step();
    CHECK(abs(event_camera.ang.x + 0x1000) <= 1);
    CHECK_INT(event_camera.ang.z, 0x200);
    event_camera_step();
    CHECK_INT(event_camera.ang.x, 0);
    /* it keeps aiming as the camera moves */
    event_camera.pos_to.x = 100.0F;
    event_camera.pos_to.z = -100.0F;
    event_camera_step();
    CHECK(abs(event_camera.ang.y - 0x4000) <= 1);
    event_camera_look_clear();
    CHECK_INT(event_camera.look, EVENT_CAMERA_LOOK_NONE);
    event_camera.pos_to.x = 0.0F;
    event_camera_step();
    CHECK(abs(event_camera.ang.y - 0x4000) <= 1);
}

TEST(the_camera_looks_at_a_task)
{
    struct task *task;

    camera_at_origin();
    task = actor();
    actor_work.pos.z = -100.0F;
    actor_work.ang.y = -0x4000;
    /* the offset turns with the task by its heading + 90: none here */
    event_camera_look_at_task(EVENT_EASE_LINEAR, 0, task, 0.0F, 100.0F, 0.0F,
                              0x10);
    CHECK_INT(event_camera.look, EVENT_CAMERA_LOOK_TASK);
    CHECK_PTR(event_camera.look_task, task);
    CHECK_INT(event_camera.ang.y, 0);
    CHECK(abs(event_camera.ang.x - 0x2000) <= 1);
    CHECK_INT(event_camera.ang.z, 0x10);
    event_camera_look_at_task(EVENT_EASE_LINEAR, 0, task, 100.0F, 0.0F, 0.0F,
                              0);
    CHECK(abs(event_camera.ang.y + 0x2000) <= 1);
    CHECK(abs(event_camera.ang.x) <= 1);
    /* turned a quarter, the offset along x goes along z */
    actor_work.ang.y = 0;
    event_camera_step();
    CHECK(abs(event_camera.ang.y) <= 1 || abs(abs(event_camera.ang.y) - 0x8000) <= 1);
    /* the task's roll and pitch turn the offset too */
    actor_work.ang.y = -0x4000;
    actor_work.ang.z = 0x4000;
    event_camera_step();
    CHECK(abs(abs(event_camera.ang.x) - 0x2000) <= 1);
    actor_work.ang.z = 0;
    actor_work.ang.x = 0x4000;
    event_camera_look_at_task(EVENT_EASE_LINEAR, 0, task, 0.0F, 0.0F, 100.0F,
                              0);
    CHECK(abs(abs(event_camera.ang.x) - 0x2000) <= 1);
    /* and it follows the task */
    actor_work.ang.x = 0;
    event_camera_look_at_task(EVENT_EASE_LINEAR, 0, task, 0.0F, 0.0F, 0.0F, 0);
    CHECK_INT(event_camera.ang.y, 0);
    actor_work.pos.x = -100.0F;
    actor_work.pos.z = 0.0F;
    event_camera_step();
    CHECK(abs(event_camera.ang.y - 0x4000) <= 1);
}

TEST(the_field_of_view_eases)
{
    char expected[64];

    camera_at_origin();
    event_camera_set_fov(EVENT_EASE_LINEAR, 2, FOV + 0x1000);
    CHECK_STR(trace, "");
    CHECK_INT(event_camera.fov_from, FOV);
    CHECK_INT(event_camera.fov_to, FOV + 0x1000);
    event_camera_step();
    CHECK_INT(event_camera.fov, FOV + 0x800);
    event_camera_step();
    event_camera_step();
    snprintf(expected, sizeof expected, "fov:%d fov:%d", (int)(FOV + 0x800),
             (int)(FOV + 0x1000));
    CHECK_STR(trace, expected);
    CHECK_INT(event_camera.fov_step, 2);
    /* 0 steps changes nothing: the step runs while step < steps */
    trace[0] = '\0';
    event_camera_set_fov(EVENT_EASE_SMOOTH, 0, 0x2000);
    CHECK_STR(trace, "");
    CHECK_INT(event_camera.fov, FOV + 0x1000);
    CHECK_INT(event_camera.fov_from, FOV + 0x1000);
    CHECK_INT(event_camera.fov_to, 0x2000);
    CHECK_INT(event_camera.fov_ease, EVENT_EASE_SMOOTH);
    event_camera_step();
    CHECK_STR(trace, "");
    /* 1 step arrives at the next, but a smooth fall lands one above its
     * end, and stays there */
    event_camera_set_fov(EVENT_EASE_SMOOTH, 1, 0x2000);
    event_camera_step();
    CHECK_STR(trace, "fov:8193");
    event_camera_step();
    CHECK_INT(event_camera.fov, 0x2001);
    /* an even one lands on it */
    trace[0] = '\0';
    event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x1000);
    event_camera_step();
    CHECK_STR(trace, "fov:4096");
}

TEST(the_camera_follows_a_task)
{
    struct task *task;

    camera_at_origin();
    task = actor();
    actor_work.pos.x = 10.0F;
    actor_work.ang.y = 0x100;
    event_camera_set_pos(EVENT_EASE_LINEAR, 0, 0.0F, 5.0F, 0.0F);
    event_camera_follow(task);
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW);
    CHECK_PTR(event_camera.follow_task, task);
    CHECK_FLOAT(event_camera.follow_pos.x, 10.0F);
    CHECK_INT(event_camera.follow_ang.y, 0x100);
    actor_work.pos.x = 25.0F;
    actor_work.pos.y = 1.0F;
    actor_work.pos.z = -3.0F;
    actor_work.ang.y = 0x200;
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 15.0F);
    CHECK_FLOAT(camera.pos.y, 6.0F);
    CHECK_FLOAT(camera.pos.z, -3.0F);
    CHECK_FLOAT(event_camera.follow_pos.x, 25.0F);
    CHECK_FLOAT(event_camera.follow_pos.z, -3.0F);
    CHECK_INT(event_camera.follow_ang.y, 0x200);
    /* the heading doesn't swing it */
    actor_work.ang.y = 0x4000;
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 15.0F);
    event_camera_follow_clear();
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW_NONE);
    actor_work.pos.x = 100.0F;
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 15.0F);
}

TEST(the_camera_follows_a_tasks_heading)
{
    struct task *task;

    camera_at_origin();
    task = actor();
    event_camera_set_pos(EVENT_EASE_LINEAR, 0, 10.0F, 3.0F, 0.0F);
    event_camera_follow_heading(task);
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW_HEADING);
    CHECK_PTR(event_camera.follow_task, task);
    /* the task turns a quarter: the camera swings round it */
    actor_work.ang.y = 0x4000;
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 0.0F, 1e-4F);
    CHECK_NEAR(fabsf(camera.pos.z), 10.0F, 1e-4F);
    CHECK_NEAR(camera.pos.y, 3.0F, 1e-4F);
    CHECK_INT(event_camera.follow_ang.y, 0x4000);
    /* and moves with it, unswung while it doesn't turn */
    actor_work.pos.y = 7.0F;
    actor_work.pos.x = 2.0F;
    event_camera_step();
    CHECK_NEAR(camera.pos.y, 10.0F, 1e-4F);
    CHECK_NEAR(camera.pos.x, 2.0F, 1e-4F);
    CHECK_FLOAT(event_camera.follow_pos.x, 2.0F);
    /* a roll doesn't swing it */
    actor_work.ang.z = 0x4000;
    event_camera_step();
    CHECK_NEAR(camera.pos.y, 10.0F, 1e-4F);
    /* turned back, it comes back */
    actor_work.ang.y = 0;
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 12.0F, 1e-4F);
    CHECK_NEAR(camera.pos.z, 0.0F, 1e-4F);
}

TEST(the_camera_follows_a_task_every_way)
{
    struct task *task;

    camera_at_origin();
    task = actor();
    event_camera_set_pos(EVENT_EASE_LINEAR, 0, 10.0F, 0.0F, 0.0F);
    event_camera_follow_local(task);
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW_LOCAL);
    CHECK_PTR(event_camera.follow_task, task);
    /* unturned, it stays */
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 10.0F, 1e-4F);
    CHECK_NEAR(camera.pos.y, 0.0F, 1e-4F);
    /* a roll swings it up or down */
    actor_work.ang.z = 0x4000;
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 0.0F, 1e-4F);
    CHECK_NEAR(fabsf(camera.pos.y), 10.0F, 1e-4F);
    CHECK_INT(event_camera.follow_ang.z, 0x4000);
    /* rolled back, back */
    actor_work.ang.z = 0;
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 10.0F, 1e-4F);
    CHECK_NEAR(camera.pos.y, 0.0F, 1e-4F);
    /* a turn of the heading swings it round */
    actor_work.ang.y = 0x4000;
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 0.0F, 1e-4F);
    CHECK_NEAR(fabsf(camera.pos.z), 10.0F, 1e-4F);
    actor_work.ang.y = 0;
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 10.0F, 1e-4F);
    CHECK_NEAR(camera.pos.z, 0.0F, 1e-4F);
    /* a pitch swings an offset along z */
    event_camera_set_pos(EVENT_EASE_LINEAR, 0, 0.0F, 0.0F, 10.0F);
    actor_work.ang.x = 0x4000;
    event_camera_step();
    CHECK_NEAR(camera.pos.z, 0.0F, 1e-4F);
    CHECK_NEAR(fabsf(camera.pos.y), 10.0F, 1e-4F);
    actor_work.ang.x = 0;
    event_camera_step();
    CHECK_NEAR(camera.pos.z, 10.0F, 1e-4F);
    CHECK_NEAR(camera.pos.y, 0.0F, 1e-4F);
    /* and it moves with the task */
    actor_work.pos.x = 3.0F;
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 3.0F, 1e-4F);
    CHECK_FLOAT(event_camera.follow_pos.x, 3.0F);
}

TEST(the_camera_orbits_a_task)
{
    struct task *task;

    camera_at_origin();
    task = actor();
    actor_work.pos.x = 100.0F;
    actor_work.pos.y = 50.0F;
    event_camera.pos_steps = 9;
    event_camera.pos_step = 3;
    event_camera_orbit(EVENT_EASE_LINEAR, 2, task, 5.0F, 0, 0, 0, 0, 0x8000,
                       0, 10.0F, 30.0F);
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW_ORBIT);
    CHECK_PTR(event_camera.follow_task, task);
    CHECK_INT(event_camera.pos_steps, 0);
    CHECK_INT(event_camera.pos_step, 0);
    CHECK_INT(event_camera.orbit_steps, 2);
    CHECK_INT(event_camera.orbit_step, 0);
    CHECK_FLOAT(event_camera.follow_pos.y, 5.0F);
    CHECK_FLOAT(event_camera.orbit_start_distance, 10.0F);
    CHECK_FLOAT(event_camera.orbit_end_distance, 30.0F);
    CHECK_INT(event_camera.orbit_end_ang.y, 0x8000);
    event_camera_step();
    /* halfway: a quarter round at 20 */
    CHECK_INT(event_camera.orbit_step, 1);
    CHECK_NEAR(fabsf(camera.pos.x - 100.0F), 20.0F, 1e-3F);
    CHECK_NEAR(camera.pos.y, 55.0F, 1e-3F);
    CHECK_NEAR(camera.pos.z, 0.0F, 1e-3F);
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 100.0F, 1e-3F);
    CHECK_NEAR(camera.pos.z, -30.0F, 1e-3F);
    /* done, it holds the end as the task moves */
    actor_work.pos.x = 0.0F;
    actor_work.pos.z = 4.0F;
    event_camera_step();
    CHECK_INT(event_camera.orbit_step, 2);
    CHECK_NEAR(camera.pos.x, 0.0F, 1e-3F);
    CHECK_NEAR(camera.pos.z, -26.0F, 1e-3F);
}

TEST(an_orbit_from_angles)
{
    struct task *task;

    camera_at_origin();
    task = actor();
    /* from a pitch of 90 to none, smoothly, over 2 steps; the roll and the
     * start's yaw take part */
    event_camera_orbit(EVENT_EASE_SMOOTH, 2, task, 0.0F, 0x4000, 0, 0, 0, 0,
                       0x4000, 10.0F, 10.0F);
    event_camera_step();
    CHECK_NEAR(sqrtf(camera.pos.x * camera.pos.x + camera.pos.y * camera.pos.y +
                     camera.pos.z * camera.pos.z),
               10.0F, 1e-3F);
    CHECK(fabsf(camera.pos.y) > 1.0F);
    event_camera_step();
    /* a roll leaves an offset along z alone */
    CHECK_NEAR(camera.pos.z, 10.0F, 1e-3F);
    CHECK_NEAR(camera.pos.y, 0.0F, 1e-3F);
    /* an orbit of 0 steps is at its end at once */
    event_camera_orbit(EVENT_EASE_LINEAR, 0, task, 0.0F, 0, 0, 0, 0x4000, 0,
                       0, 1.0F, 20.0F);
    event_camera_step();
    CHECK_INT(event_camera.orbit_step, 0);
    CHECK_NEAR(camera.pos.z, 0.0F, 1e-3F);
    CHECK_NEAR(fabsf(camera.pos.y), 20.0F, 1e-3F);
}

static struct event_camera_key path_keys[] = {
    {0, 0x10, 0, {0.0F, 0.0F, 0.0F}},
    {0x1000, -0x100, 0x7ff0, {10.0F, 20.0F, 30.0F}},
    {-0x1000, 0, -0x7ff0, {20.0F, 20.0F, 0.0F}},
};
static struct event_camera_path path = {{0}, 3.0F, path_keys};

TEST(the_camera_runs_along_a_path)
{
    camera_at_origin();
    event_camera.path_frame = 9.0F;
    event_camera_set_path(&path, 0.5F);
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW_PATH);
    CHECK_PTR(event_camera.path, &path);
    CHECK_FLOAT(event_camera.path_frame, 0.0F);
    CHECK_FLOAT(event_camera.path_speed, 0.5F);
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 0.0F);
    CHECK_FLOAT(event_camera.path_frame, 0.5F);
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 5.0F);
    CHECK_FLOAT(camera.pos.y, 10.0F);
    CHECK_FLOAT(camera.pos.z, 15.0F);
    CHECK_INT(camera.ang.y, 0x800);
    CHECK_INT(camera.ang.z, 0x3ff8);
    /* the +0.5 rounds a negative half toward 0: 16 - 136 + 0.5 is -119.5,
     * which becomes -119 */
    CHECK_INT(camera.ang.x, -119);
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 10.0F);
    CHECK_FLOAT(camera.pos.z, 30.0F);
    CHECK_FLOAT(event_camera.path_frame, 1.5F);
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW_PATH);
    /* the angles take the short way: 0x7ff0 to -0x7ff0 is 0x20 */
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 15.0F);
    CHECK_FLOAT(camera.pos.z, 15.0F);
    CHECK_INT(camera.ang.z, 0x8000);
    CHECK_INT(camera.ang.y, 0);
    /* at frame 2, the last key, it ends */
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW_NONE);
    CHECK_FLOAT(event_camera.path_frame, 2.0F);
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 15.0F);
    CHECK_FLOAT(event_camera.path_frame, 2.0F);
}

TEST(the_paths_last_key_holds)
{
    camera_at_origin();
    event_camera_set_path(&path, 1.0F);
    event_camera.path_frame = 2.0F;
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 20.0F);
    CHECK_FLOAT(camera.pos.y, 20.0F);
    CHECK_FLOAT(camera.pos.z, 0.0F);
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW_NONE);
}

TEST(past_the_last_key_the_path_heads_back_to_its_first)
{
    camera_at_origin();
    event_camera_set_path(&path, 0.25F);
    event_camera.path_frame = 2.5F;
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 10.0F);
    CHECK_FLOAT(camera.pos.y, 10.0F);
    CHECK_FLOAT(camera.pos.z, 0.0F);
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW_NONE);
}

TEST(a_path_just_short_of_its_end_runs_on)
{
    camera_at_origin();
    event_camera_set_path(&path, 0.25F);
    event_camera.path_frame = 1.5F;
    event_camera_step();
    CHECK_FLOAT(event_camera.path_frame, 1.75F);
    CHECK_INT(event_camera.follow, EVENT_CAMERA_FOLLOW_PATH);
}

TEST(wait_for_the_path)
{
    camera_at_origin();
    event_camera_wait_path();
    CHECK_INT(yields, 0);
    event_camera_set_path(&path, 1.0F);
    left_before_done = 3;
    on_yield = finish_after;
    event_camera_wait_path();
    CHECK_INT(yields, 3);
}

/* ---- voices --------------------------------------------------------------- */

TEST(a_voice_waits_for_the_one_playing)
{
    setup();
    playing();
    voice_reads = 0;
    voice_states[0] = ADXT_STAT_PLAYING;
    voice_states[1] = 1;
    voice_states[2] = ADXT_STAT_PLAYEND;
    event_voice_play(300);
    CHECK_STR(trace, "draw draw voice:300");
    CHECK_INT(voice_reads, 3);
    voice_reads = 0;
    voice_states[0] = ADXT_STAT_STOP;
    trace[0] = '\0';
    event_voice_play(301);
    CHECK_STR(trace, "voice:301");
    event_voice_stop();
    CHECK_STR(trace, "voice:301 stop_voice");
    trace[0] = '\0';
    voice_reads = 0;
    voice_states[0] = ADXT_STAT_PLAYEND;
    event_voice_wait();
    CHECK_STR(trace, "");
}

/* ---- sharper edges -------------------------------------------------------- */

TEST(event_0_is_read_from_its_file)
{
    setup();
    module_words();
    event_load(0);
    CHECK_STR(trace, "stream_destroy vsync prs:ev0000.prs purge pvm:ev_a "
                     "load:b entry:0 stream_reset");
    CHECK_INT(loaded_event.number, 0);
}

TEST(a_new_windows_text_is_clear_as_it_prints)
{
    setup();
    playing();
    current()->window.text_color.argb.a = 9;
    event_message_show("x");
    CHECK_INT(printed_alpha, 0);
}

TEST(a_wait_of_one_step_left)
{
    setup();
    playing();
    event_message_wait_printf(11, "%s", "x");
#ifdef SA_US
    CHECK_INT(count_of_draws(), 11);
#else
    CHECK_INT(count_of_draws(), 1);
#endif
    trace[0] = '\0';
    event_message_wait_printf(1, "%s", "y");
#ifdef SA_US
    CHECK_INT(count_of_draws(), 1);
#else
    CHECK_INT(count_of_draws(), 0);
#endif
}

#ifdef SA_US
TEST(us_a_null_format_is_shown_and_waited_on)
{
    setup();
    playing();
    event_message_wait_printf(30, NULL);
    CHECK(strncmp(trace, "init_window bm_clear print:(null) queue fade_in",
                  46) == 0);
    CHECK_INT(count_of_draws(), 20);
}

TEST(us_no_reset_while_event_0_plays)
{
    struct task *task;

    setup();
    stage_act = STAGE_STATION_SQUARE << 8 | 2;
    task = task_create(TASK_WORK, 0, event_music_reset_step);
    task->step(task);
    event_current = 0;
    trace[0] = '\0';
    run_steps(task, MUSIC_STEPS);
    CHECK_STR(trace, "destroy");
}
#endif

TEST(following_from_off_the_origin)
{
    struct task *task;

    camera_at_origin();
    task = actor();
    actor_work.pos.x = 1.0F;
    actor_work.pos.y = 2.0F;
    actor_work.pos.z = 3.0F;
    event_camera_set_pos(EVENT_EASE_LINEAR, 0, 11.0F, 7.0F, 3.0F);
    event_camera_follow(task);
    actor_work.pos.y = 4.0F;
    actor_work.pos.z = 1.0F;
    event_camera_step();
    CHECK_FLOAT(camera.pos.x, 11.0F);
    CHECK_FLOAT(camera.pos.y, 9.0F);
    CHECK_FLOAT(camera.pos.z, 1.0F);
    /* by heading: a quarter turn swings the offset (10, 5, 3) round */
    event_camera_set_pos(EVENT_EASE_LINEAR, 0, 11.0F, 9.0F, 4.0F);
    event_camera_follow_heading(task);
    actor_work.ang.y = 0x4000;
    event_camera_step();
    CHECK_NEAR(camera.pos.x, -2.0F, 1e-4F);
    CHECK_NEAR(camera.pos.y, 9.0F, 1e-4F);
    CHECK_NEAR(fabsf(camera.pos.z - 1.0F), 10.0F, 1e-4F);
    /* every way: unturned, the offset holds */
    actor_work.ang.y = 0;
    event_camera_follow_clear();
    event_camera_set_pos(EVENT_EASE_LINEAR, 0, 11.0F, 9.0F, 4.0F);
    event_camera_follow_local(task);
    actor_work.pos.x = 2.0F;
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 12.0F, 1e-4F);
    CHECK_NEAR(camera.pos.y, 9.0F, 1e-4F);
    CHECK_NEAR(camera.pos.z, 4.0F, 1e-4F);
}

TEST(an_orbit_is_placed_exactly)
{
    struct task *task;

    camera_at_origin();
    task = actor();
    actor_work.pos.x = 100.0F;
    actor_work.pos.y = 50.0F;
    event_camera_orbit(EVENT_EASE_LINEAR, 2, task, 5.0F, 0, 0, 0, 0, 0x8000,
                       0, 10.0F, 30.0F);
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 120.0F, 1e-3F);
    /* pitched a quarter, the distance points down, under the height */
    event_camera_orbit(EVENT_EASE_LINEAR, 0, task, 5.0F, 0, 0, 0, 0x4000, 0,
                       0, 1.0F, 20.0F);
    event_camera_step();
    CHECK_NEAR(camera.pos.x, 100.0F, 1e-3F);
    CHECK_NEAR(camera.pos.y, 35.0F, 1e-3F);
    CHECK_NEAR(camera.pos.z, 0.0F, 1e-3F);
}

TEST(a_look_from_a_height)
{
    struct task *task;

    camera_at_origin();
    event_camera_set_pos(EVENT_EASE_LINEAR, 0, 0.0F, 50.0F, 0.0F);
    event_camera_look_at(EVENT_EASE_LINEAR, 0, 0.0F, 150.0F, -100.0F, 0);
    CHECK(abs(event_camera.ang.x - 0x2000) <= 1);
    /* a task's height counts */
    task = actor();
    actor_work.pos.y = 150.0F;
    actor_work.pos.z = -100.0F;
    event_camera_look_at_task(EVENT_EASE_LINEAR, 0, task, 0.0F, 0.0F, 0.0F, 0);
    CHECK(abs(event_camera.ang.x - 0x2000) <= 1);
    CHECK_INT(event_camera.ang.y, 0);
}

TEST(a_local_place_adds_the_tasks_height_and_depth)
{
    struct task *task;

    camera_at_origin();
    task = actor();
    actor_work.pos.x = 1.0F;
    actor_work.pos.y = 20.0F;
    actor_work.pos.z = -30.0F;
    actor_work.ang.y = 0x4000;
    event_camera_set_pos_local(EVENT_EASE_LINEAR, 0, task, 0.0F, 2.0F, 3.0F);
    CHECK_NEAR(event_camera.pos.x, 1.0F, 1e-4F);
    CHECK_NEAR(event_camera.pos.y, 22.0F, 1e-4F);
    CHECK_NEAR(event_camera.pos.z, -27.0F, 1e-4F);
}

TEST(a_fov_change_of_one_step_waits_for_the_step)
{
    camera_at_origin();
    event_camera.fov = 0x1000;
    event_camera_set_fov(EVENT_EASE_LINEAR, 1, 0x2000);
    CHECK_INT(event_camera.fov, 0x1000);
    CHECK_STR(trace, "");
    event_camera_step();
    CHECK_INT(event_camera.fov, 0x2000);
}
