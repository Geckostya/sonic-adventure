/* sound cues, src/sound/cue.c: the music that starts after a wait, one at
 * a time, counted down by steps and draws, the music's start, end, play and
 * stop, the effects near the camera or without one, kept for an owner, and
 * the falloff's volume with its clamps, its swap and its line between the
 * near and far distances */
#include "check.h"

#include <string.h>

#include "sound/cue.c"

/* ---- the fakes ------------------------------------------------------------ */

static struct task later_task;
static struct music_later later_room;
static const struct task_desc *created_desc;
static int created_level = -1;
static int creates;

struct task *task_create_desc(int level, const struct task_desc *desc,
                              void *arg)
{
    created_level = level;
    created_desc = desc;
    creates++;
    memset(&later_task, 0, sizeof later_task);
    later_task.motion = (struct task_motion *)&later_room;
    desc->init(&later_task, arg);
    return &later_task;
}

static struct task *destroyed[8];
static int destroys;

void task_destroy(struct task *task)
{
    destroyed[destroys++ & 7] = task;
    if (task == &later_task && created_desc != NULL) {
        created_desc->destructor(task);
    }
}

static int saved_music = -1;

void stream_request_and_save_music(int music)
{
    saved_music = music;
}

static struct {
    int se, id, priority, volume, updates;
    Float x, y, z;
    char kind;
} plays[8];
static int play_count;

int sound_play(int se, int id, int priority, int volume)
{
    plays[play_count].kind = 'p';
    plays[play_count].se = se;
    plays[play_count].id = id;
    plays[play_count].priority = priority;
    plays[play_count++ & 7].volume = volume;
    return 0;
}

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    plays[play_count].kind = 'a';
    plays[play_count].se = se;
    plays[play_count].id = id;
    plays[play_count].priority = priority;
    plays[play_count].volume = volume;
    plays[play_count].x = x;
    plays[play_count].y = y;
    plays[play_count++ & 7].z = z;
    return 0;
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    plays[play_count].kind = 'f';
    plays[play_count].se = se;
    plays[play_count].id = id;
    plays[play_count].priority = priority;
    plays[play_count].volume = volume;
    plays[play_count++ & 7].updates = updates;
    return 0;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int updates)
{
    plays[play_count].kind = 'F';
    plays[play_count].se = se;
    plays[play_count].id = id;
    plays[play_count].priority = priority;
    plays[play_count].volume = volume;
    plays[play_count].x = x;
    plays[play_count].y = y;
    plays[play_count].z = z;
    plays[play_count++ & 7].updates = updates;
    return 0;
}

static int volume_id;
static int volume_set = 1000;

SOUND_DONE sound_set_volume(int id, int volume)
{
    volume_id = id;
    volume_set = volume;
#ifdef SA_US
    return 0;
#endif
}

static int stopped_id;

void sound_stop_id(int id)
{
    stopped_id = id;
}

static struct task_work camera;

/* the camera at the origin, or none */
static void camera_at(Float x, Float y, Float z)
{
    camera.pos.x = x;
    camera.pos.y = y;
    camera.pos.z = z;
    camera_work = &camera;
}

static NJS_POINT3 point(Float x, Float y, Float z)
{
    NJS_POINT3 p;

    p.x = x;
    p.y = y;
    p.z = z;
    return p;
}

static struct sound_falloff falloff(int near_volume, int far_volume,
                                    Float near, Float far)
{
    struct sound_falloff f;

    f.near_volume = (Sint16)near_volume;
    f.far_volume = (Sint16)far_volume;
    f.near = near;
    f.far = far;
    return f;
}

/* ---- the music --------------------------------------------------------------- */

TEST(music_later_waits_its_steps_and_draws)
{
    struct task *task = music_start_later(MUSIC_ADVSONIC, 3);
    int i;

    CHECK_PTR(task, &later_task);
    CHECK_INT(created_level, 0);
    CHECK_PTR(created_desc, &music_later_desc);
    CHECK(music_later_desc.step == music_later_step);
    CHECK(music_later_desc.draw == music_later_step);
    CHECK_INT(music_later_desc.size, sizeof(struct music_later));
    CHECK_INT(later_room.music, MUSIC_ADVSONIC);
    CHECK_INT(later_room.wait, 3);
    CHECK_PTR(music_later_task, task);
    for (i = 0; i < 3; i++) {
        music_later_step(task);
        CHECK_INT(later_room.wait, 2 - i);
        CHECK_INT(saved_music, -1);
    }
    music_later_step(task);
    CHECK_INT(saved_music, MUSIC_ADVSONIC);
    CHECK_INT(stub_calls("stream_reset"), 1);
    CHECK_PTR(music_later_task, NULL);
    CHECK_PTR(destroyed[0], task);
    CHECK_INT(destroys, 1);
}

TEST(a_wait_of_0_or_less_starts_at_the_first_count)
{
    static const int waits[] = {0, -1, -100};
    int i;

    for (i = 0; i < 3; i++) {
        saved_music = -1;
        music_start_later(7 + i, waits[i]);
        music_later_step(&later_task);
        CHECK_INT(saved_music, 7 + i);
        CHECK_PTR(music_later_task, NULL);
    }
}

TEST(only_one_music_waits)
{
    struct task *first = music_start_later(4, 10);

    CHECK_PTR(music_start_later(5, 1), NULL);
    CHECK_INT(creates, 1);
    CHECK_INT(later_room.music, 4);
    music_later_destroy(first);
    CHECK_PTR(music_later_task, NULL);
    CHECK_PTR(music_start_later(5, 1), &later_task);
    CHECK_INT(creates, 2);
}

TEST(music_start_and_end_end_the_waiting_one)
{
    music_start(MUSIC_TICAL);
    CHECK_INT(saved_music, MUSIC_TICAL);
    CHECK_INT(stub_calls("stream_reset"), 1);
    CHECK_INT(destroys, 0);
    music_start_later(4, 10);
    music_start(9);
    CHECK_INT(destroys, 1);
    CHECK_PTR(destroyed[0], &later_task);
    CHECK_PTR(music_later_task, NULL);
    music_end();
    CHECK_INT(stub_calls("stream_destroy"), 1);
    CHECK_INT(destroys, 1);
    music_start_later(4, 10);
    music_end();
    CHECK_INT(destroys, 2);
    CHECK_PTR(music_later_task, NULL);
}

TEST(music_play_and_stop)
{
    music_play(12);
    CHECK_INT(saved_music, 12);
    CHECK_INT(stub_calls("stream_reset"), 0);
    music_stop();
    CHECK_INT(stub_calls("stream_stop_music"), 1);
}

/* ---- effects --------------------------------------------------------------- */

TEST(near_without_a_camera_plays_plain)
{
    NJS_POINT3 p = point(1.0F, 2.0F, 3.0F);

    camera_work = NULL;
    sound_play_near(33, &p, NULL);
    CHECK_INT(play_count, 1);
    CHECK_INT(plays[0].kind, 'p');
    CHECK_INT(plays[0].se, 33);
    CHECK_INT(plays[0].id, 0);
    CHECK_INT(plays[0].volume, 0);
}

TEST(near_a_camera_plays_at_it_with_the_falloff)
{
    NJS_POINT3 p = point(10.0F, 0.0F, 0.0F);
    struct sound_falloff f = falloff(50, -50, 0.0F, 20.0F);

    camera_at(0.0F, 0.0F, 0.0F);
    camera.pos.y = 0.0F;
    sound_play_near(34, &p, &f);
    CHECK_INT(plays[0].kind, 'a');
    CHECK_INT(plays[0].se, 34);
    CHECK_INT(plays[0].id, 0);
    CHECK_INT(plays[0].priority, 0);
    CHECK_INT(plays[0].volume, 0);
    CHECK_FLOAT(plays[0].x, 0.0F);
    camera_at(4.0F, 5.0F, 6.0F);
    p = point(4.0F, 5.0F, 6.0F);
    sound_play_near(35, &p, &f);
    CHECK_INT(plays[1].volume, 50);
    CHECK_FLOAT(plays[1].x, 4.0F);
    CHECK_FLOAT(plays[1].y, 5.0F);
    CHECK_FLOAT(plays[1].z, 6.0F);
}

TEST(keep_near_needs_an_owner)
{
    NJS_POINT3 p = point(0.0F, 0.0F, 0.0F);

    camera_at(0.0F, 0.0F, 0.0F);
    sound_keep_near(3, NULL, &p, NULL);
    camera_work = NULL;
    sound_keep_near(3, NULL, &p, NULL);
    CHECK_INT(play_count, 0);
    CHECK_INT(volume_set, 1000);
}

TEST(keep_near_a_camera)
{
    NJS_POINT3 p = point(0.0F, 0.0F, 300.0F);

    camera_at(0.0F, 1.0F, 0.0F);
    sound_keep_near(40, (void *)0x1234, &p, NULL);
    CHECK_INT(plays[0].kind, 'F');
    CHECK_INT(plays[0].se, 40);
    CHECK_INT(plays[0].id, 0x1234);
    CHECK_INT(plays[0].priority, 1);
    CHECK_INT(plays[0].updates, KEEP_UPDATES);
    CHECK_INT(plays[0].volume, -61);
    CHECK_FLOAT(plays[0].y, 1.0F);
    CHECK_INT(volume_set, 1000);
}

TEST(keep_near_without_a_camera_sets_a_volume_but_0)
{
    struct sound_falloff loud = falloff(90, 0, 0.0F, 10.0F);
    struct sound_falloff silent = falloff(0, -90, 0.0F, 10.0F);

    camera_work = NULL;
    sound_keep_near(41, (void *)0x55, NULL, &loud);
    CHECK_INT(plays[0].kind, 'f');
    CHECK_INT(plays[0].id, 0x55);
    CHECK_INT(plays[0].priority, 1);
    CHECK_INT(plays[0].volume, 0);
    CHECK_INT(plays[0].updates, KEEP_UPDATES);
    CHECK_INT(volume_id, 0x55);
    CHECK_INT(volume_set, 90);
    volume_set = 1000;
    sound_keep_near(41, (void *)0x56, NULL, &silent);
    CHECK_INT(volume_set, 1000);
    CHECK_INT(play_count, 2);
}

TEST(stop_near)
{
    sound_stop_near(NULL);
    CHECK_INT(stopped_id, 0);
    sound_stop_near((void *)0x77);
    CHECK_INT(stopped_id, 0x77);
}

/* ---- the falloff ------------------------------------------------------------ */

TEST(the_default_falloff)
{
    static const struct {
        Float distance;
        int volume;
    } cases[] = {{0.0F, 0},     {20.0F, 0},     {20.5F, 0},  {21.0F, 0},
                 {22.0F, 0},     {80.0F, -13},   {310.0F, -63},  {599.0F, -126},
                 {600.0F, -127}, {5000.0F, -127}};
    int i;

    camera_at(0.0F, 0.0F, 0.0F);
    for (i = 0; i < 10; i++) {
        NJS_POINT3 p = point(0.0F, cases[i].distance, 0.0F);

        CHECK_INT(sound_falloff_volume(&p, NULL), cases[i].volume);
    }
}

TEST(no_position_or_camera_gives_the_near_volume)
{
    struct sound_falloff f = falloff(77, -10, 5.0F, 10.0F);
    NJS_POINT3 p = point(1000.0F, 0.0F, 0.0F);

    camera_at(0.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(NULL, &f), 77);
    camera_work = NULL;
    CHECK_INT(sound_falloff_volume(&p, &f), 77);
    CHECK_INT(sound_falloff_volume(NULL, NULL), 0);
}

TEST(volumes_clamp_to_a_byte)
{
    static const struct {
        int near_volume, far_volume;
        int at_near, at_far;
    } cases[] = {{127, -128, 127, -128},
                 {128, -129, 127, -128},
                 {1000, -1000, 127, -128},
                 {-200, 300, -128, 127},
                 {-128, 127, -128, 127}};
    int i;

    camera_at(0.0F, 0.0F, 0.0F);
    for (i = 0; i < 5; i++) {
        struct sound_falloff f = falloff(cases[i].near_volume,
                                         cases[i].far_volume, 10.0F, 20.0F);
        NJS_POINT3 close = point(10.0F, 0.0F, 0.0F);
        NJS_POINT3 away = point(20.0F, 0.0F, 0.0F);

        CHECK_INT(sound_falloff_volume(&close, &f), cases[i].at_near);
        CHECK_INT(sound_falloff_volume(&away, &f), cases[i].at_far);
        CHECK_INT(sound_falloff_volume(NULL, &f), cases[i].at_near);
    }
}

TEST(distances_truncate_and_go_no_lower_than_0)
{
    struct sound_falloff f = falloff(100, 0, 10.9F, 20.9F);
    NJS_POINT3 p;

    camera_at(0.0F, 0.0F, 0.0F);
    /* near 10 and far 20 */
    p = point(10.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 100);
    p = point(15.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 50);
    p = point(20.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 0);
    /* negative distances count as 0 */
    f = falloff(100, 0, -5.0F, 10.0F);
    p = point(0.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 100);
    p = point(5.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 50);
    f = falloff(100, 0, -5.0F, -1.0F);
    p = point(0.001F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 0);
    CHECK_INT(sound_falloff_volume(NULL, &f), 100);
    /* a -0.5 truncates to 0 itself */
    f = falloff(100, 0, -0.5F, 10.0F);
    p = point(5.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 50);
}

TEST(near_past_far_swaps)
{
    struct sound_falloff f = falloff(100, 0, 30.0F, 10.0F);
    NJS_POINT3 p;

    camera_at(0.0F, 0.0F, 0.0F);
    p = point(10.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 100);
    p = point(20.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 50);
    p = point(30.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 0);
    p = point(25.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 25);
}

TEST(near_equal_to_far_is_a_step)
{
    struct sound_falloff f = falloff(-20, 60, 10.0F, 10.0F);
    NJS_POINT3 p;

    camera_at(0.0F, 0.0F, 0.0F);
    p = point(9.99F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), -20);
    p = point(10.0F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), -20);
    p = point(10.01F, 0.0F, 0.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 60);
}

TEST(the_line_rises_too_and_truncates_toward_0)
{
    struct sound_falloff f = falloff(-100, 100, 0.0F, 3.0F);
    NJS_POINT3 p;

    camera_at(1.0F, 1.0F, 1.0F);
    p = point(1.0F, 2.0F, 1.0F);
    /* -100 + 200 / 3 = -33.3 */
    CHECK_INT(sound_falloff_volume(&p, &f), -33);
    p = point(1.0F, 1.0F, 3.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 33);
    /* the distance over all three axes */
    p = point(2.0F, 2.0F, 2.0F);
    CHECK_INT(sound_falloff_volume(&p, &f), 15);
}
