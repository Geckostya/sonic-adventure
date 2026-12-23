/* modules/stg12/shelter.c: Hot Shelter's starts of its acts, what Big keeps
 * over a retry, and the sky's views */
#include "check.h"

#include <ninja.h>

/* two calls that write the hardware's registers */
void set_fog_color(Uint32 color);
void set_fog_table(NJS_FOG_TABLE table);
#define njSetFogColor set_fog_color
#define njSetFogTable set_fog_table
#include "stg12/shelter.c"

#include <string.h>

static struct task task;
static struct task_work work;
static int act, character, music, lights, waters, targets, switches, boxes;
static int rides, resets, events, starts, kills, views, fogs, saves;
static Bool switch_on[32], in_event;
static Float fog_near, fog_far, clip_far;

Uint16 stage_get_stage_act(void)
{
    return (Uint16)(0x0c00 | act);
}

int get_character(void)
{
    return character;
}

void light_load_act(void)
{
    lights++;
}

void stream_reset(void)
{
    resets++;
}

void stream_request_and_save_music(int number)
{
    CHECK(resets > 0);
    music = number;
}

void shelter_water_start(void)
{
    waters++;
}

void target_reset(void)
{
    targets++;
}

void switch_reset(void)
{
    memset(switch_on, 0, sizeof switch_on);
    switches++;
}

void switch_set(Uint32 id, Bool on)
{
    switch_on[id] = on;
}

Bool switch_is_on(Uint32 id)
{
    return switch_on[id];
}

void box_switch_reset(void)
{
    boxes++;
}

void cargo_ride_start(void)
{
    rides++;
}

void event_load(int number)
{
    CHECK_INT(number, 217);
    events++;
}

void event_start(void)
{
    CHECK_INT(events, starts + 1);
    starts++;
}

Bool event_in_control(void)
{
    return in_event;
}

void task_kill(struct task *killed)
{
    CHECK_PTR(killed, &task);
    kills++;
}

void draw_control_save(void)
{
    saves++;
}

void draw_control_clear(Uint32 flags)
{
    CHECK_INT(saves, 1);
    CHECK_INT((int)flags, (int)NJD_CONTROL_3D_DEPTH_QUEUE);
}

void draw_control_restore(void)
{
    saves--;
}

void camera_set_perspective(Angle ang)
{
    CHECK_INT(ang, NJM_DEG_ANG(70));
    views++;
}

void njSetDepthQueue(Float n, Float f)
{
    CHECK_FLOAT(n, -100.0F);
    CHECK_FLOAT(f, -500.0F);
}

void njSetBackColor(Uint32 col1, Uint32 col2, Uint32 col3)
{
    CHECK_INT((int)(col1 | col2 | col3), 0);
}

void njClipZ(Float n, Float f)
{
    CHECK_FLOAT(n, -3.0F);
    clip_far = f;
}

void set_fog_color(Uint32 color)
{
    CHECK(color == 0xff000000);
}

void njGenerateFogTable3(NJS_FOG_TABLE fog, Float n, Float f)
{
    CHECK_PTR(fog, shelter_fog);
    fog_near = n;
    fog_far = f;
}

void set_fog_table(NJS_FOG_TABLE table)
{
    CHECK_PTR(table, shelter_fog);
}

void njFogEnable(void)
{
    fogs++;
}

static void begin(int in_act, int who)
{
    memset(&task, 0, sizeof task);
    memset(&work, 0, sizeof work);
    memset(switch_on, 0, sizeof switch_on);
    task.work = &work;
    act = in_act;
    character = who;
    in_event = FALSE;
    shelter_dam_switch_kept = shelter_pulled_kept = FALSE;
    shelter_big_flags = 0;
    music = -1;
    lights = waters = targets = switches = boxes = rides = resets = 0;
    events = starts = kills = views = fogs = saves = 0;
    fog_near = fog_far = clip_far = 0.0F;
}

/* what each act's start resets and starts */
static void check_start(int in_act)
{
    CHECK_INT(music, in_act == 0  ? MUSIC_SHELTER1
                     : in_act < 5 ? MUSIC_SHELTER2
                                  : -1);
    CHECK_INT(resets, in_act < 5);
    CHECK_INT(waters, in_act == 0);
    CHECK_INT(targets, 1);
    CHECK_INT(switches, in_act < 5);
    CHECK_INT(boxes, in_act == 1);
    CHECK_INT(rides, in_act == 2 || in_act == 4);
}

/* ---- the acts ------------------------------------------------------------ */

TEST(each_act_starts)
{
    int i;

    for (i = 0; i < 6; i++) {
        begin(i, CHARACTER_AMY);
        shelter_step(&task);
        check_start(i);
        CHECK_INT(work.mode, SHELTER_RUN);
        CHECK_INT(lights, 0);
        shelter_step(&task); /* once */
        check_start(i);
    }
}

TEST(a_change_of_act_starts_it_with_its_lights)
{
    int i;

    for (i = 0; i < 5; i++) {
        begin(5, CHARACTER_AMY);
        shelter_step(&task);
        targets = 0;
        act = i;
        shelter_step(&task);
        check_start(i);
        CHECK_INT(lights, 1);
        shelter_step(&task);
        CHECK_INT(lights, 1);
        targets = 0;
        act = 5; /* there's nothing to start here */
        shelter_step(&task);
        CHECK_INT(lights, 1);
        CHECK_INT(targets, 0);
        act = i;
        shelter_step(&task);
        CHECK_INT(lights, 2);
    }
}

TEST(its_end_does_nothing)
{
    begin(0, CHARACTER_AMY);
    work.mode = SHELTER_END;
    shelter_step(&task);
    CHECK_INT(resets + kills + work.mode, SHELTER_END);
}

/* ---- Big ----------------------------------------------------------------- */

TEST(only_big_in_act_0_waits_for_his_event)
{
    int i;

    for (i = 0; i < 5; i++) {
        begin(i, CHARACTER_BIG);
        shelter_step(&task);
        CHECK_INT(work.mode, i ? SHELTER_RUN : SHELTER_BIG_WAIT);
    }
}

TEST(big_sees_froggy_once_the_switch_is_on)
{
    begin(0, CHARACTER_BIG);
    shelter_step(&task);
    shelter_step(&task);
    CHECK_INT(work.mode, SHELTER_BIG_WAIT);
    switch_on[20] = 2; /* only TRUE will do */
    shelter_step(&task);
    CHECK_INT(events, 0);
    switch_on[20] = TRUE;
    shelter_step(&task);
    CHECK_INT(starts, 1);
    CHECK_INT(work.mode, SHELTER_BIG_EVENT);
    in_event = TRUE;
    music = -1;
    shelter_step(&task);
    CHECK_INT(work.mode, SHELTER_BIG_EVENT);
    CHECK_INT(music, -1);
    in_event = FALSE;
    shelter_step(&task);
    CHECK_INT(work.mode, SHELTER_BIG_KEEP);
    CHECK_INT(music, MUSIC_SHELTER1);
}

TEST(bigs_progress_outlasts_a_retry)
{
    static const struct {
        Bool dam, pulled;
    } cases[] = {{FALSE, FALSE}, {TRUE, FALSE}, {TRUE, TRUE}, {FALSE, TRUE}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(0, CHARACTER_BIG);
        work.mode = SHELTER_BIG_KEEP;
        switch_on[DAM_SWITCH] = cases[i].dam;
        shelter_big_flags = cases[i].pulled ? 2 : 0; /* any flag will do */
        shelter_step(&task);
        CHECK_INT(shelter_dam_switch_kept, cases[i].dam);
        CHECK_INT(shelter_pulled_kept, cases[i].pulled);
        /* the retry */
        work.mode = SHELTER_INIT;
        shelter_big_flags = 0;
        shelter_step(&task);
        CHECK_INT(switch_on[DAM_SWITCH], cases[i].dam);
        CHECK_INT(shelter_big_flags, cases[i].pulled ? BIG_PULLED : 0);
        CHECK_INT(work.mode, SHELTER_BIG_WAIT);
        /* the dam's and the pool's own starts clear both */
        switch_on[DAM_SWITCH] = FALSE;
        shelter_big_flags = 0;
        shelter_step(&task);
        CHECK_INT(work.mode,
                  cases[i].dam ? SHELTER_BIG_KEEP : SHELTER_BIG_WAIT);
        CHECK_INT(switch_on[DAM_SWITCH], cases[i].dam);
        /* without the dam's switch, the plug isn't restored */
        CHECK_INT(shelter_big_flags,
                  cases[i].dam && cases[i].pulled ? BIG_PULLED : 0);
        CHECK_INT(events, 0);
    }
}

TEST(another_character_restores_nothing)
{
    begin(0, CHARACTER_AMY);
    shelter_dam_switch_kept = shelter_pulled_kept = TRUE;
    shelter_step(&task);
    CHECK_INT(switch_on[DAM_SWITCH], FALSE);
    CHECK_INT(shelter_big_flags, 0);
}

/* ---- the sky ------------------------------------------------------------- */

static const Float fog_from[3] = {-350.0F, -550.0F, -550.0F};
static const Float fog_to[3] = {-950.0F, -850.0F, -800.0F};

TEST(the_sky_sets_the_acts_view)
{
    int i;

    for (i = 0; i < 7; i++) {
        begin(i, CHARACTER_AMY);
        shelter_sky_step(&task);
        CHECK_INT(views, i < 6);
        CHECK_INT(fogs, i < 3);
        CHECK_FLOAT(fog_near, i < 3 ? fog_from[i] : 0.0F);
        CHECK_FLOAT(fog_far, i < 3 ? fog_to[i] : 0.0F);
        CHECK_FLOAT(clip_far, i == 0 ? -1000.0F : i < 3 ? -1200.0F : 0.0F);
        CHECK_INT(saves, 0);
        CHECK_INT(work.mode, SKY_RUN);
        shelter_sky_step(&task);
        CHECK_INT(views, i < 6);
    }
}

TEST(a_change_of_act_changes_the_view)
{
    int i;

    for (i = 0; i < 6; i++) {
        begin(6, CHARACTER_AMY);
        shelter_sky_step(&task);
        act = i;
        shelter_sky_step(&task);
        CHECK_INT(views, i < 3); /* acts 3 and on keep the last one */
        CHECK_INT(fogs, i < 3);
        CHECK_FLOAT(fog_near, i < 3 ? fog_from[i] : 0.0F);
        CHECK_FLOAT(fog_far, i < 3 ? fog_to[i] : 0.0F);
        CHECK_FLOAT(clip_far, i < 3 ? -1000.0F : 0.0F);
        shelter_sky_step(&task);
        CHECK_INT(views, i < 3);
    }
}

TEST(the_sky_ends)
{
    int i;

    for (i = SKY_END; i < SKY_END + 2; i++) {
        begin(0, CHARACTER_AMY);
        work.mode = (Sint8)i;
        shelter_sky_step(&task);
        CHECK_INT(kills, 1);
        CHECK_INT(saves, 0);
    }
}
