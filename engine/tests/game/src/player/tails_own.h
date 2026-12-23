/* the parts of src/player/tails.c a sweep of its modes doesn't reach: the
 * end of a stage, the race's lost voices, his board, and the turns and sizes
 * a redrawn frame draws halfway. included by tails.c after its sweeps */
#ifndef TAILS_OWN_H
#define TAILS_OWN_H

/* ---- the end of a stage ----------------------------------------------------- */

static enum race_outcome outcome;
static int wins, losses;
static struct task capsule_task;
static struct task *capsule;
static int capsule_player;
static int paths_started, path_mode;
static Uint32 path_steps;
static int later_music, voice_asked, voices_asked;
static struct task *destroyed;
static int scored;

enum race_outcome race_outcome(void)
{
    return outcome;
}

void race_set_won(void)
{
    wins++;
    outcome = RACE_WON;
}

void race_set_lost(void)
{
    losses++;
    outcome = RACE_LOST;
}

struct task *capsule_get(void)
{
    return capsule;
}

int capsule_get_player(void)
{
    return capsule_player;
}

void camera_start_path(struct path *path, int mode, Uint32 steps)
{
    CHECK(path == &sonic_clear_path);
    paths_started++;
    path_mode = mode;
    path_steps = steps;
}

void music_play_later(int music)
{
    later_music = music;
}

void stream_request_voice(int voice)
{
    voices_asked++;
    voice_asked = voice;
}

void task_destroy(struct task *task)
{
    destroyed = task;
}

void score_add(int points)
{
    scored += points;
}

static struct player *clear_in(int stage, enum race_outcome race)
{
    struct player *record = character_start(tails_step, CHARACTER_TAILS);

    stage_act = STAGE_ACT(stage, 1);
    outcome = race;
    wins = losses = 0;
    capsule = NULL;
    paths_started = 0;
    later_music = -1;
    voices_asked = 0;
    voice_asked = -1;
    destroyed = NULL;
    scored = 0;
    heard = 0;
    made = 0;
    game_mode = GAME_MODE_ACTION;
    tails_clear();
    return record;
}

static void check_celebrates(void)
{
    CHECK_INT(paths_started, 1);
    CHECK_INT(path_mode, CAMERA_PATH_HOLD);
    CHECK_INT(path_steps, CLEAR_PATH_STEPS);
    CHECK_INT(heard, SE_CLEAR);
    CHECK_INT(later_music, MUSIC_RNDCLEAR);
}

/* the first task made says voice 6 steps on, once */
static void check_says_later(int voice)
{
    int i;

    CHECK_INT(paths_started, 0);
    CHECK_INT(heard, 0);
    CHECK_INT(later_music, -1);
    CHECK_INT(made_levels[0], 1);
    CHECK_INT(made_flags[0], TASK_EXTRA);
    for (i = 0; i < 5; i++) {
        made_steps[0](&made_tasks[0]);
        CHECK_INT(voices_asked, 0);
        CHECK(destroyed == NULL);
    }
    made_steps[0](&made_tasks[0]);
    CHECK_INT(voices_asked, 1);
    CHECK_INT(voice_asked, voice);
    CHECK_PTR(destroyed, &made_tasks[0]);
}

static void check_result_made(int at)
{
    CHECK_INT(made, at + 1);
    CHECK(made_steps[at] == race_result_step);
    CHECK_INT(made_flags[at], TASK_WORK);
    CHECK_INT(made_levels[at], 3);
}

TEST(a_race_won_on_the_highway_celebrates_and_shows_its_result)
{
    clear_in(STAGE_HIGHWAY, RACE_WON);
    check_celebrates();
    check_result_made(0);
    CHECK_INT(wins + losses, 0);
}

TEST(a_race_lost_on_the_highway_is_told_six_steps_later)
{
    clear_in(STAGE_HIGHWAY, RACE_LOST);
    check_result_made(1);
    check_says_later(VOICE_HIGHWAY_LOST);
}

TEST(the_other_races_celebrate_or_tell_of_the_loss)
{
    static const int stages[] = {STAGE_WINDY, STAGE_SKY_DECK, STAGE_CASINO,
                                 STAGE_ICECAP};
    int i;

    for (i = 0; i < 4; i++) {
        clear_in(stages[i], RACE_WON);
        check_celebrates();
        check_result_made(0);
        clear_in(stages[i], RACE_LOST);
        check_result_made(1);
        check_says_later(VOICE_LOST);
    }
}

TEST(with_a_capsule_its_opener_decides_the_race)
{
    clear_in(STAGE_WINDY, RACE_LOST);
    capsule = &capsule_task;
    made = 0;
    capsule_player = 0;
    tails_clear();
    CHECK_INT(wins, 1);
    CHECK_INT(losses, 0);
    check_celebrates();
    capsule_player = 1;
    paths_started = 0;
    tails_clear();
    CHECK_INT(wins, 1);
    CHECK_INT(losses, 1);
    CHECK_INT(paths_started, 0);
}

TEST(any_other_stage_is_won_without_a_result)
{
    struct player *record = clear_in(STAGE_TWINKLE, RACE_LOST);

    check_celebrates();
    CHECK_INT(wins, 1);
    CHECK_INT(made, 0);
    record->consts.height = 7.0F;
    tails_clear();
    CHECK_FLOAT(record->consts.height, 7.0F);
}

TEST(the_sand_boards_end_makes_him_nine_high)
{
    struct player *record = clear_in(STAGE_SUNABOARD, RACE_LOST);

    check_celebrates();
    CHECK_INT(made, 0);
    record->consts.height = record->consts.center_y = 7.0F;
    tails_clear();
    CHECK_FLOAT(record->consts.height, 9.0F);
    CHECK_FLOAT(record->consts.center_y, 4.5F);
}

TEST(a_minigame_trial_shows_no_result_in_the_us_release)
{
    clear_in(STAGE_WINDY, RACE_WON);
    made = 0;
    game_mode = GAME_MODE_TRIAL;
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
    tails_clear();
#ifdef SA_US
    CHECK_INT(made, 0);
#else
    check_result_made(0);
#endif
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME + 1;
    made = 0;
    tails_clear();
    check_result_made(0);
}

TEST(a_voice_with_no_task_to_be_had_is_not_told)
{
    clear_in(STAGE_WINDY, RACE_WON);
    made = 0;
    tasks_refused = TRUE;
    tails_voice_later(VOICE_LOST);
    CHECK_INT(made, 0);
}

TEST(the_boards_tricks_score_only_in_the_minigames_trial)
{
    clear_in(STAGE_WINDY, RACE_WON);
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
    tails_board_score(30);
    CHECK_INT(scored, 0);
    game_mode = GAME_MODE_TRIAL;
    tails_board_score(30);
    CHECK_INT(scored, 30);
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME + 1;
    tails_board_score(30);
    CHECK_INT(scored, 30);
}

/* ---- the turns of his tails for a player's slot ----------------------------- */

TEST(the_spin_is_asked_of_the_player_in_the_slot)
{
    character_start(tails_step, CHARACTER_TAILS);
    TAILS_FLAGS(&work) = TAILS_UNTOUCHABLE;
    CHECK_INT(tails_set_tail_spin(0), TAILS_UNTOUCHABLE | TAILS_TAIL_SPIN);
    CHECK_INT(TAILS_FLAGS(&work), TAILS_UNTOUCHABLE | TAILS_TAIL_SPIN);
    CHECK_INT(tails_set_tail_spin(3), 0);
    TAILS_FLAGS(&work) = 0;
    CHECK_INT(tails_set_tail_spin_copy(0), TAILS_TAIL_SPIN);
    CHECK_INT(tails_set_tail_spin_copy(3), 0);
}

/* ---- his board ---------------------------------------------------------------- */

static struct task board_task;
static struct task_work board_work;
static struct task_motion board_motion;
static int board_falls;
static Float board_fall_height;
static int boards_drawn, board_draw_kind;
static Float board_draw_frame;
static NJS_VECTOR board_drawn_at;
static struct task *killed;

void carry_step_small(struct task *task)
{
    board_falls++;
    board_fall_height = task->work->pos.y;
    task->work->pos.x += 1.0F;
}

void task_kill(struct task *task)
{
    killed = task;
}

static void board_drawn(int kind)
{
    NJS_POINT3 origin = {0.0F, 0.0F, 0.0F};

    boards_drawn++;
    board_draw_kind = kind;
    njCalcPoint(NULL, &origin, &board_drawn_at);
}

void njEasyDrawModel(NJS_MODEL *model)
{
    CHECK_PTR(model, tails_board_object.model);
    board_drawn(1);
}

void njEasyDrawMotion(NJS_OBJECT *object, NJS_MOTION *drawn_motion,
                      Float frame)
{
    CHECK_PTR(object, &tails_board_object);
    CHECK_PTR(drawn_motion,
              tails_board_actions[player_get(0)->anim.current - ACTION_BOARD]
                  ->motion);
    board_draw_frame = frame;
    board_drawn(2);
}

void njEasyDrawObject(NJS_OBJECT *object)
{
    CHECK_PTR(object, &tails_board_object);
    board_drawn(3);
}

static struct player *board_begin(int action)
{
    struct player *record = character_start(tails_step, CHARACTER_TAILS);

    memset(&board_task, 0, sizeof board_task);
    memset(&board_work, 0, sizeof board_work);
    memset(&board_motion, 0, sizeof board_motion);
    board_task.work = &board_work;
    board_task.motion = &board_motion;
    board_falls = boards_drawn = 0;
    killed = NULL;
    tails_board_start(&board_task);
    CHECK_FLOAT(board_motion.gravity, 0.02F);
    CHECK(board_task.draw != NULL);
    CHECK(board_task.destructor != NULL);
    record->anim.current = (Uint16)action;
    record->anim.frame = 7.0F;
    board_work.pos.x = 2.0F;
    board_work.pos.y = 30.0F;
    board_work.pos.z = 5.0F;
    shapes[0].center.x = 11.0F;
    shapes[0].center.y = 12.0F;
    shapes[0].center.z = 13.0F;
    work.ang.x = 0x100;
    work.ang.y = 0x1000;
    work.ang.z = 0x200;
    motion.speed.x = 4.0F;
    motion.speed.y = 5.0F;
    motion.speed.z = 6.0F;
    return record;
}

TEST(his_board_goes_with_him_while_he_boards)
{
    int action;

    for (action = ACTION_BOARD; action <= ACTION_BOARD_CROUCH; action++) {
        board_begin(action);
        board_task.step(&board_task);
        CHECK_FLOAT(board_work.pos.x, 11.0F);
        CHECK_FLOAT(board_work.pos.y, 12.0F);
        CHECK_FLOAT(board_work.pos.z, 13.0F);
        CHECK_INT(board_work.ang.x, 0x100);
        CHECK_INT(board_work.ang.y, 0x7000);
        CHECK_INT(board_work.ang.z, 0x200);
        CHECK_FLOAT(board_motion.speed.x, 4.0F);
        CHECK_FLOAT(board_motion.speed.y, 5.0F);
        CHECK_FLOAT(board_motion.speed.z, 6.0F);
        CHECK_INT(board_falls, 0);
        CHECK_INT(boards_drawn, 1);
        CHECK_INT(board_draw_kind,
                  tails_board_actions[action - ACTION_BOARD] ? 2 : 3);
        CHECK_NEAR(board_drawn_at.x, 11.0F, 1e-4F);
        CHECK_NEAR(board_drawn_at.y, 12.0F, 1e-4F);
        CHECK_NEAR(board_drawn_at.z, 13.0F, 1e-4F);
    }
}

TEST(his_board_falls_by_itself_out_of_the_boards_actions)
{
    int k;

    for (k = 0; k < 2; k++) {
        board_begin(k ? ACTION_BOARD_CROUCH + 1 : ACTION_BOARD - 1);
        board_task.step(&board_task);
        CHECK_INT(board_falls, 1);
        CHECK_NEAR(board_fall_height, 30.0F + BOARD_DEPTH, 1e-4F);
        CHECK_NEAR(board_work.pos.y, 30.0F, 1e-4F);
        CHECK_FLOAT(board_work.pos.x, 3.0F);
        CHECK_FLOAT(board_motion.speed.x, 0.0F);
        CHECK_INT(boards_drawn, 1);
        CHECK_INT(board_draw_kind, 1);
        CHECK_NEAR(board_drawn_at.x, 3.0F, 1e-4F);
        CHECK_NEAR(board_drawn_at.y, 30.0F + BOARD_DEPTH, 1e-4F);
    }
}

TEST(a_lowered_board_draws_its_depth_under_him)
{
    int action;

    for (action = ACTION_BOARD; action <= ACTION_BOARD_CROUCH; action++) {
        board_begin(action);
        board_work.flags |= BOARD_LOWER;
        board_task.draw(&board_task);
        CHECK_INT(boards_drawn, 1);
        CHECK_NEAR(board_drawn_at.y, 30.0F + BOARD_DEPTH, 1e-4F);
        if (board_draw_kind == 2) {
            CHECK_FLOAT(board_draw_frame, 7.0F);
        }
    }
}

TEST(his_board_goes_when_he_is_gone)
{
    board_begin(ACTION_BOARD);
    player_work[0] = NULL;
    board_task.step(&board_task);
    CHECK_PTR(killed, &board_task);
    CHECK_INT(boards_drawn, 0);
}

/* ---- a frame drawn again, halfway between two updates ----------------------- */

static struct task other_task;

static void words_begin(void)
{
    int i;

    character_start(tails_step, CHARACTER_TAILS);
    frame_redrawing = FALSE;
    play_time = 50;
    for (i = 0; i < TAILS_WORDS; i++) {
        if (i < TAILS_TURNS) {
            tails_words[i]->ang = 0x1000 * i;
        } else {
            tails_words[i]->scl = (Float)i;
        }
    }
    tails_words_end(&player_task);
    for (i = 0; i < TAILS_WORDS; i++) {
        if (i < TAILS_TURNS) {
            tails_words[i]->ang += 0x800;
        } else {
            tails_words[i]->scl += 1.0F;
        }
    }
    frame_redrawing = TRUE;
}

static void check_words(Angle turned, Float grown)
{
    int i;

    for (i = 0; i < TAILS_WORDS; i++) {
        if (i < TAILS_TURNS) {
            CHECK_INT(tails_words[i]->ang, (0x1000 * i) + turned);
        } else {
            CHECK_FLOAT(tails_words[i]->scl, (Float)i + grown);
        }
    }
}

TEST(a_redrawn_frame_turns_and_grows_his_tails_half_the_way)
{
    words_begin();
    tails_words_give(&player_task);
    check_words(0x400, 0.5F);
    tails_words_end(&player_task);
    check_words(0x800, 1.0F);
    frame_redrawing = FALSE;
}

TEST(a_redrawn_frame_leaves_what_it_has_no_store_of)
{
    words_begin();
    tails_words_give(&other_task);
    check_words(0x800, 1.0F);
    play_time = 51;
    tails_words_give(&player_task);
    check_words(0x800, 1.0F);
    play_time = 50;
    frame_redrawing = FALSE;
    tails_words_give(&player_task);
    check_words(0x800, 1.0F);
}

/* only turns ahead, by less than an eighth, are drawn halfway */
TEST(a_redrawn_frame_skips_turns_too_far_or_back)
{
    words_begin();
    tails_words[0]->ang = 0x1fff;
    tails_words[1]->ang = 0x1000 + 0x2000;
    tails_words[2]->ang = 0x2000 - 0x10;
    tails_words[3]->ang = 0x3000;
    tails_words_give(&player_task);
    CHECK_INT(tails_words[0]->ang, 0x0fff);
    CHECK_INT(tails_words[1]->ang, 0x3000);
    CHECK_INT(tails_words[2]->ang, 0x2000 - 0x10);
    CHECK_INT(tails_words[3]->ang, 0x3000);
    frame_redrawing = FALSE;
}

#endif
