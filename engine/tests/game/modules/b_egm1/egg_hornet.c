/* modules/b_egm1/egg_hornet.c: the Egg Hornet himself: his start, his hits
 * and their price, Tikal's hint, his rock, his hum and his end */
#include "check.h"

#include <ninja.h>
#include <string.h>

#include "b_egm1/egg_hornet.c"

#define CHILD_FLAGS TASK_WORK
#define OWN_SOUND_AT_FOR
#include "modules/b_egm1/hornet.h"

#include "system/port.h"

static Bool diving, no_record;
static int flights, wrecks, shadows, barriers, motions, follows;
static int hums, retries, destroyed, freed;
static Bool yzx;
static struct script_page *pages;
static struct task **jets_owner;
/* what he drew, in order: a for an action, t for a tree */
static char pictures[16];
static const void *picture[16];
static NJS_POINT3 picture_at[16];
static NJS_ACTION idle_action, blend_action;
static struct motion_entry entries[12];

/* ---- the fakes ---------------------------------------------------------- */

struct motion *motion_create(struct task_work *work, int size)
{
    CHECK(work != NULL);
    CHECK_INT(size, (int)sizeof hornet);
    return no_record ? NULL : &hornet.motion;
}

void motion_step(struct task_work *work, struct motion *motion)
{
    CHECK(work != NULL);
    CHECK_PTR(motion, &hornet.motion);
    motions++;
    if (motion->state == MOTION_FREE) {
        freed++;
    }
}

void task_destroy(struct task *task)
{
    CHECK(task != NULL);
    destroyed++;
}

int sound_play_at_for(int se, int id, int priority, int volume, Float x,
                      Float y, Float z, int steps)
{
    (void)id;
    CHECK_INT(se, 457);
    CHECK_INT(priority, 1);
    CHECK_INT(volume, 120);
    CHECK_FLOAT(x, boss_body.pos.x);
    CHECK_FLOAT(y, boss_body.pos.y);
    CHECK_FLOAT(z, boss_body.pos.z);
    CHECK_INT(steps, 1);
    hums++;
    return 0;
}

void stream_request_voice(int voice)
{
    say("voice %d;", voice);
}

struct task *tikal_hint_create(struct script_page *script, Sint32 voice)
{
    pages = script;
    say("hint %d;", (int)voice);
    return NULL;
}

int stage_get_retries(void)
{
    return retries;
}

void camera_start_swing(struct task_work *work, Float height, Float distance,
                        int steps)
{
    CHECK_PTR(work, CHILD(0));
    say("swing %g %g %d;", height, distance, steps);
}

void camera_override_mode(Sint16 mode, Uint8 adjust)
{
    CHECK_INT(adjust, CAMERA_ADJUST_NONE);
    say(mode == CAMERA_MODE_CHAOS_STD      ? "camera fight;"
        : mode == CAMERA_MODE_CHAOS_STINIT ? "camera start;"
                                           : "camera;");
}

void egg_hornet_camera_snap(void)
{
    say("snap;");
}

void egg_hornet_camera_follow(struct task *task)
{
    CHECK_PTR(task, &boss);
    follows++;
}

void egg_hornet_barrier_init(struct barrier *barrier)
{
    CHECK_PTR(barrier, &hornet.barrier);
    say("barrier;");
}

void egg_hornet_barrier_set_owner(struct barrier *barrier, struct task *owner)
{
    barrier->owner = owner;
}

void egg_hornet_barrier_step(struct barrier *barrier)
{
    CHECK_PTR(barrier->owner, &boss);
    barriers++;
}

void egg_hornet_barrier_draw(struct barrier *barrier)
{
    CHECK_PTR(barrier, &hornet.barrier);
}

Bool egg_hornet_diving(struct task *task)
{
    CHECK(task != NULL);
    return diving;
}

Angle egg_hornet_face_player(struct task_work *work)
{
    CHECK_PTR(work, CHILD(0));
    return -0x8000;
}

void egg_hornet_flight_reset(struct task *task, struct task_work *work)
{
    CHECK_PTR(task->work, work);
    say("flight;");
}

void egg_hornet_flight_step(struct task *task, struct task_work *work)
{
    CHECK_PTR(task, &boss);
    CHECK_PTR(work, &boss_body);
    flights++;
}

void egg_hornet_jets_create(struct task **owner)
{
    jets_owner = owner;
    CHECK_PTR(*owner, &children[0].task);
    say("jets;");
}

void egg_hornet_jets_kill(void)
{
    say("jets end;");
}

void egg_hornet_jets_set_mode(enum jets_mode mode)
{
    say("jets %d;", mode);
}

void egg_hornet_shadow(struct task *task)
{
    CHECK_PTR(task, &boss);
    shadows++;
}

void egg_hornet_shapes_init(struct task *task)
{
    CHECK_PTR(task, &children[0].task);
    say("shapes;");
}

void egg_hornet_shapes_enable(struct task_work *work, enum shape_row row)
{
    CHECK_PTR(work, &boss_body);
    say("shapes %d;", row);
}

void egg_hornet_shapes_turn_yzx(struct task_work *work, int on)
{
    CHECK_PTR(work, &boss_body);
    yzx = on;
}

void life_gauge_create(int x, int y, int units)
{
    say("gauge %d %d %d;", x, y, units);
}

void pad_enable(void)
{
    say("pads;");
}

void pad_disable(void)
{
    say("no pads;");
}

void player_down(int player)
{
    say("down %d;", player);
}

void wreck_smoke_create(NJS_POINT3 *pos)
{
    CHECK_PTR(pos, &boss_body.pos);
    say("smoke;");
}

void wreck_reset(struct task *task)
{
    CHECK_PTR(task, &boss);
    say("wreck;");
}

void wreck_step(struct task *task, struct task_work *work)
{
    CHECK_PTR(task, &boss);
    CHECK_PTR(work, &boss_body);
    wrecks++;
}

Sint32 njSetTexture(NJS_TEXLIST *list)
{
    (void)list;
    return 0;
}

static void picture_take(char kind, const void *of)
{
    size_t count = strlen(pictures);

    CHECK(count < 15);
    pictures[count] = kind;
    picture[count] = of;
    picture_at[count] = placed(0.0F, 0.0F, 0.0F);
}

void draw_action(NJS_ACTION *action, Float frame)
{
    CHECK_FLOAT(frame, hornet.motion.frame);
    picture_take('a', action);
}

void draw_tree(NJS_OBJECT *object)
{
    picture_take('t', object);
}

/* ---- the setting -------------------------------------------------------- */

static void begin(int mode)
{
    hornet_begin(FLIGHT_START);
    boss_body.mode = (Sint8)mode;
    entries[ACTION_IDLE].action = &idle_action;
    entries[ACTION_TURN_1].action = &idle_action;
    entries[ACTION_TURN_2].action = &idle_action;
    entries[ACTION_SHUDDER].action = &idle_action;
    hornet.motion.actions = entries;
    hornet.motion.frame = 3.0F;
    hornet.motion.blend = &blend_action;
    diving = no_record = FALSE;
    flights = wrecks = shadows = barriers = motions = follows = 0;
    hums = retries = destroyed = freed = 0;
    hint_showing = hint_spent = 0;
    camera_swing_done = 0;
    frame_redrawing = FALSE;
    memset(pictures, 0, sizeof pictures);
}

static void step(int count)
{
    while (count-- > 0) {
        memset(pictures, 0, sizeof pictures);
        egg_hornet_step(&boss);
    }
}

static void hit(void)
{
    boss_body.flags |= COLLISION_DAMAGED;
    step(1);
}

/* ---- his start ---------------------------------------------------------- */

TEST(he_starts_facing_player_0)
{
    begin(EGG_HORNET_WAIT);
    memset(&hornet, 0x55, sizeof hornet);
    egg_hornet_create();
    CHECK_INT(made, 1);
    CHECK_LOG("shapes;barrier;flight;jets;swing 25 55 180;camera start;snap;");
    CHECK_AT(CHILD(0)->pos, 832.0F, 185.0F, 1000.0F);
    CHECK_INT(CHILD(0)->mode, EGG_HORNET_WAIT);
    CHECK_INT(CHILD(0)->ang.y, -0x8000);
    CHECK_INT(hero.ang.y, 0x8000);
    CHECK_INT(hornet.health, 3);
    CHECK_INT(hornet.volley_limit, 1);
    CHECK_INT(hornet.humming, TRUE);
    CHECK_INT(hornet.fell, FALSE);
    CHECK_INT(hornet.burst, FALSE);
    CHECK_INT(hornet.hinted, FALSE);
    CHECK_INT(hornet.sway, 0);
    CHECK_INT(hornet.tilt, 0);
    CHECK_INT(hornet.bank, 0);
    CHECK_INT(hornet.bank_amount, 0);
    CHECK_PTR(boss_work, CHILD(0));
    CHECK_INT(motions, 1);
    CHECK_PTR(children[0].task.step, egg_hornet_step);
    CHECK_PTR(children[0].task.draw, egg_hornet_draw);
    children[0].task.destructor(&children[0].task);
    CHECK_INT(freed, 1);
    CHECK_LOG("jets end;");
}

TEST(without_room_he_has_no_record)
{
    begin(EGG_HORNET_WAIT);
    no_record = TRUE;
    egg_hornet_create();
    CHECK_INT(made, 1);
    CHECK_PTR(children[0].task.extra, NULL); /* his first step reads it */
    CHECK_PTR(children[0].task.step, egg_hornet_step);
    CHECK_LOG("");
    no_tasks = TRUE;
    egg_hornet_create();
    CHECK_INT(made, 1);
}

TEST(the_fight_waits_for_the_camera)
{
    begin(EGG_HORNET_WAIT);
    step(2);
    CHECK_LOG("no pads;no pads;");
    CHECK_INT(boss_body.mode, EGG_HORNET_WAIT);
    camera_swing_done = 1;
    step(1);
    CHECK_LOG("no pads;shapes 1;gauge 0 0 3;camera fight;pads;");
    CHECK_INT(boss_body.mode, EGG_HORNET_FIGHT);
    CHECK_INT(flights, 0);
    step(1);
    CHECK_INT(flights, 1);
    CHECK_LOG("");
}

TEST(every_step_he_does_his_round)
{
    begin(EGG_HORNET_FIGHT);
    diving = TRUE;
    hornet.health = 2;
    step(5);
    CHECK_INT(follows, 5);
    CHECK_INT(motions, 5);
    CHECK_INT(barriers, 5);
    CHECK_INT(shadows, 5);
    CHECK_INT(registered, 5);
    CHECK_INT(yzx, TRUE);
    CHECK_FLOAT(life_gauge_health, 2.0F);
    diving = FALSE;
    step(1);
    CHECK_INT(yzx, FALSE);
}

/* ---- his hits ----------------------------------------------------------- */

TEST(three_hits_beat_him)
{
    begin(EGG_HORNET_FIGHT);
    hit();
    CHECK_LOG("sound 1cf;voice 174;");
    CHECK_INT(hornet.health, 2);
    CHECK_INT(hornet.volley_limit, 2);
    CHECK_INT(boss_body.flags & COLLISION_DAMAGED, 0);
    CHECK_INT(threw, TRUE);
    CHECK_AT(thrown, -2.0F, 2.0F, 0.0F);
    CHECK_FLOAT(life_gauge_health, 2.0F);
    step(60);
    hit();
    CHECK_LOG("sound 1cf;voice 178;");
    CHECK_INT(hornet.health, 1);
    step(60);
    CHECK_INT(boss_body.mode, EGG_HORNET_FIGHT);
    hit();
    CHECK_LOG("sound 1cf;jets 0;smoke;voice 174;");
    CHECK_INT(hornet.health, 0);
    CHECK_INT(hornet.volley_limit, 4);
    CHECK_INT(boss_body.mode, EGG_HORNET_BEATEN);
}

TEST(a_hit_while_hurt_only_throws_player_0)
{
    begin(EGG_HORNET_FIGHT);
    hit();
    fight_log[0] = 0;
    step(58);
    threw = FALSE;
    hit(); /* the last of his 60 steps */
    CHECK_INT(threw, TRUE);
    CHECK_INT(hornet.health, 2);
    CHECK_INT(hornet.volley_limit, 2);
    CHECK_LOG("");
    CHECK_INT(boss_body.flags & COLLISION_DAMAGED, 0);
    hit();
    CHECK_INT(hornet.health, 1);
}

TEST(he_flickers_while_hurt)
{
    int i;

    begin(EGG_HORNET_FIGHT);
    hit();
    CHECK_INT((int)strlen(pictures), 2); /* it drew before the hit */
    for (i = 59; i > 0; i--) {
        step(1);
        CHECK_INT(pictures[0] != 0, i % 4 <= 1);
    }
    step(3);
    CHECK_INT(pictures[0], 'a');
}

TEST(a_beaten_boss_flies_home_then_wrecks)
{
    begin(EGG_HORNET_BEATEN);
    hornet.humming = TRUE;
    hornet.state = FLIGHT_DIVE;
    step(3);
    CHECK_INT(flights, 3);
    CHECK_LOG("");
    hornet.state = FLIGHT_START;
    step(1);
    CHECK_LOG("wreck;");
    CHECK_INT(boss_body.mode, EGG_HORNET_WRECK);
    CHECK_INT(hums, 3); /* and falls silent */
    CHECK_INT(wrecks, 0);
    step(1);
    CHECK_INT(wrecks, 1);
    hornet.state = WRECK_DONE;
    step(1);
    CHECK_INT(boss_body.mode, EGG_HORNET_WRECK); /* player 0 is in the air */
    hero_state.last_flags = PLAYER_ON_GROUND;
    step(1);
    CHECK_INT(boss_body.mode, EGG_HORNET_CLEAR);
    CHECK_LOG("");
    step(1);
    CHECK_LOG("clear;");
    CHECK_INT(boss_body.mode, EGG_HORNET_WRECKED);
    CHECK_INT(wrecks, 4);
    step(2);
    CHECK_LOG("");
    CHECK_INT(wrecks, 6);
    CHECK_INT(hums, 3);
}

TEST(a_fallen_player_goes_down_once)
{
    begin(EGG_HORNET_WAIT);
    hero.pos.y = 89.0F;
    step(1);
    CHECK_LOG("no pads;");
    boss_body.mode = EGG_HORNET_FIGHT;
    hero.pos.y = 90.0F;
    step(1);
    CHECK_LOG("");
    hero.pos.y = 89.9F;
    step(1);
    CHECK_LOG("down 0;");
    step(5);
    CHECK_LOG("");
}

/* ---- Tikal's hint ------------------------------------------------------- */

TEST(the_hint_comes_late_after_a_retry)
{
    static const struct {
        int retries, timer, spent, hinted;
        Bool shows;
    } cases[] = {{1, 5399, 0, 0, TRUE},
                 {1, 5398, 0, 0, FALSE},
                 {0, 6000, 0, 0, FALSE},
                 {2, 6000, 1, 0, FALSE},
                 {2, 6000, 0, 1, FALSE}};
    int i;

    for (i = 0; i < 5; i++) {
        begin(EGG_HORNET_FIGHT);
        retries = cases[i].retries;
        boss_body.timer = cases[i].timer;
        hint_spent = cases[i].spent;
        hornet.hinted = (Sint8)cases[i].hinted;
        step(1);
        CHECK_LOG(cases[i].shows ? "hint 434;" : "");
        CHECK_INT(made, cases[i].shows);
        step(1);
        CHECK_LOG(i == 1 ? "hint 434;" : "");
    }
}

TEST(a_hit_spends_the_hint)
{
    begin(EGG_HORNET_FIGHT);
    hit();
    fight_log[0] = 0;
    retries = 1;
    boss_body.timer = 6000;
    step(10);
    CHECK_LOG("");
}

TEST(the_hint_holds_his_lines_back)
{
    int i;

    begin(EGG_HORNET_FIGHT);
    egg_hornet_voice(9);
    CHECK_LOG("voice 9;");
    retries = 1;
    boss_body.timer = 6000;
    step(1);
    CHECK_LOG("hint 434;");
    CHECK_INT(pages[0].steps, 250);
    egg_hornet_voice(9);
    CHECK_LOG("");
    for (i = 0; i < 249; i++) {
        STEP_CHILD(0);
    }
    CHECK_INT(destroyed, 0);
    STEP_CHILD(0);
    CHECK_INT(destroyed, 1);
    children[0].task.destructor(&children[0].task);
    egg_hornet_voice(9);
    CHECK_LOG("voice 9;");
}

TEST(without_a_task_the_hint_is_lost)
{
    begin(EGG_HORNET_FIGHT);
    retries = 1;
    boss_body.timer = 6000;
    no_tasks = TRUE;
    step(1);
    CHECK_LOG("");
    CHECK_INT(hornet.hinted, TRUE);
    no_tasks = FALSE;
    step(1);
    CHECK_LOG("");
    egg_hornet_voice(9);
    CHECK_LOG("voice 9;");
}

TEST(his_clock_stops_at_its_top)
{
    begin(EGG_HORNET_FIGHT);
    boss_body.timer = 0xfffe;
    step(3);
    CHECK_INT(TASK_TIMER(&boss_body), 0xffff);
}

/* ---- his rock ----------------------------------------------------------- */

TEST(a_rock_runs_half_a_turn)
{
    int count = 0;

    begin(EGG_HORNET_FIGHT);
    step(3);
    CHECK_INT(hornet.sway, 0);
    hornet.sway = 1;
    step(1);
    CHECK_INT(hornet.sway, 0x2002);
    step(1);
    CHECK_INT(hornet.sway, 0x4003);
    step(1);
    CHECK_INT(hornet.sway, 0x4003 + NJM_DEG_ANG(4));
    while (hornet.sway != 0) {
        step(1);
        CHECK(++count < 100);
    }
    CHECK_INT(count, 22);
}

TEST(he_tilts_further_one_way)
{
    static const struct {
        int phase, sway;
        Float tilt;
    } cases[] = {{0x4000, 0x4000, 2178.0F},
                 {0xc000, 0x4000, -871.0F},
                 {0x4000, 0, 0.0F},
                 {0x8000, 0x4000, 0.0F}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(EGG_HORNET_FIGHT);
        hornet.tilt_phase = cases[i].phase - NJM_DEG_ANG(24);
        hornet.sway = cases[i].sway;
        step(1);
        CHECK_NEAR(hornet.tilt, cases[i].tilt, 3.0F);
        CHECK_INT(hornet.tilt_phase, cases[i].phase);
    }
}

TEST(he_is_placed_by_his_turns_tilt_and_bank)
{
    begin(EGG_HORNET_FIGHT);
    egg_hornet_place(&boss);
    CHECK_AT(placed(1.0F, 2.0F, 3.0F), 834.0F, 189.0F, 1006.0F);
    begin(EGG_HORNET_FIGHT);
    hornet.tilt = 0x4000;
    egg_hornet_place(&boss);
    CHECK_AT(placed(0.0F, 1.0F, 0.0F), 832.0F, 185.0F, 1002.0F);
    begin(EGG_HORNET_FIGHT);
    hornet.bank = 0x4000;
    egg_hornet_place(&boss);
    CHECK_AT(placed(1.0F, 0.0F, 0.0F), 832.0F, 187.0F, 1000.0F);
    begin(EGG_HORNET_FIGHT);
    boss_body.ang.x = 0x4000;
    boss_body.ang.y = 0x4000;
    egg_hornet_place(&boss);
    CHECK_AT(placed(1.0F, 0.0F, 0.0F), 832.0F, 187.0F, 1000.0F);
    begin(EGG_HORNET_FIGHT); /* a dive takes the turns the other way */
    boss_body.ang.x = 0x4000;
    boss_body.ang.y = 0x4000;
    diving = TRUE;
    egg_hornet_place(&boss);
    CHECK_AT(placed(1.0F, 0.0F, 0.0F), 832.0F, 185.0F, 998.0F);
}

/* ---- his drawing -------------------------------------------------------- */

TEST(eggman_moves_with_him)
{
    static const struct {
        int action;
        const char *kinds;
        const void *eggman;
    } cases[] = {{ACTION_IDLE, "at", &eggman_object},
                 {ACTION_TURN_1, "aa", &eggman_turn_1_action},
                 {ACTION_TURN_2, "aa", &eggman_turn_2_action},
                 {ACTION_SHUDDER, "aa", &eggman_shudder_action}};
    int i;

    for (i = 0; i < 4; i++) {
        begin(EGG_HORNET_FIGHT);
        hornet.motion.current = cases[i].action;
        egg_hornet_draw(&boss);
        CHECK_STR(pictures, cases[i].kinds);
        CHECK_PTR(picture[0], &idle_action);
        CHECK_PTR(picture[1], cases[i].eggman);
        CHECK_AT(picture_at[0], 832.0F, 185.0F, 1000.0F);
        CHECK_AT(picture_at[1], 832.0F, 183.54F, 1000.0F);
        CHECK_AT(placed(0.0F, 0.0F, 0.0F), 0.0F, 0.0F, 0.0F);
    }
    begin(EGG_HORNET_FIGHT);
    hornet.motion.state = MOTION_BLENDING;
    egg_hornet_draw(&boss);
    CHECK_PTR(picture[0], &blend_action);
}

TEST(a_burst_boss_leaves_the_egg_mobile)
{
    begin(EGG_HORNET_WRECKED);
    hornet.burst = TRUE;
    egg_hornet_draw(&boss);
    CHECK_STR(pictures, "tt");
    CHECK_PTR(picture[0], &eggmobile_object);
    CHECK_PTR(picture[1], &eggman_object);
    CHECK_AT(picture_at[0], 832.0F + 76.32F, 185.0F, 1000.0F);
    CHECK_AT(picture_at[1], 832.0F, 183.54F, 1000.0F);
}

TEST(a_redraw_flickers_as_his_step_did)
{
    int i;

    for (i = 0; i < 8; i++) {
        begin(EGG_HORNET_FIGHT);
        HURT_LEFT(&boss_body) = i;
        frame_redrawing = TRUE;
        egg_hornet_draw(&boss);
        CHECK_INT(pictures[0] != 0, i % 4 <= 1);
        frame_redrawing = FALSE;
        memset(pictures, 0, sizeof pictures);
        egg_hornet_draw(&boss);
        CHECK_INT(pictures[0], 'a');
    }
}
