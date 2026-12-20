/* streams, src/sound/stream.c: the one task that sets up both streams with
 * their works, volumes and recoveries (the US release picks the English
 * voices' archive), the step that starts what was asked for and reads each
 * state, the close, the requests while enabled, stop, time, mute, the
 * restart and restore of the music, the interlude that goes back to the
 * music once it ends, and the resets */
#include "check.h"

#include <string.h>

#include "sound/stream.c"

/* ---- ADX ------------------------------------------------------------------- */

static ADX_TALK *talks[2];
static int creates;
static Sint32 create_channels[2];
static void *create_works[2];
static Sint32 create_sizes[2];
static Bool create_fails[2];

ADXT ADXT_Create(Sint32 maxnch, void *work, Sint32 worksize)
{
    int at = creates++;

    create_channels[at & 1] = maxnch;
    create_works[at & 1] = work;
    create_sizes[at & 1] = worksize;
    return create_fails[at & 1] ? NULL : (ADXT)&talks[at & 1];
}

#define MUSIC ((ADXT)&talks[0])
#define VOICE ((ADXT)&talks[1])

/* a log of calls: who, what and a value */
static struct {
    ADXT who;
    char what;
    Sint32 value;
    const char *name;
} calls[64];
static int call_count;

static void log_call(ADXT who, char what, Sint32 value, const char *name)
{
    calls[call_count & 63].who = who;
    calls[call_count & 63].what = what;
    calls[call_count & 63].value = value;
    calls[call_count++ & 63].name = name;
}

static int count_calls(ADXT who, char what)
{
    int count = 0;
    int i;

    for (i = 0; i < call_count; i++) {
        count += calls[i].who == who && calls[i].what == what;
    }
    return count;
}

/* the value of who's last call of what, or -12345 */
static Sint32 last_value(ADXT who, char what)
{
    int i;

    for (i = call_count - 1; i >= 0; i--) {
        if (calls[i].who == who && calls[i].what == what) {
            return calls[i].value;
        }
    }
    return -12345;
}

void ADXT_Destroy(ADXT adxt)
{
    log_call(adxt, 'd', 0, NULL);
}

void ADXT_StartAfs(ADXT adxt, Sint32 patid, Sint32 fid)
{
    CHECK_INT(patid, 0);
    log_call(adxt, 'a', fid, NULL);
}

void ADXT_StartFname(ADXT adxt, char *fname)
{
    log_call(adxt, 'f', 0, fname);
}

void ADXT_Stop(ADXT adxt)
{
    log_call(adxt, 's', 0, NULL);
}

static Sint32 stats[2];

Sint32 ADXT_GetStat(ADXT adxt)
{
    return stats[adxt == VOICE];
}

void ADXT_GetTime(ADXT adxt, Sint32 *ncount, Sint32 *tscale)
{
    *ncount = adxt == MUSIC ? 1234 : 567;
    *tscale = 44100;
}

void ADXT_SetOutVol(ADXT adxt, Sint32 vol)
{
    log_call(adxt, 'v', vol, NULL);
}

void ADXT_SetSvrFreq(ADXT adxt, Sint32 freq)
{
    log_call(adxt, 'q', freq, NULL);
}

void ADXT_SetAutoRcvr(ADXT adxt, Sint32 rmode)
{
    log_call(adxt, 'r', rmode, NULL);
}

static void (*error_func)(void *obj, char *msg);

void ADXT_EntryErrFunc(void (*func)(void *obj, char *msg), void *obj)
{
    CHECK_PTR(obj, NULL);
    error_func = func;
}

static const char *partition;
static int partitions;

Sint32 ADXF_LoadPartition(Sint32 ptid, char *fname, void *ptinfo, Sint32 nmax)
{
    CHECK_INT(ptid, 0);
    CHECK_PTR(ptinfo, voice_ptinfo);
    CHECK_INT(nmax, VOICE_FILES);
    partition = fname;
    partitions++;
    return 0;
}

/* ---- tasks ----------------------------------------------------------------- */

static struct task tasks[4];
static struct task_work works[4];
static int task_count;
static int created_level = -1;
static Uint16 created_flags;

struct task *task_create(Uint16 flags, int level,
                         void (*step)(struct task *task))
{
    struct task *task = &tasks[task_count & 3];

    created_flags = flags;
    created_level = level;
    memset(task, 0, sizeof *task);
    memset(&works[task_count & 3], 0, sizeof works[0]);
    task->work = &works[task_count++ & 3];
    task->step = step;
    return task;
}

static struct task *child_parent;

struct task *task_create_child(Uint16 flags, void (*step)(struct task *task),
                               struct task *parent)
{
    CHECK_INT(flags, TASK_WORK);
    child_parent = parent;
    return task_create(flags, -1, step);
}

static struct task *destroyed;
static struct task *killed;

void task_destroy(struct task *task)
{
    destroyed = task;
}

void task_kill(struct task *task)
{
    killed = task;
}

/* the stream task, set up */
static struct task *streams(void)
{
    struct task *task;

    stream_reset();
    task = &tasks[(task_count - 1) & 3];
    task->step(task);
    return task;
}

/* ---- the set up -------------------------------------------------------------- */

TEST(reset_creates_the_task_that_sets_up)
{
    music_request = 3;
    music_state = ADXT_STAT_PLAYING;
    music_current = 4;
    voice_request = 5;
    voice_state = ADXT_STAT_PLAYING;
    stream_reset();
    CHECK_INT(task_count, 1);
    CHECK_INT(created_level, 1);
    CHECK_INT(created_flags, 0);
    CHECK(tasks[0].step == stream_init_step);
    CHECK_INT(music_request, -1);
    CHECK_INT(music_state, ADXT_STAT_STOP);
    CHECK_INT(music_current, -1);
    CHECK_INT(voice_request, -1);
    CHECK_INT(voice_state, ADXT_STAT_STOP);
}

TEST(the_set_up_makes_both_streams)
{
    struct task *task = streams();

    CHECK_PTR(stream_task, task);
    CHECK(task->step == stream_step);
    CHECK(task->destructor == stream_close);
    CHECK_INT(stream_work_size, MUSIC_WORK_SIZE + VOICE_WORK_SIZE);
    CHECK(error_func == stream_ignore_error);
    error_func(NULL, "x");
    CHECK_INT(creates, 2);
    CHECK_INT(create_channels[0], 2);
    CHECK_PTR(create_works[0], (void *)STREAM_WORK);
    CHECK_INT(create_sizes[0], MUSIC_WORK_SIZE);
    CHECK_INT(create_channels[1], 1);
    CHECK_PTR(create_works[1], (void *)(STREAM_WORK + MUSIC_WORK_SIZE));
    CHECK_INT(create_sizes[1], VOICE_WORK_SIZE);
    CHECK_PTR(music_stream, MUSIC);
    CHECK_PTR(voice_stream, VOICE);
    CHECK_INT(last_value(MUSIC, 'r'), ADXT_RMODE_REPLAY);
    CHECK_INT(last_value(MUSIC, 'v'), -10);
    CHECK_INT(last_value(MUSIC, 'q'), 20);
    CHECK_INT(last_value(VOICE, 'r'), ADXT_RMODE_STOP);
    CHECK_INT(last_value(VOICE, 'v'), 0);
    CHECK_INT(last_value(VOICE, 'q'), 20);
    CHECK_INT(partitions, 1);
    CHECK_STR(partition, "event_adx.afs");
}

#ifdef SA_US
TEST(us_english_voices)
{
    us_voice_language_8c754c00 = 1;
    streams();
    CHECK_STR(partition, "event_adx_us.afs");
    stream_task = NULL;
    us_voice_language_8c754c00 = -1;
    streams();
    CHECK_STR(partition, "event_adx_us.afs");
}
#endif

TEST(a_failed_stream_takes_no_settings)
{
    create_fails[0] = TRUE;
    streams();
    CHECK_PTR(music_stream, NULL);
    CHECK_INT(count_calls(NULL, 'v'), 0);
    CHECK_INT(count_calls(VOICE, 'v'), 1);
    stream_task = NULL;
    create_fails[0] = FALSE;
    create_fails[1] = TRUE;
    call_count = 0;
    creates = 0;
    streams();
    CHECK_PTR(voice_stream, NULL);
    CHECK_INT(call_count, 3);
}

TEST(a_second_task_destroys_itself)
{
    struct task *first = streams();

    stream_reset();
    tasks[1].step(&tasks[1]);
    CHECK_PTR(destroyed, &tasks[1]);
    CHECK_PTR(stream_task, first);
    CHECK_INT(creates, 2);
    CHECK(tasks[1].step == stream_init_step);
}

/* ---- the step --------------------------------------------------------------- */

TEST(the_step_starts_what_was_asked_and_reads_the_states)
{
    struct task *task = streams();

    stream_request_music(MUSIC_TICAL);
    stream_request_voice(1234);
    stats[0] = ADXT_STAT_PLAYING;
    stats[1] = ADXT_STAT_PREP;
    task->step(task);
    CHECK_INT(count_calls(MUSIC, 'f'), 1);
    CHECK_STR(calls[call_count - 2].name, "TICAL.ADX");
    CHECK_INT(last_value(VOICE, 'a'), 1234);
    CHECK_INT(music_request, -1);
    CHECK_INT(voice_request, -1);
    CHECK_INT(stream_music_state(), ADXT_STAT_PLAYING);
    CHECK_INT(stream_voice_state(), ADXT_STAT_PREP);
    CHECK_INT(stub_calls("task_step_children"), 1);
    /* nothing more without a request */
    task->step(task);
    CHECK_INT(count_calls(MUSIC, 'f'), 1);
    CHECK_INT(count_calls(VOICE, 'a'), 1);
}

TEST(the_first_and_last_music_and_voice_0)
{
    struct task *task = streams();

    stream_request_music(0);
    stream_request_voice(0);
    task->step(task);
    CHECK_STR(calls[call_count - 2].name, "ADVAMY.ADX");
    CHECK_INT(last_value(VOICE, 'a'), 0);
    stream_request_music(MUSIC_COUNT - 1);
    task->step(task);
    CHECK_STR(calls[call_count - 1].name, "WNDYVLY3.ADX");
}

TEST(the_step_clears_adxs_error)
{
    struct task *task = streams();

    adxpd_internal_error = 7;
    task->step(task);
    CHECK_INT(adxpd_internal_error, 0);
}

TEST(a_skip_drops_the_requests)
{
    struct task *task = streams();

    event_skipping = TRUE;
    stream_request_music(3);
    stream_request_voice(3);
    task->step(task);
    CHECK_INT(count_calls(MUSIC, 'f'), 0);
    CHECK_INT(count_calls(VOICE, 'a'), 0);
    CHECK_INT(music_request, -1);
    CHECK_INT(voice_request, -1);
}

TEST(the_step_without_streams_keeps_the_requests)
{
    struct task *task;

    create_fails[0] = create_fails[1] = TRUE;
    task = streams();
    stream_request_music(3);
    stream_request_voice(4);
    stats[0] = stats[1] = ADXT_STAT_PLAYING;
    task->step(task);
    CHECK_INT(music_request, 3);
    CHECK_INT(voice_request, 4);
    CHECK_INT(stream_music_state(), ADXT_STAT_STOP);
    CHECK_INT(stream_voice_state(), ADXT_STAT_STOP);
    CHECK_INT(stream_music_time(), 0);
    CHECK_INT(stream_voice_time(), 0);
    stream_stop_music();
    stream_stop_voice();
    stream_mute();
    stream_unmute();
    CHECK_INT(call_count, 0);
}

/* ---- the close -------------------------------------------------------------- */

TEST(the_close_destroys_and_resets)
{
    struct task *task = streams();

    stream_request_music(5);
    stream_request_voice(6);
    task->destructor(task);
    CHECK_INT(count_calls(MUSIC, 'd'), 1);
    CHECK_INT(count_calls(VOICE, 'd'), 1);
    CHECK_PTR(music_stream, NULL);
    CHECK_PTR(voice_stream, NULL);
    CHECK_PTR(stream_task, NULL);
    CHECK_INT(music_request, -1);
    CHECK_INT(music_current, -1);
    CHECK_INT(voice_request, -1);
    /* and once more, with nothing to destroy */
    task->destructor(task);
    CHECK_INT(count_calls(MUSIC, 'd'), 1);
}

TEST(destroy_the_task)
{
    struct task *task;

    stream_destroy();
    CHECK_PTR(destroyed, NULL);
    task = streams();
    stream_destroy();
    CHECK_PTR(destroyed, task);
    CHECK_PTR(stream_task, NULL);
}

/* ---- requests ---------------------------------------------------------------- */

TEST(requests_while_disabled_do_nothing)
{
    music_enabled = FALSE;
    voice_enabled = FALSE;
    stream_request_music(3);
    stream_request_and_save_music(4);
    stream_request_interlude(5);
    stream_request_voice(6);
    CHECK_INT(music_request, -1);
    CHECK_INT(music_current, -1);
    CHECK_INT(music_saved, -1);
    CHECK_INT(voice_request, -1);
    CHECK_INT(task_count, 0);
}

TEST(stop_music_forgets_it)
{
    streams();
    stream_request_music(8);
    stream_stop_music();
    CHECK_INT(count_calls(MUSIC, 's'), 1);
    CHECK_INT(music_current, -1);
    CHECK_INT(stream_restart_music(), FALSE);
    stream_stop_voice();
    CHECK_INT(count_calls(VOICE, 's'), 1);
}

TEST(restart_and_restore)
{
    stream_request_music(8);
    music_request = -1;
    CHECK_INT(stream_restart_music(), TRUE);
    CHECK_INT(music_request, 8);
    CHECK_INT(stream_restore_music(), FALSE);
    stream_request_and_save_music(9);
    CHECK_INT(music_saved, 9);
    CHECK_INT(music_current, 9);
    stream_request_music(2);
    music_request = -1;
    CHECK_INT(stream_restore_music(), TRUE);
    CHECK_INT(music_request, 9);
    CHECK_INT(music_current, 9);
    /* a reset forgets the music, not what was saved */
    stream_reset_music();
    CHECK_INT(stream_restart_music(), FALSE);
    CHECK_INT(stream_restore_music(), TRUE);
}

TEST(times)
{
    streams();
    CHECK_INT(stream_music_time(), 1234);
    CHECK_INT(stream_voice_time(), 567);
}

TEST(mute_and_unmute)
{
    streams();
    stream_mute();
    CHECK_INT(last_value(MUSIC, 'v'), -960);
    CHECK_INT(last_value(VOICE, 'v'), -960);
    stream_unmute();
    CHECK_INT(last_value(MUSIC, 'v'), -10);
    CHECK_INT(last_value(VOICE, 'v'), 0);
}

/* ---- the interlude ------------------------------------------------------------ */

static struct task *interlude(int music, int then)
{
    struct task *task;

    streams();
    stream_request_music(then);
    stream_request_interlude(music);
    task = &tasks[task_count - 1];
    CHECK_PTR(child_parent, stream_task);
    CHECK(task->step == interlude_step);
    task->step(task);
    return task;
}

TEST(an_interlude_plays_then_goes_back)
{
    struct task *task = interlude(MUSIC_ONE_UP, MUSIC_CASINO1);

    CHECK_INT(music_request, MUSIC_ONE_UP);
    CHECK_INT(music_current, MUSIC_CASINO1);
    CHECK_INT(VARS(task->work)->interlude, MUSIC_ONE_UP);
    CHECK_INT(VARS(task->work)->music, MUSIC_CASINO1);
    CHECK_INT(task->work->mode, INTERLUDE_WAIT);
    CHECK(task->destructor == interlude_destroy);
    task->destructor(task);
    music_request = -1;
    music_state = ADXT_STAT_PLAYING;
    task->step(task);
    CHECK_PTR(killed, NULL);
    music_state = ADXT_STAT_DECEND;
    task->step(task);
    CHECK_PTR(killed, NULL);
    music_state = ADXT_STAT_PLAYEND;
    task->step(task);
    CHECK_INT(music_request, MUSIC_CASINO1);
    CHECK_PTR(killed, task);
}

TEST(an_interlude_that_stops_goes_back_too)
{
    struct task *task = interlude(MUSIC_ONE_UP, MUSIC_CASINO2);

    music_request = -1;
    music_state = ADXT_STAT_STOP;
    task->step(task);
    CHECK_INT(music_request, MUSIC_CASINO2);
    CHECK_PTR(killed, task);
}

TEST(an_interlude_ends_when_the_music_changes)
{
    static const int states[] = {ADXT_STAT_PREP, ADXT_STAT_DECINFO};
    struct task *task = interlude(MUSIC_ONE_UP, MUSIC_CASINO2);
    int i;

    for (i = 0; i < 2; i++) {
        music_state = states[i];
        task->step(task);
        CHECK_PTR(killed, NULL);
    }
    stream_request_music(MUSIC_TICAL);
    music_request = -1;
    music_state = ADXT_STAT_PLAYEND;
    task->step(task);
    CHECK_PTR(killed, task);
    CHECK_INT(music_request, -1);
}

TEST(an_interlude_without_the_task_just_plays)
{
    stream_request_music(3);
    stream_request_interlude(MUSIC_ONE_UP);
    CHECK_INT(music_request, MUSIC_ONE_UP);
    CHECK_INT(task_count, 0);
}

TEST(an_interlude_mode_past_wait_does_nothing)
{
    struct task *task = interlude(MUSIC_ONE_UP, MUSIC_CASINO2);

    task->work->mode = 7;
    music_state = ADXT_STAT_PLAYEND;
    music_request = -1;
    task->step(task);
    CHECK_PTR(killed, NULL);
    CHECK_INT(music_request, -1);
}

TEST(the_tables)
{
    int i;

    CHECK_INT(sizeof music_files / sizeof music_files[0], MUSIC_COUNT);
    for (i = 0; i < MUSIC_COUNT; i++) {
        size_t length = strlen(music_files[i]);

        CHECK(length > 4 && length <= 12);
        CHECK_STR(music_files[i] + length - 4, ".ADX");
    }
    CHECK_STR(music_files[MUSIC_TICAL], "TICAL.ADX");
    CHECK_STR(music_files[MUSIC_CHARACTR], "CHARACTR.ADX");
    CHECK_STR(stream_state_names[ADXT_STAT_STOP], "STOP   ");
    CHECK_STR(stream_state_names[ADXT_STAT_PLAYEND], "PLAYEND");
    CHECK_INT(sizeof voice_ptinfo, 0x1138);
    CHECK_INT(dat_8c612534, -1);
    CHECK_INT(dat_8c612510[3], 0);
    CHECK_INT(music_enabled, TRUE);
    CHECK_INT(voice_enabled, TRUE);
}
