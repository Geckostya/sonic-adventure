/* src/stage/stage.c: where a stage leads, where a player starts, and the
 * parts of a stage's step: its start, its load, its frames and its end.
 * action.c and field.c test the steps themselves */
#include <stdlib.h>

static unsigned seeds[4];
static int seed_count;

static void test_srand(unsigned seed)
{
    seeds[seed_count++ & 3] = seed;
}

#define srand test_srand
#include "stage/stage.c"
#undef srand

#include "world.h"

/* clears, groups and the small calls */

TEST(each_stage_has_its_group)
{
    static const int fields[] = {26, 27, 28, 29, 30, 31, 32,
                                 33, 34, 39, 40, 41, 42};
    int next = 0;
    int stage;

    for (stage = 0; stage < STAGE_COUNT; stage++) {
        stage_current = stage;
        if (next < 13 && fields[next] == stage) {
            CHECK_INT(stage_group(), STAGE_GROUP_FIELD);
            next++;
        } else {
            CHECK_INT(stage_group(), STAGE_GROUP_ACTION);
        }
    }
    CHECK_INT(next, 13);
}

TEST(a_stage_begins_at_its_title_card)
{
    world_setup();
    stage_mode = STAGE_PLAY;
    stage_end_kind = STAGE_END_QUIT;
    movie_request = 3;
    pause_choice = PAUSE_QUIT;
    pause_hidden = -1;
    return_point = sonic_returns;
    detail = 1;
    CHECK_INT(stage_begin(), STAGE_GROUP_ACTION);
    CHECK_NOTES("gravity ");
    CHECK_INT(stage_mode, STAGE_TITLE_CARD);
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
    CHECK_INT(movie_request, 0);
    CHECK_INT(pause_choice, PAUSE_CONTINUE);
    CHECK_INT(pause_hidden, 0);
    CHECK_PTR(return_point, NULL);
    CHECK_INT(messages_shown, 1);

    stage_current = STAGE_PAST;
    save_slot = 1;
    saves[1].flags = SAVE_NO_MESSAGES;
    lives_left = 3;
    CHECK_INT(stage_begin(), STAGE_GROUP_FIELD);
    CHECK_NOTES("gravity livesreset ");
    CHECK_INT(messages_shown, 0);
}

TEST(a_new_game_boots_as_sonic)
{
    world_setup();
    character_current = CHARACTER_BIG;
    debug_unlocked = 1;
    stage_mode = STAGE_PLAY;
    boot_new_game();
    CHECK_NOTES("nocharacter:7 motions:0 chao playtime hudreset progress "
                "newsaves ");
    CHECK_INT(character_current, CHARACTER_SONIC);
    CHECK_INT(debug_unlocked, 0);
    CHECK_INT(stage_mode, STAGE_TITLE_CARD);
    CHECK_INT(seed_count, 1);
    CHECK_INT(seeds[0], 0xdead0cab);

    file_there = TRUE;
    boot_new_game();
    CHECK_NOTES("nocharacter:0 motions:0 chao playtime hudreset progress "
                "newsaves read ");
}

/* the save's list of lives skips Eggman and Tikal */
TEST(each_character_keeps_its_lives)
{
    static const int slots[][2] = {
        {CHARACTER_SONIC, 0}, {CHARACTER_TAILS, 1}, {CHARACTER_KNUCKLES, 2},
        {CHARACTER_AMY, 3},   {CHARACTER_E102, 4},  {CHARACTER_BIG, 5}};
    int i;

    world_setup();
    save_slot = 2;
    for (i = 0; i < 6; i++) {
        saves[2].lives[i] = 10 + i;
    }
    lives = 99;
    for (i = 1; i < 6; i++) {
        set_character(slots[i][0]);
        CHECK_INT(get_character(), slots[i][0]);
        CHECK_INT(lives, 10 + i);
        CHECK_INT(saves[2].lives[slots[i - 1][1]], i == 1 ? 99 : 9 + i);
    }
    notes_clear();
    lives_left = 3;
    detail = 1;
    set_character(CHARACTER_TAILS);
    CHECK_NOTES("nocharacter:7 motions:2 character:2 livesreset chao ");
    lives = 55;
    set_character_number(CHARACTER_AMY);
    CHECK_INT(get_character(), CHARACTER_AMY);
    CHECK_INT(lives, 55);
    CHECK_NOTES("");
}

/* Eggman and Tikal, whom nobody plays, share the next one's */
TEST(the_skipped_characters_share_lives)
{
    int i;

    world_setup();
    for (i = 0; i < 6; i++) {
        saves[0].lives[i] = 10 + i;
    }
    save_slot = 0;
    set_character(CHARACTER_EGGMAN);
    CHECK_INT(lives, 11);
    lives = 50;
    set_character(CHARACTER_TIKAL);
    CHECK_INT(saves[0].lives[1], 50);
    CHECK_INT(lives, 13);
    lives = 60;
    set_character(CHARACTER_SONIC);
    CHECK_INT(saves[0].lives[3], 60);
}

TEST(stages_and_acts_pack_and_move_on)
{
    world_setup();
    stage_set_stage_act(STAGE_PAST, 2);
    CHECK_INT(stage_get_stage_act(), 0x2202);
    CHECK_INT(stage_get_previous_stage_act(), 0x0100);
    stage_set_next_stage_act(STAGE_CART, 5);
    CHECK_INT(stage_get_next_stage_act(), 0x2305);
    CHECK_INT(stage_get_stage_act(), 0x2202);
    stage_go_to_next();
    CHECK_INT(stage_get_stage_act(), 0x2305);
    CHECK_INT(stage_get_previous_stage_act(), 0x2202);
    stage_set_entrance(7);
    CHECK_INT(stage_get_entrance(), 7);
    stage_set_entrance(-1);
    CHECK_INT(stage_get_entrance(), -1);
    stage_retries = 6;
    CHECK_INT(stage_get_retries(), 6);
}

TEST(an_act_ends_as_asked)
{
    world_setup();
    stage_end(STAGE_END_MISS);
    CHECK_INT(stage_end_kind, STAGE_END_MISS);
    stage_restart();
    CHECK_INT(stage_end_kind, STAGE_END_RESTART);
    stage_fade_to(STAGE_PAST, 1);
    CHECK_INT(stage_end_kind, STAGE_END_GO_TO);
    CHECK_INT(stage_get_next_stage_act(), 0x2201);
    CHECK_NOTES("");
}

TEST(the_mode_tells_play_from_pause)
{
    static const struct {
        int mode;
        int in_play;
        int running;
    } modes[] = {{STAGE_PLAY, 1, 1},  {STAGE_FADE_IN, 1, 1},
                 {STAGE_AGAIN, 0, 1}, {STAGE_PAUSE, 0, 0},
                 {STAGE_ENTER, 0, 0}, {STAGE_CLEAR_FADE, 0, 0}};
    int i;

    for (i = 0; i < 6; i++) {
        stage_mode = modes[i].mode;
        CHECK_INT(stage_paused(), stage_mode == STAGE_PAUSE);
        CHECK_INT(stage_in_play(), modes[i].in_play);
#ifdef SA_US
        CHECK_INT(stage_us_running(), modes[i].running);
#else
        CHECK_INT(stage_playing(), stage_mode == STAGE_PLAY);
#endif
    }
}

TEST(the_pause_turns_on_and_off)
{
    pause_disable();
    CHECK_INT(pause_enabled, 0);
    pause_enable();
    CHECK_INT(pause_enabled, 1);
}

/* events */

TEST(an_entry_event_plays_once_for_its_character)
{
    struct task *task;

    world_setup();
    stage_current = STAGE_CHAOS0;
    CHECK(stage_start_event());
    check_made(event_task_start, TASK_WORK, 0);
    task = made_with(event_task_start);
    CHECK_INT(task->work->timer, 43);
    CHECK_PTR(task->destructor, NULL);

    made_count = 0;
    events_seen[events_seen_count++] = 43;
    CHECK(!stage_start_event());
    CHECK_INT(made_count, 0);
    events_seen_count = 0;
    act_current = 1;
    CHECK(!stage_start_event());
    act_current = 0;
    character_current = CHARACTER_TAILS;
    CHECK(!stage_start_event());
    character_current = CHARACTER_SONIC;
    game_mode = GAME_MODE_TRIAL;
    CHECK(!stage_start_event());
    CHECK_INT(made_count, 0);
}

/* chaos 7 opens with event 253, whose task's end starts event 255 */
TEST(chaos_7s_events_follow_each_other)
{
    struct task *task;

    world_setup();
    stage_current = STAGE_CHAOS7;
    CHECK(stage_start_event());
    task = made_with(event_task_start);
    CHECK_INT(task->work->timer, 253);
    CHECK(task->destructor != NULL);
    events_seen[events_seen_count++] = 253;
    task->destructor(task);
    CHECK_INT(made_count, 2);
    CHECK_INT(made[1].work->timer, 255);
    CHECK_PTR(made[1].destructor, NULL);
}

TEST(a_demos_event_goes_first)
{
    world_setup();
    stage_current = STAGE_CHAOS0;
    demo_playing = TRUE;
    demo_event_ended = -1;
    demo_event = 0;
    CHECK(stage_start_event());
    CHECK_INT(demo_event_ended, 0);
    check_made(demo_event_start, 0, 0);
    CHECK_INT(made_count, 1);

    made_count = 0;
    demo_event = -1;
    CHECK(stage_start_event());
    check_made(event_task_start, TASK_WORK, 0);
}

TEST(an_events_task_waits_it_out)
{
    struct task_work work = {0};
    struct task task = {0};

    world_setup();
    task.work = &work;
    work.timer = -2;
    pause_enabled = 0;
    event_task_start(&task);
    CHECK_NOTES("nostream event:65534 eventstart ");
    CHECK(task.step == event_task_wait);
    event_on = TRUE;
    task.step(&task);
    CHECK_NOTES("");
    CHECK_PTR(task_gone, NULL);
    event_on = FALSE;
    task.step(&task);
    CHECK_NOTES("padon tstart ");
    CHECK_PTR(task_gone, &task);
    CHECK_INT(pause_enabled, 1);

    pause_enabled = 0;
    stage_current = STAGE_CHAOS7;
    task.step(&task);
    CHECK_NOTES("padon tstart ");
    CHECK_INT(pause_enabled, 0);
}

TEST(a_clears_event_comes_before_the_clear)
{
    struct task *task;

    world_setup();
    stage_current = STAGE_CHAOS0;
    stage_end(STAGE_END_CLEAR);
    CHECK_NOTES("nostream event:2 eventstart ");
    CHECK_INT(stage_end_kind, STAGE_END_NONE);
    CHECK_INT(event_ending, -1);
    check_made(clear_event_task, 0, 0);
    task = made_with(clear_event_task);
    task->step(task);
    CHECK(task->step == event_task_wait);
    CHECK(task->destructor == clear_event_end);

    events_seen[events_seen_count++] = 2;
    task->destructor(task);
    CHECK_INT(stage_end_kind, STAGE_END_CLEAR);
    CHECK_INT(made_count, 1);
}

TEST(only_a_clear_plays_its_event)
{
    world_setup();
    stage_current = STAGE_CHAOS0;
    stage_end(STAGE_END_QUIT);
    CHECK_INT(stage_end_kind, STAGE_END_QUIT);
    game_mode = GAME_MODE_TRIAL;
    stage_end(STAGE_END_CLEAR);
    CHECK_INT(stage_end_kind, STAGE_END_CLEAR);
    game_mode = GAME_MODE_ACTION;
    stage_end_kind = STAGE_END_NONE;
    character_current = CHARACTER_BIG;
    stage_end(STAGE_END_CLEAR);
    CHECK_INT(stage_end_kind, STAGE_END_CLEAR);
    stage_end_kind = STAGE_END_NONE;
    character_current = CHARACTER_SONIC;
    act_current = 1;
    stage_end(STAGE_END_CLEAR);
    CHECK_INT(stage_end_kind, STAGE_END_CLEAR);
    CHECK_NOTES("");
    CHECK_INT(event_ending, 0);
}

/* sounds a few steps late */

TEST(a_late_sound_plays_on_the_fifth_step)
{
    struct task *task;
    int i;

    world_setup();
    sound_play_later(77);
    check_made(later_step, TASK_EXTRA, 1);
    task = made_with(later_step);
    for (i = 0; i < 4; i++) {
        task->step(task);
    }
    CHECK_NOTES("");
    CHECK_PTR(task_gone, NULL);
    task->step(task);
    CHECK_NOTES("se:77 ");
    CHECK_PTR(task_gone, task);

    made_count = 0;
    music_play_later(0);
    check_made(later_step, TASK_EXTRA, 1);
    for (i = 0; i < 4; i++) {
        task->step(task);
    }
    CHECK_NOTES("");
    task->step(task);
    CHECK_NOTES("music:0 ");
}

TEST(a_late_sound_without_a_task_is_dropped)
{
    world_setup();
    no_tasks = 1;
    sound_play_later(77);
    music_play_later(1);
    CHECK_NOTES("");
}

/* the player's clear */

static int later_number(int i)
{
    CHECK(made[i].step == later_step);
    return LATER(&made[i])->number;
}

static int later_kind(int i)
{
    CHECK(made[i].step == later_step);
    return LATER(&made[i])->kind;
}

/* the voice, then the round clear's track, from made[i] on */
static void check_voice(int i, int voice)
{
    CHECK_INT(later_kind(i), LATER_SOUND);
    CHECK_INT(later_number(i), voice);
    CHECK_INT(later_kind(i + 1), LATER_MUSIC);
    CHECK_INT(later_number(i + 1), MUSIC_RNDCLEAR);
    CHECK_INT(made_count, i + 2);
}

static struct path *camera_path;
static enum race_outcome race;

void camera_start_path(struct path *path, int mode, Uint32 steps)
{
    camera_path = path;
    note("path:%d:%d", mode, (int)steps);
}

enum race_outcome race_outcome(void)
{
    return race;
}

NOTED(tails_clear, "tailsclear")

TEST(tails_clears_at_once_but_after_a_won_race)
{
    world_setup();
    character_current = CHARACTER_TAILS;
    pause_enabled = 1;
    race = RACE_LOST;
    stage_clear();
    CHECK_NOTES("padoff:0 tstop mode:0:19 tailsclear banner ");
    CHECK_INT(pause_enabled, 0);
    check_made(score_step, TASK_WORK, 1);
    CHECK_INT(made_count, 1);

    made_count = 0;
    race = RACE_WON;
    stage_clear();
    CHECK_NOTES("padoff:0 tstop ");
    check_made(clear_wait_step, 0, 3);
    CHECK_INT(made_count, 1);
}

TEST(knuckles_clears_with_a_level_or_a_boss_voice)
{
    world_setup();
    character_current = CHARACTER_KNUCKLES;
    stage_current = STAGE_ACTION_LAST;
    act_current = 7;
    stage_clear();
    CHECK_NOTES("padoff:0 tstop mode:0:19 path:3:720 banner nostream ");
    CHECK_PTR(camera_path, &knuckles_clear_path);
    CHECK(made[0].step == score_step);
    CHECK_INT(made_flags[0], TASK_WORK);
    CHECK_INT(made_level[0], 1);
    check_voice(1, SE_KNUCKLES_CLEAR);

    made_count = 0;
    stage_current = STAGE_CHAOS0;
    act_current = 0;
    stage_clear();
    CHECK_NOTES("padoff:0 tstop mode:0:19 path:3:720 banner nostream ");
    check_voice(1, SE_KNUCKLES_CLEAR_BOSS);
}

TEST(amy_waits_for_the_ground_only_after_a_boss)
{
    world_setup();
    character_current = CHARACTER_AMY;
    stage_current = STAGE_ACTION_LAST;
    act_current = 7;
    stage_clear();
    CHECK_NOTES("padoff:0 tstop mode:0:19 banner nostream ");
    CHECK(made[0].step == score_step);
    CHECK_INT(made_flags[0], TASK_WORK);
    CHECK_INT(made_level[0], 1);
    check_voice(1, SE_AMY_CLEAR);

    made_count = 0;
    stage_current = STAGE_CHAOS0;
    act_current = 0;
    stage_clear();
    CHECK_NOTES("padoff:0 tstop ");
    check_made(clear_wait_step, 0, 3);
    CHECK_INT(made_count, 1);
}

static NJS_POINT3 turned;

void player_turn_to_world(struct task_work *work, NJS_VECTOR *vector)
{
    CHECK_PTR(work, &player);
    turned = *vector;
    vector->x = 1.0F;
    vector->y = 2.0F;
    vector->z = 3.0F;
}

void camera_override(void (*step)(struct camera_view *view), Uint8 adjust,
                     Sint8 type)
{
    CHECK(step == camera_step_fixed);
    CHECK_INT(type, CAMERA_LOOK_AT);
    note("override:%d", adjust);
}

TEST(bigs_clear_fixes_the_camera_on_him)
{
    static struct collision_shape shape;
    static struct collision_work record;

    world_setup();
    character_current = CHARACTER_BIG;
    shape.center.x = 100.0F;
    shape.center.y = 200.0F;
    shape.center.z = 300.0F;
    record.shapes = &shape;
    player.collision = &record;
    stage_clear();
    CHECK_NOTES("padoff:0 tstop mode:0:19 override:1 nostream ");
    CHECK_FLOAT(turned.x, -36.0729F);
    CHECK_FLOAT(turned.y, 5.7132F);
    CHECK_FLOAT(turned.z, -1.5176F);
    CHECK_FLOAT(camera_override_view.target.x, 100.0F);
    CHECK_FLOAT(camera_override_view.target.y, 200.0F);
    CHECK_FLOAT(camera_override_view.target.z, 300.0F);
    CHECK_FLOAT(camera_override_view.pos.x, 99.0F);
    CHECK_FLOAT(camera_override_view.pos.y, 198.0F);
    CHECK_FLOAT(camera_override_view.pos.z, 297.0F);
    CHECK_FLOAT(shape.center.x, 100.0F);
    CHECK_INT(made_count, 2);
    CHECK(made[0].step == score_step);
    CHECK_INT(made_flags[0], TASK_WORK);
    CHECK_INT(made_level[0], 1);
    CHECK_INT(later_kind(1), LATER_MUSIC);
    CHECK_INT(later_number(1), MUSIC_RNDCLEAR);

    /* the streams go on after his boss */
    stage_current = STAGE_CHAOS6;
    stage_clear();
    CHECK_NOTES("padoff:0 tstop mode:0:19 override:1 ");
    stage_current = STAGE_CHAOS0;
    act_current = 0;
    stage_clear();
    CHECK_NOTES("padoff:0 tstop mode:0:19 override:1 ");
}

TEST(sonic_and_e102_wait_for_the_ground)
{
    world_setup();
    stage_clear();
    CHECK_NOTES("padoff:0 tstop nostream ");
    check_made(clear_wait_step, 0, 3);

    made_count = 0;
    character_current = CHARACTER_E102;
    stage_clear();
    CHECK_NOTES("padoff:0 tstop nostream ");
    check_made(clear_wait_step, 0, 3);
}

static struct task capsule;
static struct task *capsule_found;
static int capsule_player;

struct task *capsule_get(void)
{
    return capsule_found;
}

int capsule_get_player(void)
{
    return capsule_player;
}

TEST(the_waiting_clear_needs_the_ground)
{
    struct task task = {0};
    static struct task_work other;

    world_setup();
    clear_wait_step(&task);
    CHECK_NOTES("");
    CHECK_PTR(task_killed, NULL);
    player.flags = PLAYER_ON_TASK;
    clear_wait_step(&task);
    CHECK_NOTES("mode:0:19 path:3:720 banner ");
    CHECK_PTR(camera_path, &sonic_clear_path);
    CHECK_PTR(task_killed, &task);
    CHECK(made[0].step == later_step);
    CHECK_INT(later_number(0), SE_SONIC_CLEAR);
    CHECK_INT(later_kind(0), LATER_SOUND);
    CHECK(made[1].step == score_step);
    CHECK_INT(made_flags[1], TASK_WORK);
    CHECK_INT(made_level[1], 1);
    CHECK_INT(later_number(2), MUSIC_RNDCLEAR);
    CHECK_INT(later_kind(2), LATER_MUSIC);
    CHECK_INT(made_count, 3);

    /* player 1's ground counts while it stands on the capsule */
    task_killed = NULL;
    player_work[1] = &other;
    capsule_found = &capsule;
    capsule_player = 1;
    clear_wait_step(&task);
    CHECK_PTR(task_killed, NULL);
    capsule_player = 0;
    clear_wait_step(&task);
    CHECK_PTR(task_killed, &task);
    task_killed = NULL;
    capsule_player = 1;
    capsule_found = NULL;
    clear_wait_step(&task);
    CHECK_PTR(task_killed, &task);
    task_killed = NULL;
    capsule_found = &capsule;
    player.flags = 0;
    other.flags = PLAYER_ON_LAND;
    made_count = 0;
    clear_wait_step(&task);
    CHECK_PTR(task_killed, &task);
}

static void clear_as(int character, int stage)
{
    struct task task = {0};

    notes_clear();
    made_count = 0;
    camera_path = NULL;
    character_current = character;
    stage_current = stage;
    player.flags = PLAYER_ON_LAND;
    clear_wait_step(&task);
}

TEST(each_waiting_clear_has_its_voice)
{
    world_setup();
    clear_as(CHARACTER_SONIC, STAGE_ACTION_LAST);
    CHECK_INT(later_number(0), SE_SONIC_CLEAR);
    clear_as(CHARACTER_SONIC, STAGE_CHAOS0);
    CHECK_INT(later_number(0), SE_SONIC_CLEAR_BOSS);
    clear_as(CHARACTER_TAILS, STAGE_CASINO);
    CHECK_NOTES("mode:0:19 tailsclear banner ");
    CHECK_INT(made_count, 2);
    clear_as(CHARACTER_AMY, STAGE_EGGMANROBO);
    CHECK_NOTES("mode:0:19 path:3:720 banner ");
    CHECK_PTR(camera_path, &amy_clear_path);
    CHECK_INT(later_number(0), SE_AMY_CLEAR_BOSS);
    clear_as(CHARACTER_E102, STAGE_BEACH);
    CHECK_NOTES("mode:0:19 path:3:720 banner ");
    CHECK_PTR(camera_path, &e102_clear_path);
#ifdef SA_US
    CHECK_INT(later_number(0), SE_E102_CLEAR_BEACH);
    clear_as(CHARACTER_E102, STAGE_SHELTER);
    CHECK_INT(later_number(0), SE_E102_CLEAR_SHELTER);
    clear_as(CHARACTER_E102, STAGE_MOUNTAIN);
    CHECK_INT(later_number(0), SE_E102_CLEAR_MOUNTAIN);
    clear_as(CHARACTER_E102, STAGE_WINDY);
    CHECK_INT(later_number(0), SE_E102_CLEAR_WINDY);
    clear_as(CHARACTER_E102, STAGE_FINAL);
    CHECK_INT(later_number(0), SE_E102_CLEAR);
    CHECK_INT(made_count, 3);
#else
    CHECK_INT(made_count, 2);
#endif
}

/* the players' tasks */

struct task *npc_create(struct task *leader)
{
    CHECK_PTR(leader, &made[0]);
    note("npc");
    return NULL;
}

void race_create(Uint16 character, Sint16 slot, Sint16 stage)
{
    note("race:%d:%d:%d", character, slot, stage);
}

static void create_as(int character, int stage, void (*step)(struct task *task))
{
    made_count = 0;
    player_work[0] = NULL;
    player_motion[0] = NULL;
    character_current = character;
    stage_current = stage;
    act_current = 0;
    stage_create_players();
    CHECK_INT(made_count, 1);
    CHECK(made[0].step == step);
    CHECK_INT(made_flags[0], TASK_MOTION | TASK_WORK | TASK_FORCE);
    CHECK_INT(made_level[0], 1);
    CHECK_INT(PLAYER_VARS(made[0].work)->character, character);
    CHECK_INT(PLAYER_VARS(made[0].work)->player, 0);
    CHECK_PTR(player_work[0], made[0].work);
    CHECK_PTR(player_motion[0], made[0].motion);
}

TEST(each_character_has_its_task)
{
    world_setup();
    create_as(CHARACTER_SONIC, STAGE_CHAOS0, sonic_step);
    CHECK_NOTES("place:0:268:0:377 npc race:0:1:15 ");
    create_as(CHARACTER_TAILS, STAGE_CHAOS4, tails_step);
    CHECK_NOTES("place:0:-37:92:-110 race:2:1:17 ");
    create_as(CHARACTER_KNUCKLES, STAGE_CHAOS2, knuckles_step);
    CHECK_NOTES("place:0:13:0:76 race:3:1:16 ");
    create_as(CHARACTER_BIG, STAGE_CHAOS6, big_step);
    CHECK_NOTES("place:0:0:744:-568 race:7:1:18 ");
    create_as(CHARACTER_AMY, STAGE_EGGMANROBO, amy_step);
    CHECK_NOTES("place:0:-131:745:-385 race:5:1:23 ");
    create_as(CHARACTER_E102, STAGE_E101, e102_step);
    CHECK_NOTES("time:3:0 place:0:70:0:65 race:6:1:24 ");
}

TEST(sky_chase_flies_sonic_and_tails)
{
    world_setup();
    create_as(CHARACTER_SONIC, STAGE_SHOOTING1, shooting_player_step);
    create_as(CHARACTER_SONIC, STAGE_SHOOTING2, shooting_player_step);
    create_as(CHARACTER_TAILS, STAGE_SHOOTING1, shooting_player_step);
    create_as(CHARACTER_TAILS, STAGE_SHOOTING2, shooting_player_step);
}

/* where a player starts */

static struct task_work placed;

static void place_as(int character, int stage, int act)
{
    notes_clear();
    character_current = character;
    PLAYER_VARS(&placed)->character = character;
    stage_current = stage;
    act_current = act;
    placed.pos.x = placed.pos.y = placed.pos.z = 99.0F;
    placed.ang.y = 99;
    stage_place_player(&placed);
}

TEST(a_player_starts_at_its_stages_point)
{
    world_setup();
    detail = 1;
    act_loaded = 1;
    place_as(CHARACTER_SONIC, STAGE_BEACH, 1);
    CHECK_NOTES("treset place:0:-986:1145:-2856 keep:-986:4000 ");
    CHECK_FLOAT(placed.pos.x, -986.5F);
    CHECK_INT(placed.ang.y, 0x4000);
    /* an act changed in place keeps the time */
    place_as(CHARACTER_SONIC, STAGE_BEACH, 2);
    CHECK_NOTES("place:0:5815:5:1136 keep:5815:0 ");
    place_as(CHARACTER_TAILS, STAGE_ICECAP, 2);
    CHECK_NOTES("place:0:120:375:-40 keep:120:8800 ");
    place_as(CHARACTER_KNUCKLES, STAGE_RUIN, 0);
    CHECK_NOTES("place:0:-264:-23:-168 keep:-264:0 ");
    place_as(CHARACTER_BIG, STAGE_ICECAP, 3);
    CHECK_NOTES("place:0:1260:224:-38 keep:1260:0 ");
    place_as(CHARACTER_AMY, STAGE_TWINKLE, 2);
    CHECK_NOTES("place:0:75:0:-390 keep:75:4000 ");
    /* player 1 keeps no restart point, nor does a boss */
    PLAYER_VARS(&placed)->player = 1;
    place_as(CHARACTER_SONIC, STAGE_BEACH, 0);
    CHECK_NOTES("place:1:-9:16:4 ");
    PLAYER_VARS(&placed)->player = 0;
    place_as(CHARACTER_SONIC, STAGE_CHAOS0, 0);
    CHECK_NOTES("place:0:268:0:377 ");
    place_as(CHARACTER_SONIC, STAGE_ACTION_LAST, 0);
    CHECK(strstr(notes, "keep:") != NULL);
}

TEST(a_stage_without_a_point_starts_at_the_origin)
{
    world_setup();
    place_as(CHARACTER_AMY, STAGE_SKY_DECK, 0);
    CHECK_FLOAT(placed.pos.x, 0.0F);
    CHECK_FLOAT(placed.pos.y, 0.0F);
    CHECK_FLOAT(placed.pos.z, 0.0F);
    CHECK_INT(placed.ang.y, 0);
    CHECK_NOTES("place:0:0:0:0 keep:0:0 ");
}

/* every table ends, and holds each stage and act once */
TEST(start_points_are_one_to_an_act)
{
    struct start_point *lists[] = {sonic_starts, tails_starts, knuckles_starts,
                                   big_starts,   amy_starts,   e102_starts};
    int i;

    for (i = 0; i < 6; i++) {
        struct start_point *start;
        struct start_point *other;

        for (start = lists[i]; start->stage != STAGE_NONE; start++) {
            CHECK(start->stage >= 0 && start->stage < STAGE_NONE);
            CHECK(start->act >= 0 && start->act < STAGE_ACTS);
            for (other = lists[i]; other != start; other++) {
                CHECK(other->stage != start->stage || other->act != start->act);
            }
        }
    }
}

TEST(a_restart_point_comes_first)
{
    world_setup();
    detail = 1;
    restart_kept = TRUE;
    return_point = sonic_returns;
    place_as(CHARACTER_SONIC, STAGE_BEACH, 0);
    CHECK_NOTES("restore place:0:7:8:9 keep:7:700 ");
    CHECK_PTR(return_point, sonic_returns);
}

TEST(a_return_point_serves_once)
{
    world_setup();
    return_point = &sonic_returns[4];
    place_as(CHARACTER_SONIC, STAGE_MYSTIC_RUINS, 0);
    CHECK_NOTES("place:0:644:59:-155 ");
    CHECK_INT(placed.ang.y, 0x6000);
    CHECK_PTR(return_point, NULL);
    place_as(CHARACTER_SONIC, STAGE_MYSTIC_RUINS, 0);
    CHECK_NOTES("ruins place:0:99:99:99 ");
    CHECK_PTR(placed_in, &placed);
}

TEST(a_field_places_its_player)
{
    static const struct {
        int stage;
        const char *notes;
    } fields[] = {{STAGE_STATION_SQUARE, "square place:0:99:99:99 "},
                  {STAGE_STATION_SQUARE_2, "square place:0:99:99:99 "},
                  {STAGE_STATION_SQUARE_3, "square place:0:99:99:99 "},
                  {STAGE_EGG_CARRIER, "carrier place:0:99:99:99 "},
                  {STAGE_EGG_CARRIER_INSIDE, "carrier place:0:99:99:99 "},
                  {STAGE_MYSTIC_RUINS, "ruins place:0:99:99:99 "},
                  {STAGE_PAST, "past place:0:99:99:99 "}};
    int i;

    world_setup();
    for (i = 0; i < 7; i++) {
        place_as(CHARACTER_SONIC, fields[i].stage, 1);
        CHECK_NOTES(fields[i].notes);
    }
}

TEST(e102_never_starts_with_under_a_minute)
{
    world_setup();
    place_as(CHARACTER_E102, STAGE_WINDY, 0);
    CHECK_NOTES("time:3:0 place:0:-10:-102:-10 keep:-10:0 ");
    restart_kept = TRUE;
    whole_minutes = 0;
    whole_seconds = 59;
    place_as(CHARACTER_E102, STAGE_WINDY, 0);
    CHECK_NOTES("restore place:0:7:8:9 time:1:0 keep:7:700 ");
    whole_minutes = 1;
    whole_seconds = 0;
    place_as(CHARACTER_E102, STAGE_WINDY, 0);
    CHECK_NOTES("restore place:0:7:8:9 keep:7:700 ");
    whole_seconds = 30;
    place_as(CHARACTER_E102, STAGE_WINDY, 0);
    CHECK_NOTES("restore place:0:7:8:9 keep:7:700 ");
    whole_minutes = 0;
    whole_seconds = 0;
    place_as(CHARACTER_SONIC, STAGE_WINDY, 0);
    CHECK_NOTES("restore place:0:7:8:9 keep:7:700 ");
}

/* ways out */

static void leaves(int character, int stage, int clears, int next, int entrance)
{
    character_current = character;
    stage_current = stage;
    stage_clears[character][stage] = clears;
    stage_set_next_exit();
    CHECK_INT(stage_get_next_stage_act(), next);
    CHECK_INT(entrance_next, entrance);
}

TEST(a_first_clear_and_a_later_one_lead_apart)
{
    static struct story_record record;

    world_setup();
    leaves(CHARACTER_SONIC, STAGE_RUIN, 1, STAGE_ACT(STAGE_PAST, 2), 1);
    leaves(CHARACTER_SONIC, STAGE_RUIN, 2, STAGE_ACT(STAGE_MYSTIC_RUINS, 2), 1);
    leaves(CHARACTER_SONIC, STAGE_RUIN, 0, STAGE_ACT(STAGE_MYSTIC_RUINS, 2), 1);
    /* a stage without a later way out keeps to its first */
    leaves(CHARACTER_SONIC, STAGE_CHAOS0, 1, STAGE_ACT(STAGE_STATION_SQUARE, 4),
           0);
    leaves(CHARACTER_SONIC, STAGE_CHAOS0, 2, STAGE_ACT(STAGE_STATION_SQUARE, 4),
           0);
    leaves(CHARACTER_KNUCKLES, STAGE_SKY_DECK, 2,
           STAGE_ACT(STAGE_EGG_CARRIER, 5), 1);
    CHECK_NOTES("");

    player_record = &record;
    leaves(CHARACTER_KNUCKLES, STAGE_CASINO, 1, STAGE_ACT(STAGE_PAST, 0), 1);
    CHECK_NOTES("write ");
    CHECK_INT(record.stage_act, STAGE_ACT(STAGE_PAST, 0));
    CHECK_INT(record.entrance, 1);
}

TEST(each_character_has_its_exits)
{
    world_setup();
    leaves(CHARACTER_TAILS, STAGE_HIGHWAY, 1,
           STAGE_ACT(STAGE_STATION_SQUARE, 1), 0);
    leaves(CHARACTER_AMY, STAGE_SHELTER, 2, STAGE_ACT(STAGE_EGG_CARRIER, 5), 0);
    leaves(CHARACTER_E102, STAGE_BEACH, 1, STAGE_ACT(STAGE_PAST, 1), 0);
    leaves(CHARACTER_BIG, STAGE_SHELTER, 2,
           STAGE_ACT(STAGE_EGG_CARRIER_INSIDE, 1), 1);
    /* Sand Hill's row, which Sonic's list lacks in the image */
    leaves(CHARACTER_SONIC, STAGE_SUNABOARD, 1, STAGE_ACT(STAGE_PAST, 0), 0);
    leaves(CHARACTER_SONIC, STAGE_SUNABOARD, 2,
           STAGE_ACT(STAGE_MYSTIC_RUINS, 2), 1);
    /* a stage no list has leads to the square */
    leaves(CHARACTER_AMY, STAGE_CASINO, 1, STAGE_ACT(STAGE_STATION_SQUARE, 0),
           0);
}

TEST(the_cart_leads_back_to_twinkle_park)
{
    static struct story_record record;

    world_setup();
    player_record = &record;
    leaves(CHARACTER_SONIC, STAGE_CART, 1, STAGE_ACT(STAGE_STATION_SQUARE, 5),
           2);
    CHECK_NOTES("");
}

TEST(a_way_out_may_play_a_movie_until_the_story_ends)
{
    static const struct {
        int character;
        int stage;
        int flag;
    } ways[] = {{CHARACTER_SONIC, STAGE_CHAOS4, FLAG_CLEAR_SONIC},
                {CHARACTER_TAILS, STAGE_CHAOS4, FLAG_CLEAR_TAILS},
                {CHARACTER_KNUCKLES, STAGE_CHAOS4, FLAG_CLEAR_KNUCKLES},
                {CHARACTER_BIG, STAGE_BEACH, FLAG_CLEAR_BIG}};
    int i;

    world_setup();
    for (i = 0; i < 4; i++) {
        character_current = ways[i].character;
        stage_current = ways[i].stage;
        movie_request = 0;
        event_flags[FLAG_CLEAR_AMY] = event_flags[FLAG_CLEAR_E102] = 1;
        stage_set_next_exit();
        CHECK_INT(movie_request, i == 3 ? MOVIE_SA8 : MOVIE_SA6);
        event_flags[ways[i].flag] = 1;
        stage_set_next_exit();
        CHECK_INT(movie_request, 0);
    }
    /* the first exit of a list leaves the request as it was */
    character_current = CHARACTER_SONIC;
    stage_current = STAGE_CHAOS0;
    movie_request = 5;
    stage_set_next_exit();
    CHECK_INT(movie_request, 5);
    /* the walk asks for each row it passes, and so ends with its own */
    stage_current = STAGE_TWINKLE;
    event_flags[FLAG_CLEAR_SONIC] = 0;
    stage_set_next_exit();
    CHECK_INT(movie_request, 0);
    /* Amy's and E-102's flags count too, though their rows have no movie */
    for (i = 0; i < 2; i++) {
        struct stage_exit *list = i == 0 ? amy_exits : e102_exits;
        int flag = i == 0 ? FLAG_CLEAR_AMY : FLAG_CLEAR_E102;

        character_current = i == 0 ? CHARACTER_AMY : CHARACTER_E102;
        list[1].movie = MOVIE_SA2;
        stage_current = list[1].stage;
        event_flags[flag] = 0;
        stage_set_next_exit();
        CHECK_INT(movie_request, MOVIE_SA2);
        event_flags[flag] = 1;
        stage_set_next_exit();
        CHECK_INT(movie_request, 0);
    }
}

static void boss_leads(int character, int stage, int next)
{
    character_current = character;
    stage_current = stage;
    stage_next = act_next = -1;
    if (next < 0) {
        CHECK(!stage_set_next_boss());
        CHECK_INT(stage_next, -1);
    } else {
        CHECK(stage_set_next_boss());
        CHECK_INT(stage_get_next_stage_act(), next);
    }
}

TEST(bosses_follow_in_each_characters_order)
{
    world_setup();
    boss_leads(CHARACTER_SONIC, STAGE_CHAOS0, STAGE_ACT(STAGE_EGGMOBILE1, 0));
    boss_leads(CHARACTER_SONIC, STAGE_EGGMOBILE1, STAGE_ACT(STAGE_CHAOS4, 0));
    boss_leads(CHARACTER_SONIC, STAGE_CHAOS4, STAGE_ACT(STAGE_CHAOS6, 0));
    boss_leads(CHARACTER_SONIC, STAGE_CHAOS6, STAGE_ACT(STAGE_EGGMOBILE3, 0));
    boss_leads(CHARACTER_SONIC, STAGE_EGGMOBILE3, -1);
    boss_leads(CHARACTER_SONIC, STAGE_CHAOS2, -1);
    boss_leads(CHARACTER_TAILS, STAGE_EGGMOBILE1, STAGE_ACT(STAGE_CHAOS4, 0));
    boss_leads(CHARACTER_TAILS, STAGE_CHAOS4, STAGE_ACT(STAGE_EGGMOBILE2, 0));
    boss_leads(CHARACTER_TAILS, STAGE_EGGMOBILE2, -1);
    boss_leads(CHARACTER_KNUCKLES, STAGE_CHAOS2, STAGE_ACT(STAGE_CHAOS4, 0));
    boss_leads(CHARACTER_KNUCKLES, STAGE_CHAOS4, STAGE_ACT(STAGE_CHAOS6, 1));
    boss_leads(CHARACTER_KNUCKLES, STAGE_CHAOS6, -1);
    boss_leads(CHARACTER_AMY, STAGE_EGGMANROBO, -1);
    boss_leads(CHARACTER_E102, STAGE_E101, STAGE_ACT(STAGE_E101_R, 0));
    boss_leads(CHARACTER_E102, STAGE_E101_R, -1);
    boss_leads(CHARACTER_BIG, STAGE_CHAOS6, -1);
}

TEST(no_boss_follows_a_level_or_a_field)
{
    static const int stages[] = {STAGE_ACTION_LAST, STAGE_BOSS_LAST + 1};
    int i;

    world_setup();
    for (i = 0; i < 2; i++) {
        stage_current = stages[i];
        stage_next = act_next = -1;
        CHECK(!stage_set_next_boss());
        CHECK_INT(stage_get_next_stage_act(),
                  STAGE_ACT(STAGE_STATION_SQUARE, 0));
    }
}

static void returns_to(int character, int stage, const struct return_point *to,
                       int act)
{
    character_current = character;
    stage_current = stage;
    return_point = &amy_returns[0];
    stage_set_next_return();
    CHECK_PTR(return_point, to);
    CHECK_INT(stage_get_next_stage_act(), STAGE_ACT(STAGE_STATION_SQUARE, act));
}

TEST(a_quit_leads_back_beside_the_stages_door)
{
    world_setup();
    returns_to(CHARACTER_SONIC, STAGE_BEACH, &sonic_returns[0], 3);
    /* twinkle park's door is in an act of its own */
    returns_to(CHARACTER_SONIC, STAGE_TWINKLE, &sonic_returns[1], 5);
    returns_to(CHARACTER_SONIC, STAGE_CART, &sonic_returns[11], 3);
    returns_to(CHARACTER_TAILS, STAGE_SKY_DECK, &tails_returns[4], 3);
    returns_to(CHARACTER_KNUCKLES, STAGE_RUIN, &knuckles_returns[3], 3);
    returns_to(CHARACTER_AMY, STAGE_SHELTER, &amy_returns[2], 3);
    returns_to(CHARACTER_E102, STAGE_FINAL, &e102_returns[2], 3);
    returns_to(CHARACTER_BIG, STAGE_ICECAP, &big_returns[3], 3);
    returns_to(CHARACTER_TAILS, STAGE_BEACH, NULL, 3);
}

/* an act changed in place */

TEST(an_act_changes_in_place)
{
    world_setup();
    detail = 1;
    stage_mode = STAGE_PLAY;
    act_current = 1;
    story_steps = 5;
    stage_change_act(2);
    CHECK_NOTES("noact:101 noland:1:1 dlend lights act:103 land:1:3 "
                "dlstart ");
    CHECK_INT(act_current, 3);
    CHECK_INT(story_steps, 0);
    stage_change_act(-3);
    CHECK_INT(act_current, 0);
    notes_clear();
    act_current = 6;
    stage_change_act(1);
    CHECK_INT(act_current, 7);
    stage_change_act(1);
    CHECK_INT(act_current, 0);
    notes_clear();
    stage_current = STAGE_MYSTIC_RUINS;
    stage_change_act(1);
    CHECK_NOTES("noact:2100 noland:33:0 dlend act:2101 land:33:1 dlstart ");
    stage_current = STAGE_PAST;
    stage_change_act(1);
    CHECK_NOTES("noact:2201 noland:34:1 dlend act:2202 land:34:2 dlstart ");
}

#ifdef SA_US
TEST(us_changes_acts_only_while_the_stage_runs)
{
    world_setup();
    stage_mode = STAGE_PAUSE;
    stage_change_act(1);
    CHECK_INT(act_current, 0);
    stage_mode = STAGE_AGAIN;
    stage_change_act(1);
    CHECK_INT(act_current, 1);
}
#endif

/* loading and starting */

TEST(a_stage_loads)
{
    world_setup();
    detail = 1;
    act_current = 2;
    stage_retries = 4;
    pause_enabled = 1;
    stage_load();
#ifdef SA_US
    CHECK_NOTES("fog:0 fog:-7000:-8000 sounds load bounds noregular "
                "nocharacters noall character:0 regular:0 stage act:102 "
                "land:1:2 garbage:2048 norestart gravity rings treset tstop "
                "heap tasks ");
#else
    CHECK_NOTES("fog:0 fog:-7000:-8000 sounds load bounds noregular "
                "nocharacters noall fadein character:0 regular:0 stage act:102 "
                "land:1:2 garbage:2048 norestart gravity rings treset tstop "
                "heap tasks restarted ");
#endif
    CHECK_INT(stage_loaded, STAGE_BEACH);
    CHECK_INT(act_loaded, 2);
    CHECK_INT(stage_retries, 0);
    CHECK_INT(pause_enabled, 0);
    check_made(placement_manager_step, TASK_WORK, TASK_LEVEL_FIRST);
    CHECK_INT(made_count, 1);
}

TEST(sky_chase_loads_its_own_textures)
{
    int stage;

    for (stage = STAGE_SHOOTING1; stage <= STAGE_SHOOTING2; stage++) {
        world_setup();
        detail = 1;
        stage_current = stage;
        stage_load();
        CHECK(strstr(notes, "bounds noregular regular:2 stage ") != NULL);
        CHECK(strstr(notes, "character") == NULL);
        CHECK(strstr(notes, "rings") == NULL);
    }
}

TEST(knuckles_and_big_ready_their_hunts)
{
    world_setup();
    character_current = CHARACTER_KNUCKLES;
    stage_load();
    CHECK(strstr(notes, "tstop pieces heap ") != NULL);
    notes_clear();
    character_current = CHARACTER_BIG;
    stage_load();
    CHECK(strstr(notes, "tstop fishing heap ") != NULL);
}

TEST(levels_reset_the_rings_and_fields_keep_them)
{
    static const struct {
        int stage;
        int resets;
    } stages[] = {{STAGE_ACTION_LAST, 1},
                  {STAGE_CHAOS0, 0},
                  {STAGE_SUNABOARD, 1},
#ifdef SA_US
                  {STAGE_CART, 1},
#else
                  {STAGE_CART, 0},
#endif
                  {STAGE_PAST, 0}};
    int i;

    world_setup();
    for (i = 0; i < 5; i++) {
        stage_current = stages[i].stage;
        notes_clear();
        stage_reset_counts();
        CHECK_INT(strstr(notes, "rings") != NULL, stages[i].resets);
    }
}

TEST(play_resets)
{
    world_setup();
    detail = 1;
    pause_enabled = 1;
    debug_hidden = 0;
    recording_on = TRUE;
    recording_buttons = 9;
#ifdef SA_US
    slow_frames = 3;
#endif
    stage_reset_play();
    CHECK_NOTES("padon:3 stagger score ");
    CHECK_INT(pause_enabled, 0);
    CHECK_INT(debug_hidden, -1);
    CHECK_INT(recording_on, FALSE);
    CHECK_INT(recording_buttons, 0);
    CHECK_PTR(recording_next, DEMO_RECORDING);
    CHECK_PTR(dat_8c751454, (void *)0x0cbc0000);
    CHECK_INT(seed_count, 0);
#ifdef SA_US
    CHECK_INT(slow_frames, 0);
#endif
}

TEST(a_stage_makes_its_own_task_and_its_sky)
{
    world_setup();
    stage_create_sky();
    stage_create_task();
    check_made(beach_sky_step, TASK_WORK, 2);
    check_made(beach_step, TASK_WORK, 0);
    CHECK_PTR(stage_task, made_with(beach_step));
}

TEST(a_stage_without_a_module_or_a_sky_makes_no_task)
{
    world_setup();
    stage_task = &made[5];
    stage_current = 11;
    stage_create_task();
    stage_create_sky();
    CHECK_INT(made_count, 0);
    CHECK_PTR(stage_task, NULL);
}

TEST(back_colors_go_by_the_stage)
{
    world_setup();
    detail = 1;
    stage_current = STAGE_PRACTICE;
    back_colors[STAGE_PRACTICE].col1 = 1;
    back_colors[STAGE_PRACTICE].col2 = 2;
    back_colors[STAGE_PRACTICE].col3 = 3;
    stage_create_sky();
    CHECK_NOTES("back:1:2:3 ");
    CHECK_INT(made_count, 0);
}

TEST(a_start_of_play_makes_the_stages_tasks)
{
    world_setup();
    character_current = CHARACTER_TAILS; /* no npc */
    stage_current = STAGE_WINDY;
    act_current = 2;
    act_loaded = 0;
    detail = 1;
    event_ending = -1;
    stage_start();
    CHECK_NOTES("start:2:2 padon:3 stagger score threads camera back:0:0:0 "
                "slots place:0:1093:-158:-1254 keep:1093:0 race:2:1:2 objects "
                "icons talk programs meshes paths clearlists particles:512 "
                "pools dlstart ");
    CHECK_INT(event_ending, 0);
    check_made(light_stage_step, TASK_WORK, 0);
    check_made(windy_sky_step, TASK_WORK, 2);
    check_made(windy_step, TASK_WORK, 0);
    check_made(world_land_step, TASK_WORK, 1);
    check_made(tails_step, TASK_MOTION | TASK_WORK | TASK_FORCE, 1);
    check_made(death_zone_step, TASK_WORK, 1);
    CHECK_INT(made_count, 6);
}

TEST(a_demo_shows_its_prompt)
{
    world_setup();
    character_current = CHARACTER_TAILS;
    demo_playing = TRUE;
    stage_start();
    CHECK(strstr(notes, "pvm:PRESSSTART ") != NULL);
    check_made(press_start_step, TASK_WORK, 1);
    CHECK(made_with(press_start_step)->destructor == press_start_destroy);
#ifdef SA_US
    CHECK_INT(seed_count, 1);
    CHECK_INT(seeds[0], 0xdead0cab);
#else
    CHECK_INT(seed_count, 0);
#endif
}

TEST(a_recording_starts_from_seed_0)
{
    world_setup();
    recording_kind = RECORDING_RECORD;
    seeds[0] = 1;
    stage_reset_play();
    CHECK_INT(recording_on, TRUE);
    CHECK_INT(recording_mode, RECORDER_RECORD);
    CHECK_INT(seed_count, 1);
    CHECK_INT(seeds[0], 0);
    recording_kind = RECORDING_PLAY;
    stage_reset_play();
    CHECK_INT(recording_mode, RECORDER_PLAY);
    CHECK_INT(seed_count, 2);
}

/* stopping */

TEST(play_stops)
{
    world_setup();
    detail = 1;
    stage_stop();
    CHECK_NOTES("endsound killsound nothreads stop particlefree ");
}

TEST(a_stage_unloads)
{
    world_setup();
    detail = 1;
    act_current = 2;
#ifdef SA_US
    event_current = 5;
#endif
    stage_unload();
    CHECK_NOTES("destroy nostage noact:102 noland:1:2 dlend ");
#ifdef SA_US
    CHECK_INT(event_current, -1);
#endif
    stage_current = STAGE_SHOOTING1;
    stage_unload();
    CHECK_NOTES("destroy nostage noact:2402 noland:36:2 dlend noregular "
                "regular:0 ");
    stage_current = STAGE_SHOOTING2;
    stage_unload();
    CHECK_NOTES("destroy nostage noact:2502 noland:37:2 dlend noregular "
                "regular:0 ");
}

static void stop_in(int mode, int character, int stage)
{
    stage_mode = mode;
    character_current = character;
    stage_current = stage;
    stage_last_cleared = -1;
    stage_stop_counted();
}

TEST(only_a_clear_counts)
{
    static const struct {
        int stage;
        int counts;
    } stages[] = {{STAGE_BEACH, 1},          {STAGE_BOSS_LAST, 1},
                  {STAGE_STATION_SQUARE, 0}, {STAGE_PAST, 0},
                  {STAGE_CART, 1},           {STAGE_SHOOTING1, 1},
                  {STAGE_SHOOTING2, 1},      {STAGE_SUNABOARD, 1},
                  {STAGE_ALIFE_SS, 0},       {STAGE_ALIFE_RACE, 0}};
    int i;

    world_setup();
    for (i = 0; i < 10; i++) {
        int stage = stages[i].stage;

        stop_in(STAGE_CLEAR_FADE, CHARACTER_BIG, stage);
        CHECK_INT(stage_clears[CHARACTER_BIG][stage], stages[i].counts);
        CHECK_INT(stage_last_cleared, stages[i].counts ? stage : -1);
    }
    stop_in(STAGE_ENDING, CHARACTER_SONIC, STAGE_CHAOS7);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_CHAOS7], 1);
    notes_clear();
    stop_in(STAGE_MISS_FADE, CHARACTER_SONIC, STAGE_CHAOS7);
    CHECK_NOTES(STOP);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_CHAOS7], 1);
    CHECK_INT(stage_last_cleared, -1);
}

/* @bug: a byte's count is always below 256, so the 256th clear leaves 0 */
TEST(the_256th_clear_wraps)
{
    world_setup();
    stage_clears[CHARACTER_SONIC][STAGE_BEACH] = -1;
    stop_in(STAGE_CLEAR_FADE, CHARACTER_SONIC, STAGE_BEACH);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_BEACH], 0);
}

TEST(twinkle_park_opens_the_cart)
{
    world_setup();
    stop_in(STAGE_CLEAR_FADE, CHARACTER_SONIC, STAGE_TWINKLE);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_CART], 1);
    stage_clears[CHARACTER_AMY][STAGE_CART] = 4;
    stop_in(STAGE_CLEAR_FADE, CHARACTER_AMY, STAGE_TWINKLE);
    CHECK_INT(stage_clears[CHARACTER_AMY][STAGE_CART], 4);
    CHECK_INT(stage_clears[CHARACTER_TAILS][STAGE_CART], 0);
    stop_in(STAGE_CLEAR_FADE, CHARACTER_BIG, STAGE_TWINKLE);
    CHECK_INT(stage_clears[CHARACTER_TAILS][STAGE_CART], 1);
    CHECK_INT(stage_clears[CHARACTER_KNUCKLES][STAGE_CART], 1);
    CHECK_INT(stage_clears[CHARACTER_E102][STAGE_CART], 1);
}

/* any one of the three missing keeps the others' cart shut */
TEST(the_cart_needs_all_three)
{
    static const int three[] = {CHARACTER_SONIC, CHARACTER_AMY, CHARACTER_BIG};
    int missing;
    int i;

    world_setup();
    for (missing = 0; missing < 3; missing++) {
        for (i = 0; i < 3; i++) {
            stage_clears[three[i]][STAGE_TWINKLE] = i != missing;
        }
        stop_in(STAGE_CLEAR_FADE, CHARACTER_SONIC, STAGE_BEACH);
        CHECK_INT(stage_clears[CHARACTER_KNUCKLES][STAGE_CART], 0);
    }
}

TEST(tails_first_sand_hill_opens_sonics)
{
    world_setup();
    stop_in(STAGE_CLEAR_FADE, CHARACTER_TAILS, STAGE_BEACH);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_SUNABOARD], 0);
    stop_in(STAGE_CLEAR_FADE, CHARACTER_TAILS, STAGE_SUNABOARD);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_SUNABOARD], 1);
    stage_clears[CHARACTER_SONIC][STAGE_SUNABOARD] = 0;
    stop_in(STAGE_CLEAR_FADE, CHARACTER_TAILS, STAGE_SUNABOARD);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_SUNABOARD], 0);
    stage_clears[CHARACTER_SONIC][STAGE_SUNABOARD] = 3;
    stage_clears[CHARACTER_TAILS][STAGE_SUNABOARD] = 0;
    stop_in(STAGE_CLEAR_FADE, CHARACTER_TAILS, STAGE_SUNABOARD);
    CHECK_INT(stage_clears[CHARACTER_SONIC][STAGE_SUNABOARD], 3);
}

/* a frame of play */

#define ONE_STEP                                                               \
    "scan yield step mark collide particles mark mesh tick present "

TEST(a_frame_runs_its_steps)
{
    world_setup();
    detail = 1;
    frame_step_count = 2;
    elapsed = 1899.0F;
    CHECK_INT(stage_run_action(), 0);
    CHECK_NOTES(ONE_STEP "wait:1 " ONE_STEP "second hud2 ");
    CHECK_INT(frame_step, 2);
    frame_step_count = 3;
    stage_run_action();
    CHECK_NOTES(ONE_STEP "wait:2 " ONE_STEP "wait:1 " ONE_STEP "second hud2 ");
}

TEST(a_field_frame_keeps_no_time)
{
    world_setup();
    detail = 1;
    stage_current = STAGE_PAST;
    frame_step_count = 2;
    CHECK_INT(stage_run_field(), 0);
    CHECK_NOTES("scan yield step mark collide particles mark mesh present "
                "wait:1 "
                "scan yield step mark collide particles mark mesh present "
                "second hud1 ");
}

static int steps_in(int (*run)(void), Float time)
{
    scans = 0;
    elapsed = time;
    run();
    notes_clear();
    return scans;
}

/* a frame whose second step ends late takes a third, and no more */
TEST(a_late_frame_takes_a_step_more)
{
    world_setup();
    frame_step_count = 2;
    CHECK_INT(steps_in(stage_run_action, 1899.5F), 2);
    CHECK_INT(steps_in(stage_run_action, 1900.0F), 3);
    CHECK_INT(steps_in(stage_run_field, 1849.5F), 2);
    CHECK_INT(steps_in(stage_run_field, 1850.0F), 3);
    CHECK_INT(steps_in(stage_run_field, 9999.0F), 3);
    frame_step_count = 1;
    CHECK_INT(steps_in(stage_run_action, 9999.0F), 1);
    CHECK_INT(steps_in(stage_run_field, 9999.0F), 1);
}

TEST(the_step_more_is_waited_for)
{
    world_setup();
    frame_step_count = 2;
    elapsed = 1900.0F;
    stage_run_action();
    CHECK_NOTES("step wait:1 step wait:1 step hud2 ");
    stage_run_field();
    CHECK_NOTES("step wait:1 step wait:1 step hud1 ");
}

static void clear_limit(void)
{
    stage_limit_cleared = TRUE;
}

TEST(a_cleared_limit_takes_a_step_more)
{
    world_setup();
    frame_step_count = 2;
    stage_limit_cleared = TRUE;
    CHECK_INT(steps_in(stage_run_action, 0.0F), 2);
    on_step = clear_limit;
    CHECK_INT(steps_in(stage_run_action, 0.0F), 3);
    CHECK_INT(steps_in(stage_run_field, 0.0F), 2);
}

#ifdef SA_US
/* at 50 Hz, the frames of ten that take a step more */
static int slow_mask(int (*run)(void), int count, int video)
{
    int mask = 0;
    int i;

    slow_frames = 0;
    frame_step_count = count;
    us_video_mode_8c754c04 = video;
    for (i = 0; i < 10; i++) {
        mask |= (steps_in(run, 0.0F) > count) << i;
    }
    return mask;
}

TEST(pal_makes_up_its_lost_steps)
{
    world_setup();
    CHECK_INT(slow_mask(stage_run_action, 1, 1), 0x210);
    CHECK_INT(slow_mask(stage_run_action, 2, 1), 0x294);
    CHECK_INT(slow_mask(stage_run_action, 2, 0), 0);
    CHECK_INT(slow_mask(stage_run_field, 1, 1), 0x210);
    CHECK_INT(slow_mask(stage_run_field, 2, 1), 0x294);
    CHECK_INT(slow_mask(stage_run_field, 1, 0), 0);
}
#endif

/* a frame's presses hold each of its steps', and the quit any step found */
TEST(a_frame_gathers_its_presses)
{
    int (*runs[])(void) = {stage_run_action, stage_run_field};
    int i;

    for (i = 0; i < 2; i++) {
        world_setup();
        frame_step_count = 3;
        scan_scripted = 1;
        scans = 0;
        pads[0].press = 0x100;
        pads[1].press = 0x200;
        scan_press[0][0] = 1;
        scan_press[0][1] = 2;
        scan_press[0][2] = 4;
        scan_press[1][0] = 0x10;
        scan_press[1][1] = 0x20;
        scan_press[1][2] = 0x40;
        scan_quit[0] = FALSE;
        scan_quit[1] = TRUE;
        scan_quit[2] = FALSE;
        runs[i]();
        /* the last step's presses go unread, for the next frame's start */
        CHECK_INT(pads[0].press, 0x103);
        CHECK_INT(pads[1].press, 0x230);
        CHECK_INT(quit_now, TRUE);
        scans = 0;
        scan_quit[1] = FALSE;
        runs[i]();
        CHECK_INT(quit_now, FALSE);
    }
}

TEST(an_event_hides_the_hud_and_holds_the_time)
{
    world_setup();
    detail = 1;
    hud_hidden = 5;
    lives_shown = 7;
    event_on = TRUE;
    CHECK_INT(stage_run_step(), 0);
    CHECK_INT(hud_hidden, -1);
    CHECK(strstr(notes, "tick") == NULL);
    event_on = FALSE;
    stage_run_step();
    CHECK_INT(hud_hidden, 0);
    CHECK(strstr(notes, "tick") != NULL);
    CHECK_INT(lives_shown, 7);
}

TEST(a_boss_trial_shows_no_lives)
{
    static const struct {
        int stage;
        int shown;
    } stages[] = {{STAGE_ACTION_LAST, 7},
                  {STAGE_CHAOS0, -1},
                  {STAGE_BOSS_LAST, -1},
                  {STAGE_BOSS_LAST + 1, 7}};
    int i;

    world_setup();
    for (i = 0; i < 4; i++) {
        lives_shown = 7;
        stage_current = stages[i].stage;
        game_mode = GAME_MODE_ACTION;
        stage_run_step();
        CHECK_INT(lives_shown, 7);
        game_mode = GAME_MODE_TRIAL;
        stage_run_step();
        CHECK_INT(lives_shown, stages[i].shown);
    }
}

TEST(debug_pages_print_their_counts)
{
    world_setup();
    debug_page = 1;
    frame_step = 1;
    stage_run_step();
    CHECK_NOTES("step 1,24:C_Colli 15,24:12/4 1,25:CRangeIn 15,25:12/4 ");
    debug_page = 2;
    stage_run_step();
    CHECK_NOTES("step ");
    frame_step = 0;
    draw_debug_counts[0] = 5;
    draw_debug_counts[19] = 6;
    stage_run_step();
    CHECK(strstr(notes, "step 3,6:0/3 7,6:5/4 3,7:16/3 7,7:0/4 ") == notes);
    CHECK(strstr(notes, "3,25:304/3 7,25:6/4 ") != NULL);
    CHECK(strstr(notes, "3,26:") == NULL);
}

/* the pause menu */

static void press_repeat(Uint32 buttons)
{
    pad_press_repeat[0] = buttons;
    notes_clear();
    CHECK_INT(stage_run_paused(), 0);
}

TEST(the_pause_menu_goes_round)
{
    world_setup();
    detail = 1;
    frame_step = 3;
    press_repeat(0);
    CHECK_NOTES("scan draw hud pause:0 timer particledraw ");
    CHECK_INT(frame_step, 0);
    detail = 0;
    press_repeat(PDD_DGT_KD);
    CHECK_NOTES("draw hud pause:1 timer ");
    press_repeat(PDD_DGT_KD);
    CHECK_NOTES("draw hud pause:2 timer ");
    press_repeat(PDD_DGT_KD);
    CHECK_NOTES("draw hud pause:0 timer ");
    press_repeat(PDD_DGT_KU);
    CHECK_NOTES("draw hud pause:2 timer ");
    press_repeat(PDD_DGT_KU);
    CHECK_NOTES("draw hud pause:1 timer ");
    press_repeat(PDD_DGT_KU);
    CHECK_INT(pause_choice, PAUSE_CONTINUE);
    /* up goes before down */
    press_repeat(PDD_DGT_KU | PDD_DGT_KD);
    CHECK_INT(pause_choice, PAUSE_QUIT);
}

TEST(some_pauses_have_no_restart)
{
    static const struct {
        int stage;
        int lives;
        int restart;
    } stages[] = {{STAGE_BEACH, 1, 1},     {STAGE_BEACH, 0, 0},
                  {STAGE_BOSS_LAST, 4, 1}, {STAGE_STATION_SQUARE, 4, 0},
                  {STAGE_PAST, 4, 0},      {STAGE_CART, 4, 1},
                  {STAGE_SUNABOARD, 4, 1}, {STAGE_ALIFE_SS, 4, 0},
                  {STAGE_ALIFE_MR, 4, 0},  {STAGE_ALIFE_RACE, 4, 1}};
    int i;

    world_setup();
    for (i = 0; i < 10; i++) {
        stage_current = stages[i].stage;
        lives_left = stages[i].lives;
        pause_choice = PAUSE_CONTINUE;
        press_repeat(PDD_DGT_KD);
        if (stages[i].restart) {
            CHECK_NOTES("draw hud pause:1 timer ");
        } else {
            CHECK_NOTES("draw hud pausequit:1 timer ");
            CHECK_INT(pause_choice, PAUSE_QUIT);
            press_repeat(PDD_DGT_KU);
            CHECK_NOTES("draw hud pausequit:0 timer ");
            CHECK_INT(pause_choice, PAUSE_CONTINUE);
            press_repeat(0);
            CHECK_INT(pause_choice, PAUSE_CONTINUE);
        }
    }
}

TEST(x_and_y_hide_the_pause_menu)
{
    world_setup();
    pads[0].on = PDD_DGT_TX | PDD_DGT_TY | PDD_DGT_TA;
    press_repeat(0);
    CHECK_NOTES("draw hud timer ");
    CHECK_INT(pause_hidden, -1);
    stage_current = STAGE_PAST;
    press_repeat(0);
    CHECK_NOTES("draw hud timer ");
    pads[0].on = PDD_DGT_TX;
    press_repeat(0);
    CHECK_NOTES("draw hud pausequit:0 timer ");
    CHECK_INT(pause_hidden, 0);
}

#ifdef SA_US
TEST(a_still_frame_only_draws)
{
    world_setup();
    detail = 1;
    frame_step = 2;
    CHECK_INT(stage_run_still(), 0);
    CHECK_NOTES("scan draw hud timer particledraw ");
    CHECK_INT(frame_step, 0);
}
#else
TEST(the_card_error_waits_for_the_games_saves)
{
    int i;

    world_setup();
    stage_mode = STAGE_CARD_ERROR;
    play_time = 0x1ff;
    frame_step = 2;
    CHECK_INT(stage_run_card_error(), 0);
    CHECK_INT(frame_step, 0);
    CHECK_NOTES("draw hud pausebare 14,15:text5 17,17:text6 timer ");
    play_time = 0x200;
    stage_run_card_error();
    CHECK_NOTES("draw hud pausebare peek 14,15:text1 17,17:text2 timer ");
    card_peek = card_saves;
    for (i = 0; i < 3; i++) {
        saves[i].checksum = 40 + i;
    }
    for (i = 0; i < 3; i++) {
        stage_run_card_error();
        CHECK_NOTES("draw hud pausebare peek 14,15:text1 17,17:text2 timer ");
        CHECK_INT(stage_mode, STAGE_CARD_ERROR);
        card_saves[i].checksum = 40 + i;
    }
    stage_run_card_error();
    CHECK_NOTES("draw hud pausebare peek timer ");
    CHECK_INT(stage_mode, STAGE_PAUSE);
}

TEST(the_card_error_without_saving_waits_for_a_pad)
{
    world_setup();
    stage_mode = STAGE_CARD_ERROR;
    save_disabled = TRUE;
    pad_ports[0] = -1;
    stage_run_card_error();
    CHECK_NOTES("draw hud pausebare 14,15:text3 17,17:text4 timer ");
    CHECK_INT(stage_mode, STAGE_CARD_ERROR);
    pad_ports[0] = 0;
    stage_run_card_error();
    CHECK_NOTES("draw hud pausebare timer ");
    CHECK_INT(stage_mode, STAGE_PAUSE);
}
#endif
