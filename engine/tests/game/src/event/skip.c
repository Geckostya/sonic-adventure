/* the port's event skip, src/event/skip.c: start's press and its edge from
 * a held button, the demo that blocks it, the curtain that falls, the
 * collapse once it hides the scene, the draws held off, the end as control
 * comes back with each slot's volume and the pacing, and the waits that
 * set each running player at its target, facing its way */
#include "check.h"

#include <math.h>
#include <string.h>

#include "event/skip.c"

static Bool in_control;

Bool event_in_control(void)
{
    return in_control;
}

static int curtain = -1;
static int curtains;
static Bool shown;

void port_curtain(int on)
{
    curtain = on;
    curtains++;
}

int port_curtain_shown(void)
{
    return shown;
}

static int interval = -1;

void frame_set_interval(int value)
{
    interval = value;
}

static struct task players[PLAYER_COUNT];
static struct task_work works[PLAYER_COUNT];
static struct event_work events[PLAYER_COUNT];
static struct task_motion motions[PLAYER_COUNT];
static struct collision_work collisions[PLAYER_COUNT];
static Bool there[PLAYER_COUNT];

struct task *player_get_task(Uint8 player)
{
    CHECK(player < PLAYER_COUNT);
    return there[player] ? &players[player] : NULL;
}

static struct {
    struct task *task;
    Float x, y, z;
} sets[PLAYER_COUNT * 2];
static int set_count;

void event_set_pos(struct task *task, Float x, Float y, Float z)
{
    sets[set_count].task = task;
    sets[set_count].x = x;
    sets[set_count].y = y;
    sets[set_count++].z = z;
}

static PDS_PERIPHERAL pad0;

static void frame(Uint32 on, Uint32 press)
{
    per_info[0] = &pad0;
    pad0.on = on;
    pad0.press = press;
    skip_frame();
}

/* ---- the press ------------------------------------------------------------ */

TEST(nothing_without_an_event)
{
    frame(PDD_DGT_ST, PDD_DGT_ST);
    CHECK_INT(curtains, 0);
    CHECK_INT(skip_pressed, FALSE);
    CHECK_INT(event_skipping, FALSE);
}

TEST(a_press_drops_the_curtain)
{
    in_control = TRUE;
    draw_off = TRUE;
    skip_owed = 9;
    frame(0, PDD_DGT_ST);
    CHECK_INT(skip_owed, 0);
    CHECK_INT(skip_pressed, TRUE);
    CHECK_INT(curtain, TRUE);
    CHECK_INT(draw_off, FALSE);
    CHECK_INT(event_skipping, FALSE);
}

TEST(start_held_since_the_last_frame_is_a_press_once)
{
    in_control = TRUE;
    frame(PDD_DGT_ST, 0);
    CHECK_INT(skip_pressed, TRUE);
    CHECK_INT(start_held, PDD_DGT_ST);
    /* held on, it presses nothing new */
    skip_pressed = FALSE;
    frame(PDD_DGT_ST, 0);
    CHECK_INT(skip_pressed, FALSE);
    /* let go, then held again */
    frame(0, 0);
    CHECK_INT(start_held, 0);
    frame(PDD_DGT_ST, 0);
    CHECK_INT(skip_pressed, TRUE);
}

TEST(other_buttons_press_nothing)
{
    in_control = TRUE;
    frame(PDD_DGT_TA | PDD_DGT_TB | PDD_DGT_TX | PDD_DGT_TY,
          PDD_DGT_TA | PDD_DGT_TB | PDD_DGT_KU);
    CHECK_INT(skip_pressed, FALSE);
    CHECK_INT(curtains, 0);
    CHECK_INT(start_held, 0);
}

TEST(a_demo_takes_no_press)
{
    in_control = TRUE;
    demo_playing = TRUE;
    frame(PDD_DGT_ST, PDD_DGT_ST);
    CHECK_INT(skip_pressed, FALSE);
    CHECK_INT(curtains, 0);
}

TEST(the_curtain_keeps_falling_until_it_hides_the_scene)
{
    int i;

    in_control = TRUE;
    frame(0, PDD_DGT_ST);
    for (i = 0; i < 5; i++) {
        draw_off = TRUE;
        frame(0, 0);
        CHECK_INT(curtain, TRUE);
        CHECK_INT(draw_off, FALSE);
        CHECK_INT(event_skipping, FALSE);
    }
    CHECK_INT(curtains, 6);
    /* a demo that starts after the press does not stop it */
    demo_playing = TRUE;
    frame(0, 0);
    CHECK_INT(curtains, 7);
}

/* ---- the collapse ----------------------------------------------------------- */

TEST(once_the_curtain_hides_the_scene_the_event_collapses)
{
    in_control = TRUE;
    frame(0, PDD_DGT_ST);
    shown = TRUE;
    frame(0, 0);
    CHECK_INT(event_skipping, TRUE);
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(interval, 0);
    CHECK_INT(stub_calls("stream_stop_music"), 1);
    CHECK_INT(stub_calls("stream_stop_voice"), 1);
    CHECK_INT(stub_calls("sound_unmute"), 1);
    CHECK_INT(curtains, 1);
}

TEST(a_shown_curtain_without_a_press_does_nothing)
{
    in_control = TRUE;
    shown = TRUE;
    frame(0, 0);
    CHECK_INT(event_skipping, FALSE);
    CHECK_INT(curtains, 0);
}

TEST(a_collapse_holds_the_draws_off)
{
    in_control = TRUE;
    event_skipping = TRUE;
    skip_pressed = TRUE;
    draw_off = FALSE;
    frame(PDD_DGT_ST, PDD_DGT_ST);
    CHECK_INT(draw_off, TRUE);
    CHECK_INT(curtains, 0);
    CHECK_INT(stub_calls("sound_unmute"), 0);
}

/* ---- the end ---------------------------------------------------------------- */

TEST(control_back_after_a_collapse)
{
    static const struct {
        int interval;
        int pacings;
    } cases[] = {{0, 1}, {1, 0}, {2, 0}, {-1, 0}};
    int i;

    for (i = 0; i < 4; i++) {
        in_control = FALSE;
        event_skipping = TRUE;
        skip_pressed = TRUE;
        frame_interval = cases[i].interval;
        curtains = 0;
        frame(0, 0);
        CHECK_INT(event_skipping, FALSE);
        CHECK_INT(skip_pressed, FALSE);
        CHECK_INT(curtain, FALSE);
        CHECK_INT(curtains, 1);
        CHECK_INT(stub_calls("sound_unmute"), i + 1);
    }
    CHECK_INT(stub_calls("frame_pacing_init"), 1);
}

TEST(control_back_before_the_collapse_lifts_the_curtain_only)
{
    in_control = TRUE;
    frame(0, PDD_DGT_ST);
    in_control = FALSE;
    frame(0, 0);
    CHECK_INT(curtain, FALSE);
    CHECK_INT(skip_pressed, FALSE);
    CHECK_INT(stub_calls("sound_unmute"), 0);
    CHECK_INT(stub_calls("frame_pacing_init"), 0);
    /* and no more after */
    frame(0, 0);
    CHECK_INT(curtains, 2);
}

TEST(the_whole_skip)
{
    in_control = TRUE;
    frame(PDD_DGT_ST, PDD_DGT_ST);
    frame(PDD_DGT_ST, 0);
    shown = TRUE;
    frame(PDD_DGT_ST, 0);
    frame(0, 0);
    frame(PDD_DGT_ST, PDD_DGT_ST);
    CHECK_INT(event_skipping, TRUE);
    in_control = FALSE;
    frame(0, 0);
    CHECK_INT(event_skipping, FALSE);
    CHECK_INT(curtain, FALSE);
    CHECK_INT(stub_calls("sound_unmute"), 2);
    CHECK_INT(stub_calls("frame_pacing_init"), 1);
}

/* ---- the waits -------------------------------------------------------------- */

static struct task *runner(int i, Float x, Float z, Float to_x, Float to_z)
{
    struct task *task = &players[i];

    there[i] = TRUE;
    task->work = &works[i];
    task->motion = &motions[i];
    works[i].event = &events[i];
    works[i].collision = &collisions[i];
    collisions[i].kind = COLLISION_PLAYER;
    events[i].action = EVENT_ACTION_RUN;
    works[i].pos.x = x;
    works[i].pos.y = 5.0F;
    works[i].pos.z = z;
    events[i].move.pos.x = to_x;
    events[i].move.pos.y = 9.0F;
    events[i].move.pos.z = to_z;
    return task;
}

TEST(a_wait_owes_its_steps_less_one)
{
    static const int lefts[] = {1, 2, 30, 0};
    int i;

    for (i = 0; i < 4; i++) {
        CHECK_INT(skip_wait(lefts[i]), 1);
        CHECK_INT(skip_owed, lefts[i] - 1);
    }
    CHECK_INT(set_count, 0);
}

TEST(a_runner_stands_at_its_target)
{
    struct task *task = runner(3, 0.0F, 0.0F, 10.0F, 20.0F);

    skip_wait(4);
    CHECK_INT(set_count, 1);
    CHECK_PTR(sets[0].task, task);
    CHECK_FLOAT(sets[0].x, 10.0F);
    CHECK_FLOAT(sets[0].y, 9.0F);
    CHECK_FLOAT(sets[0].z, 20.0F);
}

TEST(a_runner_faces_the_way_it_ran)
{
    static const struct {
        Float x, z;
        Angle ang;
    } ways[] = {{10.0F, 0.0F, 0},
                {0.0F, 10.0F, 0x4000},
                {-10.0F, 0.0F, 0x8000},
                {0.0F, -10.0F, 0xc000},
                {5.0F, 5.0F, 0x2000}};
    int i;

    for (i = 0; i < 5; i++) {
        struct task *task = runner(0, 1.0F, 2.0F, 1.0F + ways[i].x,
                                   2.0F + ways[i].z);

        works[0].ang.y = 0x1234;
        skip_wait(1);
        CHECK_INT(works[0].ang.y, ways[i].ang);
        CHECK_INT(task->motion->aim.y, ways[i].ang);
    }
}

TEST(only_a_player_collision_turns)
{
    runner(1, 0.0F, 0.0F, 0.0F, 10.0F);
    collisions[1].kind = COLLISION_ATTACK;
    works[1].ang.y = 0x1234;
    motions[1].aim.y = 0x777;
    skip_wait(1);
    CHECK_INT(works[1].ang.y, 0x1234);
    CHECK_INT(motions[1].aim.y, 0x777);
    CHECK_INT(set_count, 1);
    works[1].collision = NULL;
    skip_wait(1);
    CHECK_INT(works[1].ang.y, 0x1234);
    CHECK_INT(set_count, 2);
}

TEST(a_runner_within_reach_stays)
{
    static const struct {
        Float x, z;
        Bool moves;
    } reach[] = {{1.0F, 0.0F, FALSE},  {0.0F, -1.0F, FALSE},
                 {0.6F, 0.6F, FALSE},  {0.0F, 0.0F, FALSE},
                 {1.001F, 0.0F, TRUE}, {0.8F, 0.8F, TRUE}};
    int i;

    for (i = 0; i < 6; i++) {
        set_count = 0;
        runner(2, 3.0F, 3.0F, 3.0F + reach[i].x, 3.0F + reach[i].z);
        /* y does not count */
        events[2].move.pos.y = 500.0F;
        skip_wait(1);
        CHECK_INT(set_count, reach[i].moves);
    }
}

TEST(only_runners_move)
{
    static const int actions[] = {EVENT_ACTION_NONE, EVENT_ACTION_DONE,
                                  EVENT_ACTION_RUN + 1};
    int i;

    for (i = 0; i < 3; i++) {
        runner(4, 0.0F, 0.0F, 50.0F, 50.0F);
        events[4].action = (Uint8)actions[i];
        skip_wait(1);
    }
    CHECK_INT(set_count, 0);
}

TEST(every_player_slot)
{
    int i;

    for (i = 0; i < PLAYER_COUNT; i++) {
        runner(i, 0.0F, 0.0F, (Float)(i + 10), 0.0F);
    }
    there[3] = FALSE;
    skip_wait(1);
    CHECK_INT(set_count, PLAYER_COUNT - 1);
    CHECK_PTR(sets[0].task, &players[0]);
    CHECK_PTR(sets[2].task, &players[2]);
    CHECK_PTR(sets[3].task, &players[4]);
    CHECK_PTR(sets[6].task, &players[7]);
    CHECK_FLOAT(sets[6].x, 17.0F);
}
