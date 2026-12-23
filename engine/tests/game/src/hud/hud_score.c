/* src/hud/hud.c's score screens, as score_step runs them for the stage
 * and act playing: the act's tally and its records, a board's, Sky Chase's,
 * the cart's, the Hedgehog Hammer's and the boss trial's, each counting its
 * bonuses into the score, then the mission each goes on to, with its voice,
 * its emblem and its end */
#include "hud/hud.c"

#include "hud_fakes.h"

/* ---- the fakes the screens call ------------------------------------------- */

static Bool won[4]; /* the save's emblem for each mission */
static struct save *checked_save;

Bool emblem_check_mission(struct save *save, int character_now, int stage,
                          int mission)
{
    checked_save = save;
    add("check:%d,%d,%d", character_now, stage, mission);
    return mission >= 0 && mission < 4 ? won[mission] : FALSE;
}

void emblem_set_mission(struct save *save, int character_now, int stage,
                        int mission)
{
    checked_save = save;
    add("set:%d,%d,%d", character_now, stage, mission);
}

void mission_card_create_score(void)
{
    add("card");
}

void texture_load_pvm(char *name, NJS_TEXLIST *texlist)
{
    add("load:%s", name);
}

Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    add("release:%s", texlist == &score_back_texlist      ? "back"
                      : texlist == &score_act_texlist     ? "act"
                      : texlist == &score_result_texlist  ? "result"
                      : texlist == &score_board_texlist   ? "board"
                      : texlist == &score_shoot_texlist   ? "shoot"
                      : texlist == &score_cart_texlist    ? "cart"
                      : texlist == &score_mole_texlist    ? "mole"
                      : texlist == &score_boss_texlist    ? "boss"
                                                          : "?");
    return 1;
}

void stage_end(Sint16 end)
{
    add("end:%d", end);
}

void vmu_request(int request)
{
    add("vmu:%d", request);
}

void stream_destroy(void)
{
    add("sdestroy");
}

void stream_reset(void)
{
    add("sreset");
}

void stream_request_music(int music)
{
    add("music:%d", music);
}

struct task *emblem_start_count_display(void)
{
    add("count");
    return NULL;
}

static enum race_outcome race;

enum race_outcome race_outcome(void)
{
    return race;
}

static int rank;

int board_record_icecap_score(void)
{
    add("icecap");
    return rank;
}

int board_record_sunaboard_score(void)
{
    add("sunaboard");
    return rank;
}

int cart_record_time(void)
{
    add("record");
    return rank;
}

static struct cart_time laps[3];
static struct cart_time run_time;

struct cart_time cart_get_lap(Sint8 lap)
{
    return laps[lap];
}

struct cart_time cart_get_time(void)
{
    return run_time;
}

void cart_score_done(void)
{
    add("cdone");
}

void mole_score_done(void)
{
    add("mdone");
}

/* ---- a shown ------------------------------------------------------------- */

static PDS_PERIPHERAL pad;
static Uint8 space[256];
static struct task shown;

#define T ((struct tally_work *)space)
#define M ((struct mission_work *)space)
#define TR ((struct trial_work *)space)

static void shown_setup(Uint16 stage_act_now, int character_now)
{
    hud_setup();
    memset(space, 0, sizeof space);
    memset(&shown, 0, sizeof shown);
    shown.work = (struct task_work *)space;
    memset(&pad, 0, sizeof pad);
    per_info[0] = &pad;
    stage_act = stage_act_now;
    character = character_now;
    memset(won, 0, sizeof won);
    checked_save = NULL;
    race = RACE_WON;
    rank = 3;
    memset(laps, 0, sizeof laps);
    memset(&run_time, 0, sizeof run_time);
    memset(saves, 0, sizeof saves);
    save_slot = 0;
    game_mode = 0;
    bonus_points = 0;
    fishing_score = 0;
    shoot_hit_rate = 0.0F;
    memset(mole_hits, 0, sizeof mole_hits);
    trial_count = 0;
    trial_times_clear();
    biggest_fish = 0;
    hints_used = 0;
}

static void run(int steps)
{
    while (steps-- > 0) {
        score_step(&shown);
    }
}

/* run until the mode leaves mode, and return the steps it took */
static int run_out_of(int mode)
{
    int steps = 0;

    while (T->mode == mode && steps < 10000) {
        score_step(&shown);
        steps++;
    }
    return steps;
}

static int run_out_of_step(int step)
{
    int steps = 0;

    while (M->step == step && steps < 10000) {
        score_step(&shown);
        steps++;
    }
    return steps;
}

static Bool tracedf(const char *format, ...)
{
    char text[512];
    va_list args;

    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);
    return traced(text);
}

/* ---- which shown runs ---------------------------------------------------- */

static const char *shown_of(Uint16 stage_act_now, int mode, Uint8 trial)
{
    shown_setup(stage_act_now, CHARACTER_SONIC);
    game_mode = mode;
    menu_state.trial[0] = trial;
    run(1);
    return traced("load:SCORE_MOLE")    ? "mole"
           : traced("load:SCORE_SHOOT") ? "shoot"
           : traced("load:SCORE_CART")  ? "cart"
           : traced("load:SCORE_BOARD") ? "board"
           : traced("load:SCORE_BOSS")  ? "trial"
           : traced("load:SCORE_ACT")   ? "act"
                                        : "none";
}

TEST(each_minigame_has_its_screen)
{
    int act;

    CHECK_STR(shown_of(STAGE_ACT(STAGE_PRACTICE, 0), 0, 0), "mole");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_PRACTICE, 1), 0, 0), "act");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_SHOOTING1, 0), 0, 0), "shoot");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_SHOOTING2, 0), 0, 0), "shoot");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_SHOOTING1, 1), 0, 0), "act");
    for (act = 0; act < 6; act++) {
        CHECK_STR(shown_of(STAGE_ACT(STAGE_CART, act), 0, 0), "cart");
    }
    CHECK_STR(shown_of(STAGE_ACT(STAGE_CART, 6), 0, 0), "act");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_SUNABOARD, 0), 0, 0), "board");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_SUNABOARD, 1), 0, 0), "act");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_BEACH, 0), 0, 0), "act");
}

TEST(ice_caps_board_is_a_minigame_only_in_the_minigame_trial)
{
    CHECK_STR(shown_of(STAGE_ACT(STAGE_ICECAP, 2), GAME_MODE_TRIAL,
                        MENU_TRIAL_MINI_GAME),
              "board");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_ICECAP, 2), GAME_MODE_TRIAL, 0), "act");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_ICECAP, 2), 0, MENU_TRIAL_MINI_GAME),
              "act");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_ICECAP, 0), GAME_MODE_TRIAL,
                        MENU_TRIAL_MINI_GAME),
              "act");
}

TEST(a_boss_in_the_trial_has_the_trials_screen)
{
    static const Uint16 bosses[] = {
        STAGE_ACT(STAGE_CHAOS0, 0),     STAGE_ACT(STAGE_CHAOS2, 0),
        STAGE_ACT(STAGE_CHAOS4, 0),     STAGE_ACT(STAGE_CHAOS6, 0),
        STAGE_ACT(STAGE_CHAOS6, 1),     STAGE_ACT(STAGE_CHAOS7, 0),
        STAGE_ACT(STAGE_EGGMOBILE1, 0), STAGE_ACT(STAGE_EGGMOBILE2, 0),
        STAGE_ACT(STAGE_EGGMOBILE3, 0), STAGE_ACT(STAGE_EGGMANROBO, 0),
        STAGE_ACT(STAGE_E101, 0),       STAGE_ACT(STAGE_E101_R, 0)};
    int i;

    for (i = 0; i < 12; i++) {
        CHECK_STR(shown_of(bosses[i], GAME_MODE_TRIAL, 0), "trial");
        CHECK_INT(trial_count, 1);
        CHECK_STR(shown_of(bosses[i], 0, 0), "act");
    }
    CHECK_STR(shown_of(STAGE_ACT(STAGE_CHAOS0, 1), GAME_MODE_TRIAL, 0), "act");
    CHECK_STR(shown_of(STAGE_ACT(STAGE_CHAOS6, 2), GAME_MODE_TRIAL, 0), "act");
}

/* ---- the act's tally ------------------------------------------------------ */

static void act_setup(int stage, int character_now)
{
    shown_setup(STAGE_ACT(stage, 0), character_now);
    time_set(99, 0, 0); /* no time bonus */
}

TEST(an_acts_tally_starts_from_its_bonuses_and_the_score)
{
    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    bonus_points = 300;
    rings = 12;
    score = 1000;
    time_set(1, 0, 0);
    run(1);
    CHECK_FLOAT(T->bonus1, 300.0F);
    CHECK_FLOAT(T->bonus2, 4400.0F);
    CHECK_FLOAT(T->bonus3, 120.0F);
    CHECK_FLOAT(T->total, 5820.0F);
    CHECK_INT(score, 5820);
    CHECK_FLOAT(T->score, 0.0F);
    CHECK_INT(T->mode, ACT_WAIT);
    CHECK_INT(T->wait, 180);
    CHECK_STR(trace, "sdestroy load:SCORE_BACK load:SCORE_ACT "
                     "load:SCORE_RESULT sreset vmu:1");
}

TEST(a_bosss_tally_adds_1000)
{
    act_setup(STAGE_CHAOS0, CHARACTER_SONIC);
    run(1);
    CHECK_FLOAT(T->bonus1, 1000.0F);
    act_setup(STAGE_E101_R, CHARACTER_SONIC);
    run(1);
    CHECK_FLOAT(T->bonus1, 1000.0F);
    act_setup(STAGE_ACTION_LAST, CHARACTER_SONIC);
    run(1);
    CHECK_FLOAT(T->bonus1, 0.0F);
    act_setup(STAGE_STATION_SQUARE, CHARACTER_SONIC);
    run(1);
    CHECK_FLOAT(T->bonus1, 0.0F);
}

TEST(bigs_second_bonus_is_his_fish)
{
    act_setup(STAGE_ICECAP, CHARACTER_BIG);
    fishing_score = 250;
    time_set(0, 10, 0);
    run(1);
    CHECK_FLOAT(T->bonus2, 750.0F);
    CHECK_INT(time_minutes, 0);
}

TEST(sonic_gets_ten_seconds_more_till_he_wins_mission_c_on_six_stages)
{
    static const int stages[] = {STAGE_BEACH, STAGE_WINDY, STAGE_CASINO,
                                 STAGE_ICECAP, STAGE_RUIN, STAGE_FINAL};
    int i;

    for (i = 0; i < 6; i++) {
        act_setup(stages[i], CHARACTER_SONIC);
        time_set(1, 55, 7);
        run(1);
        CHECK_INT(time_minutes, 2);
        CHECK_INT(time_seconds, 5);
        CHECK_INT(time_frames, 7);
        CHECK_FLOAT(T->bonus2, 3750.0F);
        CHECK(tracedf("check:0,%d,2", stages[i]));
        CHECK_PTR(checked_save, &saves[0]);
        act_setup(stages[i], CHARACTER_SONIC);
        won[MISSION_C] = TRUE;
        time_set(1, 55, 7);
        run(1);
        CHECK_INT(time_seconds, 55);
    }
    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    time_set(1, 55, 7);
    run(1);
    CHECK_INT(time_seconds, 55);
    CHECK(!traced("check:"));
}

TEST(tails_gets_them_on_three)
{
    static const int stages[] = {STAGE_WINDY, STAGE_CASINO, STAGE_ICECAP};
    int i;

    for (i = 0; i < 3; i++) {
        act_setup(stages[i], CHARACTER_TAILS);
        time_set(0, 0, 0);
        run(1);
        CHECK_INT(time_seconds, 10);
        CHECK(tracedf("check:2,%d,2", stages[i]));
    }
    act_setup(STAGE_BEACH, CHARACTER_TAILS);
    run(1);
    CHECK(!traced("check:"));
    act_setup(STAGE_WINDY, CHARACTER_KNUCKLES);
    time_set(0, 0, 0);
    run(1);
    CHECK_INT(time_seconds, 0);
    CHECK(!traced("check:"));
}

TEST(a_total_past_2_to_the_31_is_kept_as_unsigned)
{
    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    score = 0x7fffff00;
    bonus_points = 0x7fffff00;
    run(1);
    CHECK_INT((Uint32)score, (Uint32)T->total);
    CHECK((Uint32)score > 0x80000000u);
}

TEST(an_acts_wait_is_180_steps_then_its_records)
{
    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    run(1);
    CHECK_INT(run_out_of(ACT_WAIT), 181);
    CHECK_INT(T->mode, ACT_SAVE);
    CHECK_INT(T->wait, 60);
}

TEST(tails_after_a_lost_race_retries_with_no_score)
{
    act_setup(STAGE_WINDY, CHARACTER_TAILS);
    race = RACE_LOST;
    run(181);
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "release:back release:act release:result end:5 kill");
    CHECK_PTR(killed, &shown);
    act_setup(STAGE_WINDY, CHARACTER_TAILS);
    race = RACE_RUNNING;
    run(182);
    CHECK(traced("end:5"));
    act_setup(STAGE_WINDY, CHARACTER_SONIC);
    race = RACE_LOST;
    run(182);
    CHECK(!traced("end:"));
    CHECK_INT(T->mode, ACT_SAVE);
}

static void act_to_save(int stage, int character_now)
{
    run(182);
    CHECK_INT(T->mode, ACT_SAVE);
    run(1);
    CHECK_INT(T->mode, ACT_BACK);
}

TEST(a_better_score_is_a_record)
{
    int index = save_stage_index(CHARACTER_SONIC, STAGE_TWINKLE);

    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    score = 500;
    saves[0].stage_scores[index] = 499;
    act_to_save(STAGE_TWINKLE, CHARACTER_SONIC);
    CHECK_INT(saves[0].stage_scores[index], 500);
    CHECK_FLOAT(T->record, 1.0F);
    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    score = 500;
    saves[0].stage_scores[index] = 500;
    T->record = 1.0F;
    act_to_save(STAGE_TWINKLE, CHARACTER_SONIC);
    CHECK_INT(saves[0].stage_scores[index], 500);
    CHECK_FLOAT(T->record, 0.0F);
    /* another slot's save */
    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    save_slot = 2;
    score = 7;
    act_to_save(STAGE_TWINKLE, CHARACTER_SONIC);
    CHECK_INT(saves[2].stage_scores[index], 7);
    CHECK_INT(saves[0].stage_scores[index], 0);
}

static void set_best(struct save_time *best, int minutes, int seconds,
                     int frames)
{
    best->minutes = minutes;
    best->seconds = seconds;
    best->frames = frames;
}

TEST(a_shorter_time_is_saved)
{
    int index = save_stage_index(CHARACTER_KNUCKLES, STAGE_RUIN);
    struct save_time *best;

    act_setup(STAGE_RUIN, CHARACTER_KNUCKLES);
    best = &saves[0].stage_times[index];
    set_best(best, 2, 0, 0);
    time_set(1, 59, 59);
    act_to_save(STAGE_RUIN, CHARACTER_KNUCKLES);
    CHECK_INT(best->minutes, 1);
    CHECK_INT(best->seconds, 59);
    CHECK_INT(best->frames, 59);
    act_setup(STAGE_RUIN, CHARACTER_KNUCKLES);
    best = &saves[0].stage_times[index];
    set_best(best, 2, 0, 0);
    time_set(2, 0, 0);
    act_to_save(STAGE_RUIN, CHARACTER_KNUCKLES);
    CHECK_INT(best->minutes, 2);
    CHECK_INT(best->seconds, 0);
    act_setup(STAGE_RUIN, CHARACTER_KNUCKLES);
    best = &saves[0].stage_times[index];
    set_best(best, 1, 0, 30);
    time_set(1, 0, 31);
    act_to_save(STAGE_RUIN, CHARACTER_KNUCKLES);
    CHECK_INT(best->frames, 30);
}

TEST(e102_saves_more_time_left)
{
    int index = save_stage_index(CHARACTER_E102, STAGE_BEACH);
    struct save_time *best;

    act_setup(STAGE_BEACH, CHARACTER_E102);
    best = &saves[0].stage_times[index];
    set_best(best, 1, 0, 0);
    time_set(1, 0, 1);
    act_to_save(STAGE_BEACH, CHARACTER_E102);
    CHECK_INT(best->frames, 1);
    act_setup(STAGE_BEACH, CHARACTER_E102);
    best = &saves[0].stage_times[index];
    set_best(best, 1, 0, 0);
    time_set(0, 59, 59);
    act_to_save(STAGE_BEACH, CHARACTER_E102);
    CHECK_INT(best->minutes, 1);
    CHECK_INT(best->seconds, 0);
}

TEST(bigs_time_isnt_saved_but_his_rings_are)
{
    int index = save_stage_index(CHARACTER_BIG, STAGE_ICECAP);
    struct save saved;

    act_setup(STAGE_ICECAP, CHARACTER_BIG);
    time_set(1, 2, 3);
    rings = 40;
    run(182);
    saved = saves[0];
    run(1);
    saved.stage_rings[index] = 40;
    saved.stage_scores[index] = score;
    CHECK(memcmp(&saved, &saves[0], sizeof saved) == 0);
}

TEST(more_rings_are_saved)
{
    int index = save_stage_index(CHARACTER_AMY, STAGE_TWINKLE);

    act_setup(STAGE_TWINKLE, CHARACTER_AMY);
    rings = 30;
    saves[0].stage_rings[index] = 29;
    act_to_save(STAGE_TWINKLE, CHARACTER_AMY);
    CHECK_INT(saves[0].stage_rings[index], 30);
    act_setup(STAGE_TWINKLE, CHARACTER_AMY);
    rings = 30;
    saves[0].stage_rings[index] = 31;
    act_to_save(STAGE_TWINKLE, CHARACTER_AMY);
    CHECK_INT(saves[0].stage_rings[index], 31);
}

TEST(neither_the_practice_nor_a_boss_saves)
{
    static const int stages[] = {STAGE_PRACTICE, STAGE_CHAOS0,
                                 STAGE_STATION_SQUARE};
    struct save blank;
    int i;

    memset(&blank, 0, sizeof blank);
    for (i = 0; i < 3; i++) {
        act_setup(stages[i], CHARACTER_SONIC);
        stage_act = STAGE_ACT(stages[i], 1);
        score = 100;
        rings = 10;
        time_set(0, 1, 0);
        act_to_save(stages[i], CHARACTER_SONIC);
        CHECK(memcmp(&blank, &saves[0], sizeof blank) == 0);
        CHECK_FLOAT(T->record, 0.0F);
    }
    /* the last action stage saves */
    act_setup(STAGE_ACTION_LAST, CHARACTER_SONIC);
    score = 100;
    act_to_save(STAGE_ACTION_LAST, CHARACTER_SONIC);
    CHECK(memcmp(&blank, &saves[0], sizeof blank) != 0);
}

static const char *const act_rows[] = {
    "spr:0@0,0*0,0/-1.15 ^0", "spr:1@0,0*0,0/-1.15 ^0",
    "spr:2@0,0*0,0/-1.15 ^0"};

TEST(an_acts_rows_show_one_by_one_20_steps_apart)
{
    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    rings = 34;
    bonus_points = 120;
    time_set(5, 7, 30);
    run(183);
    CHECK_INT(T->mode, ACT_BACK);
    trace[0] = '\0';
    run(1);
    CHECK(strncmp(trace, "const:-0.5,1,1,1 spr:0@0,0*0,0/-1.15 ^0 "
                         "spr:1@0,0*0,0/-1.15 ^0 spr:2@0,0*0,0/-1.15 ^0 "
                         "spr:3@0,0*0,0/-1.15 ^0 spr:4@0,0*0,0/-1.15 ^0 "
                         "spr:5@0,0*0,0/-1.15 ^0 const:0,0,0,0 "
                         "const:-1,1,1,1 spr:0@320,128*",
                  strlen("const:-0.5,1,1,1 spr:0@0,0*0,0/-1.15 ^0 "
                         "spr:1@0,0*0,0/-1.15 ^0 spr:2@0,0*0,0/-1.15 ^0 "
                         "spr:3@0,0*0,0/-1.15 ^0 spr:4@0,0*0,0/-1.15 ^0 "
                         "spr:5@0,0*0,0/-1.15 ^0 const:0,0,0,0 "
                         "const:-1,1,1,1 spr:0@320,128*")) == 0);
    CHECK(traced("spr:0@320,272*60,12/-1.5"));
    CHECK(traced("spr:0@320,384*60,0/-1.5"));
    CHECK_INT(count_traced("const:-1,1,1,1"), 3);
    CHECK(!traced("play:"));
    CHECK_INT(run_out_of(ACT_BACK), 60);
    CHECK_STR(strstr(trace, "play:") ? "tick" : "", "tick");
    CHECK(traced("play:5"));
    CHECK_INT(T->mode, ACT_TIME);
    CHECK_INT(T->wait, 20);
    /* the time row: the clock */
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:5@320,80*2,2/-1.1c"));
    CHECK(!traced("@320,140*"));
    CHECK_INT(run_out_of(ACT_TIME), 20);
    CHECK_INT(T->mode, ACT_RINGS);
    /* the rings */
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:4@512,140*2,2/-1.1c spr:3@480,140*2,2/-1.1c mat:0"));
    CHECK_INT(run_out_of(ACT_RINGS), 20);
    /* the points bonus */
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:0@512,212*2,2/-1.1c spr:2@480,212*2,2/-1.1c "
                 "spr:1@448,212*2,2/-1.1c mat:0"));
    CHECK(traced("@512,140*"));
    CHECK_INT(run_out_of(ACT_BONUS1), 20);
    trace[0] = '\0';
    run(1);
    CHECK(traced("@512,258*"));
    CHECK(!traced("@512,304*"));
    CHECK_INT(run_out_of(ACT_BONUS2), 20);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:0@512,304*2,2/-1.1c spr:4@480,304*2,2/-1.1c "
                 "spr:3@448,304*2,2/-1.1c mat:0"));
    CHECK(!traced("@512,368*"));
    CHECK_INT(run_out_of(ACT_BONUS3), 20);
    CHECK_INT(T->mode, ACT_COUNT);
    CHECK_INT(T->wait, 60);
    CHECK_FLOAT(T->score, 0.0F);
    trace[0] = '\0';
    run(1);
    CHECK(traced("@512,368*"));
    (void)act_rows;
}

TEST(bigs_rows_name_his_fish)
{
    act_setup(STAGE_TWINKLE, CHARACTER_BIG);
    run(183);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:6@0,0*0,0/-1.15 ^0"));
    CHECK(!traced("spr:3@0,0*0,0/-1.15 ^0"));
    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    run(183);
    trace[0] = '\0';
    run(1);
    CHECK(!traced("spr:6@0,0*0,0/-1.15 ^0"));
    CHECK(traced("spr:3@0,0*0,0/-1.15 ^0"));
}

TEST(bigs_fish_row_shows_his_fish)
{
    act_setup(STAGE_TWINKLE, CHARACTER_BIG);
    fishing_score = 100;
    run(183);
    run_out_of(ACT_BACK);
    run_out_of(ACT_TIME);
    run_out_of(ACT_RINGS);
    run_out_of(ACT_BONUS1);
    CHECK_INT(T->mode, ACT_BONUS2);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:0@512,258*2,2/-1.1c spr:0@480,258*2,2/-1.1c "
                 "spr:6@448,258*2,2/-1.1c mat:0"));
    run_out_of(ACT_BONUS2);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:6@448,258*"));
}

static void act_to_count(void)
{
    run(183);
    run_out_of(ACT_BACK);
    run_out_of(ACT_TIME);
    run_out_of(ACT_RINGS);
    run_out_of(ACT_BONUS1);
    run_out_of(ACT_BONUS2);
    run_out_of(ACT_BONUS3);
    CHECK_INT(T->mode, ACT_COUNT);
}

TEST(the_count_moves_46_83_and_7_a_step_then_the_rest)
{
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    bonus_points = 50;
    rings = 1;
    score = 100;
    time_set(8, 11, 0); /* a bonus of 90 */
    act_to_count();
    CHECK_FLOAT(T->total, 250.0F);
    trace[0] = '\0';
    run(1);
    CHECK_FLOAT(T->score, 46.0F);
    CHECK_FLOAT(T->bonus1, 4.0F);
    CHECK_FLOAT(T->total, 204.0F);
    run(1);
    CHECK_FLOAT(T->score, 50.0F);
    CHECK_FLOAT(T->bonus1, 0.0F);
    run(1);
    CHECK_FLOAT(T->score, 133.0F);
    CHECK_FLOAT(T->bonus2, 7.0F);
    run(1);
    CHECK_FLOAT(T->score, 140.0F);
    CHECK_FLOAT(T->bonus2, 0.0F);
    run(1);
    CHECK_FLOAT(T->score, 147.0F);
    CHECK_FLOAT(T->bonus3, 3.0F);
    run(1);
    CHECK_FLOAT(T->score, 150.0F);
    CHECK_FLOAT(T->total, 100.0F);
    CHECK_INT(T->mode, ACT_COUNT);
    run(1);
    CHECK_FLOAT(T->score, 250.0F);
    CHECK_FLOAT(T->total, 0.0F);
    CHECK_INT(T->mode, ACT_MISSION);
    CHECK_INT(T->wait, 60);
    /* the bottom row shows the count, and no beep sounds */
    CHECK(!traced("play:"));
    CHECK(traced("spr:0@512,368*2,2/-1.1c spr:5@480,368*2,2/-1.1c "
                 "spr:2@448,368*2,2/-1.1c mat:0"));
}

TEST(the_count_steps_whole_steps_and_ends_on_exact_ones)
{
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    bonus_points = 46;
    act_to_count();
    run(1);
    CHECK_FLOAT(T->bonus1, 0.0F);
    CHECK_FLOAT(T->score, 46.0F);
    CHECK_FLOAT(T->total, 0.0F);
    CHECK_INT(T->mode, ACT_COUNT);
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    time_set(8, 19, 0);
    rings = 1;
    act_to_count();
    CHECK_FLOAT(T->bonus2, 10.0F);
    run(1);
    CHECK_FLOAT(T->bonus2, 0.0F);
    CHECK_FLOAT(T->bonus3, 10.0F);
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    time_set(0, 0, 0);
    act_to_count();
    CHECK_FLOAT(T->bonus2, 5000.0F);
    run(1);
    CHECK_FLOAT(T->bonus2, 4917.0F);
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    rings = 1;
    act_to_count();
    run(1);
    CHECK_FLOAT(T->bonus3, 3.0F);
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    time_set(8, 19, 42);
    rings = 0;
    bonus_points = 0;
    score = 0;
    act_to_count();
    CHECK_FLOAT(T->total, 10.0F);
}

TEST(with_nothing_to_count_the_tally_waits_60_steps)
{
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    act_to_count();
    CHECK_INT(run_out_of(ACT_COUNT), 61);
    CHECK_INT(T->mode, ACT_MISSION);
    CHECK_INT(T->wait, 60);
}

TEST(a_skip_counts_the_rest_in_and_goes_to_the_mission)
{
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    bonus_points = 500;
    act_to_count();
    run(2);
    pad.on = PDD_DGT_ST;
    trace[0] = '\0';
    run(1);
    /* the mission's result takes the counted score's place */
    CHECK_INT(M->cleared, TRUE);
    CHECK_FLOAT(T->total, 0.0F);
    CHECK_INT(M->step, STEP_SHOW);
    CHECK(traced("card"));
}

TEST(each_skip_button_skips)
{
    static const Uint32 buttons[] = {PDD_DGT_TX, PDD_DGT_TY, PDD_DGT_ST,
                                     PDD_DGT_TA, PDD_DGT_TB};
    int i;

    for (i = 0; i < 5; i++) {
        act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
        run(183);
        CHECK_INT(T->mode, ACT_BACK);
        pad.on = buttons[i];
        run(1);
        CHECK_INT(T->mode, ACT_MISSION);
        CHECK_INT(M->step, STEP_SHOW);
    }
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    run(183);
    pad.on = PDD_DGT_KU | PDD_DGT_TC;
    run(1);
    CHECK_INT(T->mode, ACT_BACK);
}

TEST(a_skip_waits_for_the_records_and_more_than_10_steps)
{
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_INT(T->mode, ACT_WAIT);
    run(181);
    CHECK_INT(T->mode, ACT_SAVE);
    run(1);
    CHECK_INT(T->mode, ACT_BACK);
    run(1);
    CHECK_INT(T->mode, ACT_MISSION);
    /* a wait of 10 or less runs out on its own */
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    run(183);
    T->wait = 10;
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_INT(T->mode, ACT_BACK);
    T->wait = 11;
    run(1);
    CHECK_INT(T->mode, ACT_MISSION);
    /* from the mission on, a skip does nothing */
    act_setup(STAGE_CHAOS0, CHARACTER_KNUCKLES);
    run(183);
    T->mode = ACT_MISSION;
    T->wait = 50;
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_INT(T->mode, SCORE_WAIT);
    CHECK_INT(T->wait, 50);
}

TEST(a_boss_has_no_mission_and_ends_cleared)
{
    act_setup(STAGE_CHAOS0, CHARACTER_SONIC);
    act_to_count();
    run_out_of(ACT_COUNT);
    trace[0] = '\0';
    run(1);
    CHECK_INT(T->mode, SCORE_WAIT);
    CHECK_STR(trace, "");
    CHECK_INT(run_out_of(SCORE_WAIT), 61);
    CHECK_INT(T->mode, SCORE_END);
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace,
              "end:1 release:back release:act release:result kill");
    CHECK_PTR(killed, &shown);
}

/* ---- a mission ------------------------------------------------------------ */

static void to_mission(int stage, int character_now)
{
    act_setup(stage, character_now);
    act_to_count();
    run_out_of(ACT_COUNT);
    CHECK_INT(T->mode, ACT_MISSION);
    trace[0] = '\0';
}

TEST(an_act_shows_mission_c_till_won_then_b_then_a)
{
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    run(1);
    CHECK(tracedf("check:0,3,2 card play:%d set:0,3,2", VOICE_SONIC_CLEARED));
    CHECK_INT(count_traced(" "), 3);
    CHECK_INT(M->wait, MISSION_C);
    CHECK_INT(M->step, STEP_SHOW);
    CHECK_INT(M->cleared, TRUE);
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    won[MISSION_C] = TRUE;
    rings = 50;
    run(1);
    CHECK(tracedf("check:0,3,2 check:0,3,1 card play:%d set:0,3,1",
                  VOICE_SONIC_CLEARED));
    CHECK_INT(M->wait, MISSION_B);
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    won[MISSION_C] = won[MISSION_B] = TRUE;
    time_set(3, 0, 0);
    run(1);
    CHECK(tracedf("check:0,3,2 check:0,3,1 check:0,3,0 card play:%d",
                  VOICE_SONIC_FAILED));
    CHECK_INT(count_traced(" "), 4);
    CHECK_INT(M->wait, MISSION_A);
    CHECK_INT(M->cleared, FALSE);
}

TEST(with_every_mission_won_the_screen_ends_and_a_is_set_again)
{
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    won[MISSION_A] = won[MISSION_B] = won[MISSION_C] = TRUE;
    time_set(0, 30, 0);
    run(1);
    CHECK(tracedf("check:0,3,2 check:0,3,1 check:0,3,0 play:%d set:0,3,0",
                  VOICE_SONIC_CLEARED));
    CHECK_INT(M->wait, -1);
    CHECK_INT(M->step, STEP_END);
    run(1);
    CHECK_INT(T->mode, SCORE_WAIT);
    CHECK_INT(T->wait, 2);
    CHECK_INT(run_out_of(SCORE_WAIT), 3);
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace,
              "end:1 release:back release:act release:result kill");
}

TEST(a_record_has_its_voice_only_with_no_mission_shown)
{
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    T->record = 1.0F;
    run(1);
    CHECK(tracedf("play:%d", VOICE_SONIC_CLEARED));
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    won[MISSION_A] = won[MISSION_B] = won[MISSION_C] = TRUE;
    T->record = 1.0F;
    run(1);
    CHECK(tracedf("play:%d", VOICE_SONIC_RECORD));
    /* any record above 0 is one */
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    won[MISSION_A] = won[MISSION_B] = won[MISSION_C] = TRUE;
    T->record = 0.5F;
    time_set(9, 0, 0);
    run(1);
    CHECK(tracedf("play:%d", VOICE_SONIC_RECORD));
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    won[MISSION_A] = won[MISSION_B] = won[MISSION_C] = TRUE;
    T->record = -1.0F;
    time_set(9, 0, 0);
    run(1);
    CHECK(tracedf("play:%d", VOICE_SONIC_FAILED));
}

static void voices_of(int character_now, int stage, int record, int cleared,
                      int failed)
{
    to_mission(stage, character_now);
    won[MISSION_A] = won[MISSION_B] = won[MISSION_C] = TRUE;
    T->record = 1.0F;
    run(1);
    if (record) {
        CHECK(tracedf("play:%d", record));
    }
    CHECK_INT(count_traced("play:"), record != 0);
    to_mission(stage, character_now);
    run(1);
    if (cleared) {
        CHECK(tracedf("play:%d", cleared));
    }
    CHECK_INT(count_traced("play:"), cleared != 0);
    to_mission(stage, character_now);
    won[MISSION_C] = TRUE;
    rings = 0;
    hints_used = 1;
    biggest_fish = 0;
    run(1);
    if (failed) {
        CHECK(tracedf("play:%d", failed));
    }
    CHECK_INT(count_traced("play:"), failed != 0);
}

TEST(each_characters_voices)
{
    voices_of(CHARACTER_SONIC, STAGE_TWINKLE, VOICE_SONIC_RECORD,
              VOICE_SONIC_CLEARED, VOICE_SONIC_FAILED);
    voices_of(CHARACTER_TAILS, STAGE_TWINKLE, VOICE_TAILS_RECORD,
              VOICE_TAILS_CLEARED, VOICE_TAILS_FAILED);
    voices_of(CHARACTER_KNUCKLES, STAGE_TWINKLE, VOICE_KNUCKLES_RECORD,
              VOICE_KNUCKLES_CLEARED, VOICE_KNUCKLES_FAILED);
    voices_of(CHARACTER_AMY, STAGE_TWINKLE, VOICE_AMY_RECORD,
              VOICE_AMY_CLEARED, VOICE_AMY_FAILED);
    voices_of(CHARACTER_BIG, STAGE_TWINKLE, VOICE_BIG_RECORD,
              VOICE_BIG_CLEARED, VOICE_BIG_FAILED);
    voices_of(CHARACTER_E102, STAGE_TWINKLE, 0, 0, 0);
    voices_of(CHARACTER_EGGMAN, STAGE_TWINKLE, 0, 0, 0);
    voices_of(CHARACTER_TIKAL, STAGE_TWINKLE, 0, 0, 0);
}

TEST(the_voice_values)
{
#ifdef SA_US
    CHECK_INT(VOICE_SONIC_CLEARED, 1389);
    CHECK_INT(VOICE_BIG_FAILED, 1293);
#else
    CHECK_INT(VOICE_SONIC_CLEARED, 0x580);
    CHECK_INT(VOICE_BIG_FAILED, 0x512);
#endif
}

TEST(a_shown_mission_shows_150_steps_with_its_result)
{
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    won[MISSION_C] = TRUE;
    run(1);
    CHECK_INT(M->cleared, FALSE);
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace,
              "const:-0.5,1,1,1 spr:0@0,0*0,0/-1.15 ^0 "
              "spr:2@0,0*0,0/-1.15 ^0 spr:4@0,0*0,0/-1.15 ^0 "
              "const:0,0,0,0 const:-1,1,1,1 spr:0@320,240*40,28/-1.5 ^0 "
              "spr:1@496,368*1,1/-1.5 ^0 spr:1@144,368*1,1/-1.5 ^4000 "
              "spr:1@144,112*1,1/-1.5 ^8000 spr:1@496,112*1,1/-1.5 ^c000 "
              "spr:2@320,368*10,1/-1.5 ^0 spr:2@144,240*7,1/-1.5 ^4000 "
              "spr:2@320,112*10,1/-1.5 ^8000 spr:2@496,240*7,1/-1.5 ^c000 "
              "const:0,0,0,0");
    CHECK_INT(run_out_of_step(STEP_SHOW), 150);
    CHECK_INT(M->step, STEP_END);
    run(1);
    CHECK_INT(T->mode, SCORE_WAIT);
}

TEST(a_cleared_mission_shows_the_emblems_then_waits)
{
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    run(1);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:3@0,0*0,0/-1.15 ^0 spr:5@0,0*0,0/-1.15 ^0"));
    CHECK_INT(run_out_of_step(STEP_SHOW), 150);
    CHECK_INT(M->step, STEP_EMBLEM);
    CHECK_INT(M->timer, 0);
    CHECK(strstr(trace, "sdestroy count sreset") != NULL);
    trace[0] = '\0';
    CHECK_INT(run_out_of_step(STEP_EMBLEM), 31);
    CHECK_STR(trace, "");
    CHECK_INT(M->step, STEP_WAIT);
    CHECK_INT(run_out_of_step(STEP_WAIT), 61);
    CHECK_INT(M->step, STEP_END);
    CHECK_INT(M->timer, 0);
}

TEST(a_mission_step_past_the_last_ends_the_screen)
{
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    M->step = STEP_END + 1;
    run(1);
    CHECK_INT(T->mode, SCORE_END);
}

/* ---- the Hedgehog Hammer -------------------------------------------------- */

static void mole_setup(int hundreds, int fives, int score_now)
{
    shown_setup(STAGE_ACT(STAGE_PRACTICE, 0), CHARACTER_SONIC);
    mole_hits[KIND_100].points = 100;
    mole_hits[KIND_100].count = hundreds;
    mole_hits[KIND_500].points = 500;
    mole_hits[KIND_500].count = fives;
    score = score_now;
}

TEST(the_hammers_tally_starts_from_its_hits)
{
    mole_setup(3, 2, 1100);
    run(1);
    CHECK_FLOAT(T->bonus1, 300.0F);
    CHECK_FLOAT(T->bonus2, 1000.0F);
    CHECK_FLOAT(T->bonus3, 200.0F);
    CHECK_FLOAT(T->total, 1100.0F);
    CHECK_INT(T->mode, MOLE_WAIT);
    CHECK_INT(T->wait, 120);
    CHECK_STR(trace, "sdestroy load:SCORE_BACK load:SCORE_MOLE sreset vmu:1");
    /* more points than hits gave: the third is below 0 */
    mole_setup(1, 0, 150);
    run(1);
    CHECK_FLOAT(T->bonus3, -50.0F);
    CHECK_INT(run_out_of(MOLE_WAIT), 121);
    CHECK_INT(T->mode, MOLE_BACK);
    CHECK_INT(T->wait, 60);
}

static void mole_to_count(void)
{
    run(1);
    run_out_of(MOLE_WAIT);
    CHECK_INT(run_out_of(MOLE_BACK), 61);
    CHECK_INT(run_out_of(MOLE_BONUS1), 21);
    CHECK_INT(run_out_of(MOLE_BONUS2), 21);
    CHECK_INT(run_out_of(MOLE_BONUS3), 21);
    CHECK_INT(T->mode, MOLE_COUNT);
    CHECK_INT(T->wait, 180);
}

TEST(the_hammers_rows_show_one_by_one)
{
    mole_setup(3, 2, 1100);
    run(122);
    CHECK_INT(T->mode, MOLE_BACK);
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace,
              "const:-0.5,1,1,1 spr:0@0,0*0,0/-1.15 ^0 "
              "spr:1@0,0*0,0/-1.15 ^0 spr:2@0,0*0,0/-1.15 ^0 "
              "spr:3@0,0*0,0/-1.15 ^0 const:0,0,0,0 const:-1,1,1,1 "
              "spr:0@320,224*60,12/-1.5 ^0 spr:1@576,288*1,1/-1.5 ^0 "
              "spr:1@64,288*1,1/-1.5 ^4000 spr:1@64,160*1,1/-1.5 ^8000 "
              "spr:1@576,160*1,1/-1.5 ^c000 spr:2@320,288*15,1/-1.5 ^0 "
              "spr:2@64,224*3,1/-1.5 ^4000 spr:2@320,160*15,1/-1.5 ^8000 "
              "spr:2@576,224*3,1/-1.5 ^c000 const:0,0,0,0 const:-1,1,1,1 "
              "spr:0@320,336*60,0/-1.5 ^0 spr:1@576,352*1,1/-1.5 ^0 "
              "spr:1@64,352*1,1/-1.5 ^4000 spr:1@64,320*1,1/-1.5 ^8000 "
              "spr:1@576,320*1,1/-1.5 ^c000 spr:2@320,352*15,1/-1.5 ^0 "
              "spr:2@64,336*0,1/-1.5 ^4000 spr:2@320,320*15,1/-1.5 ^8000 "
              "spr:2@576,336*0,1/-1.5 ^c000 const:0,0,0,0");
    run_out_of(MOLE_BACK);
    CHECK(traced("play:5"));
    trace[0] = '\0';
    run(1);
    CHECK(traced("mat:1,1,1,1 spr:0@512,160*2,2/-1.1c spr:0@480,160*2,2/"
                 "-1.1c spr:3@448,160*2,2/-1.1c mat:0,0,0,0"));
    run_out_of(MOLE_BONUS1);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:1@416,208*"));
    run_out_of(MOLE_BONUS2);
    trace[0] = '\0';
    run(1);
    /* the third row is red, and the next white again */
    CHECK(traced("mat:1,1,0,0 spr:0@512,256*2,2/-1.1c spr:0@480,256*2,2/"
                 "-1.1c spr:2@448,256*2,2/-1.1c mat:0,0,0,0"));
    CHECK_INT(score_number.color, 0xffffffff);
    run_out_of(MOLE_BONUS3);
    trace[0] = '\0';
    run(1);
    CHECK(traced("@512,320*"));
}

TEST(the_hammers_count_takes_the_eggman_hits_back)
{
    mole_setup(2, 0, 150);
    mole_to_count();
    run(4);
    CHECK_FLOAT(T->bonus1, 16.0F);
    CHECK_FLOAT(T->score, 184.0F);
    CHECK_FLOAT(T->total, -34.0F);
    CHECK_INT(T->mode, MOLE_COUNT);
    run(1);
    CHECK_FLOAT(T->bonus1, 0.0F);
    CHECK_FLOAT(T->score, 200.0F);
    run(1);
    CHECK_FLOAT(T->bonus3, 4.0F);
    CHECK_FLOAT(T->score, 154.0F);
    run(1);
    CHECK_FLOAT(T->bonus3, 0.0F);
    CHECK_FLOAT(T->score, 150.0F);
    CHECK_FLOAT(T->total, 0.0F);
    trace[0] = '\0';
    CHECK_INT(run_out_of(MOLE_COUNT), 181);
    CHECK_INT(T->mode, MOLE_MISSION);
    CHECK_INT(M->step, STEP_INIT);
    CHECK_INT(T->wait, 60);
    CHECK(!traced("play:"));
}

TEST(the_hammers_count_moves_the_500s_after_the_100s)
{
    mole_setup(0, 1, 500);
    mole_to_count();
    run(10);
    CHECK_FLOAT(T->bonus2, 40.0F);
    CHECK_FLOAT(T->score, 460.0F);
    run(1);
    CHECK_FLOAT(T->bonus2, 0.0F);
    CHECK_FLOAT(T->score, 500.0F);
    run(1);
    CHECK_INT(T->mode, MOLE_COUNT);
    CHECK_INT(T->wait, 179);
}

TEST(the_hammers_count_with_a_third_left_runs_on)
{
    /* the score is 0 but a negative third keeps the count going: it adds
     * the points back to total */
    mole_setup(1, 0, 0);
    mole_to_count();
    CHECK_FLOAT(T->bonus3, 100.0F);
    run(3);
    CHECK_FLOAT(T->bonus1, 0.0F);
    CHECK_FLOAT(T->score, 100.0F);
    CHECK_FLOAT(T->total, -100.0F);
    run(1);
    CHECK_FLOAT(T->bonus3, 54.0F);
    run(2);
    CHECK_FLOAT(T->bonus3, 0.0F);
    CHECK_FLOAT(T->score, 0.0F);
    CHECK_FLOAT(T->total, 0.0F);
    /* with nothing in total or the third, the count waits */
    mole_setup(0, 0, 0);
    mole_to_count();
    run(1);
    CHECK_INT(T->wait, 179);
}

TEST(the_hammers_count_ends_with_all_bonuses_gone)
{
    /* total above 0 with no bonus left: a step moves to the mission */
    mole_setup(0, 0, 0);
    mole_to_count();
    T->total = 10.0F;
    run(1);
    CHECK_INT(T->mode, MOLE_MISSION);
    CHECK_INT(T->wait, 60);
    CHECK_FLOAT(T->total, 10.0F);
}

TEST(a_skip_on_the_hammers_screen_counts_all_in)
{
    mole_setup(3, 2, 1100);
    run(1);
    run_out_of(MOLE_WAIT);
    pad.on = PDD_DGT_TA;
    trace[0] = '\0';
    run(1);
    CHECK_INT(T->mode, MOLE_MISSION);
    /* the mission runs in the same step, and its work shares the tally's:
     * the mission shown takes the wait's place, and its result the
     * score's */
    CHECK_INT(M->wait, MISSION_B);
    CHECK_INT(M->cleared, TRUE);
    CHECK_INT(M->step, STEP_SHOW);
    /* none while it waits */
    mole_setup(3, 2, 1100);
    run(1);
    pad.on = PDD_DGT_TA;
    run(1);
    CHECK_INT(T->mode, MOLE_WAIT);
}

TEST(the_hammers_missions_stop_at_b_with_no_voice)
{
    mole_setup(0, 0, 3000);
    mole_to_count();
    run_out_of(MOLE_COUNT);
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "check:0,0,1 card set:0,0,1");
    CHECK_INT(M->wait, MISSION_B);
    /* its result shows at once */
    run(1);
    CHECK_INT(M->step, STEP_EMBLEM);
    mole_setup(0, 0, 3000);
    mole_to_count();
    run_out_of(MOLE_COUNT);
    won[MISSION_B] = TRUE;
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "check:0,0,1 check:0,0,0 card set:0,0,0");
    mole_setup(0, 0, 2999);
    mole_to_count();
    run_out_of(MOLE_COUNT);
    won[MISSION_B] = TRUE;
    run(2);
    CHECK_INT(M->step, STEP_END);
    run(1);
    CHECK_INT(run_out_of(SCORE_WAIT), 3);
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "mdone release:back release:mole kill");
}

/* ---- a board -------------------------------------------------------------- */

static void board_setup(int stage, int act, int character_now)
{
    shown_setup(STAGE_ACT(stage, act), character_now);
    game_mode = GAME_MODE_TRIAL;
    menu_state.trial[0] = MENU_TRIAL_MINI_GAME;
    time_set(99, 0, 0);
}

TEST(a_boards_tally_starts_from_its_score_time_and_rings)
{
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_SONIC);
    score = 1000;
    rings = 5;
    time_set(2, 0, 0);
    run(1);
    CHECK_FLOAT(T->bonus1, 1000.0F);
    CHECK_FLOAT(T->bonus2, 3800.0F);
    CHECK_FLOAT(T->bonus3, 50.0F);
    CHECK_FLOAT(T->total, 4850.0F);
    CHECK_INT(score, 4850);
    CHECK_INT(T->mode, BOARD_BACK);
    CHECK_INT(T->wait, 60);
    CHECK_STR(trace, "sunaboard sdestroy load:SCORE_BACK load:SCORE_BOARD "
                     "load:SCORE_RESULT sreset vmu:1");
    CHECK_FLOAT(T->record, 0.0F);
    board_setup(STAGE_ICECAP, 2, CHARACTER_SONIC);
    rank = 0;
    run(1);
    CHECK(strncmp(trace, "icecap ", 7) == 0);
    CHECK_FLOAT(T->record, 1.0F);
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_SONIC);
    rank = 1;
    run(1);
    CHECK_FLOAT(T->record, 0.0F);
}

TEST(a_boards_rows_and_count)
{
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_SONIC);
    score = 100;
    rings = 1;
    time_set(8, 19, 0);
    run(1);
    trace[0] = '\0';
    run(1);
    CHECK(traced("const:-0.5,1,1,1 spr:0@0,0*0,0/-1.15 ^0 "
                 "spr:1@0,0*0,0/-1.15 ^0 spr:2@0,0*0,0/-1.15 ^0 "
                 "spr:3@0,0*0,0/-1.15 ^0 const:0,0,0,0 const:-1,1,1,1 "
                 "spr:0@320,224*60,12/-1.5"));
    CHECK(traced("spr:0@320,336*60,0/-1.5"));
    CHECK_INT(run_out_of(BOARD_BACK), 60);
    CHECK(traced("play:5"));
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:0@512,160*2,2/-1.1c spr:0@480,160*2,2/-1.1c "
                 "spr:1@448,160*2,2/-1.1c mat:0"));
    CHECK_INT(run_out_of(BOARD_BONUS1), 20);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:0@512,208*2,2/-1.1c spr:1@480,208*2,2/-1.1c mat:0"));
    CHECK_INT(run_out_of(BOARD_BONUS2), 20);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:0@512,256*2,2/-1.1c spr:1@480,256*2,2/-1.1c mat:0"));
    CHECK_INT(run_out_of(BOARD_BONUS3), 20);
    CHECK_INT(T->mode, BOARD_COUNT);
    CHECK_INT(T->wait, 180);
    trace[0] = '\0';
    run(1);
    CHECK_FLOAT(T->score, 46.0F);
    CHECK(traced("spr:6@512,320*2,2/-1.1c spr:4@480,320*2,2/-1.1c mat:0"));
    run(2);
    CHECK_FLOAT(T->score, 100.0F);
    CHECK_FLOAT(T->bonus1, 0.0F);
    run(1);
    CHECK_FLOAT(T->score, 110.0F);
    CHECK_FLOAT(T->bonus2, 0.0F);
    run(1);
    CHECK_FLOAT(T->score, 117.0F);
    run(1);
    CHECK_FLOAT(T->score, 120.0F);
    CHECK_FLOAT(T->total, 0.0F);
    CHECK(!traced("play:"));
    CHECK_INT(run_out_of(BOARD_COUNT), 181);
    CHECK_INT(T->mode, BOARD_MISSION);
    CHECK_INT(T->wait, 60);
}

TEST(a_boards_count_past_its_bonuses_goes_to_a_mission_it_lacks)
{
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_SONIC);
    run(1);
    run_out_of(BOARD_BACK);
    run_out_of(BOARD_BONUS1);
    run_out_of(BOARD_BONUS2);
    run_out_of(BOARD_BONUS3);
    T->total = 5.0F;
    run(1);
    CHECK_INT(T->mode, ACT_MISSION);
    CHECK_INT(T->wait, 60);
    /* which a board's step doesn't run */
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "");
    CHECK_INT(T->mode, ACT_MISSION);
}

TEST(ice_caps_board_ends_without_missions)
{
    board_setup(STAGE_ICECAP, 2, CHARACTER_SONIC);
    run(1);
    run_out_of(BOARD_BACK);
    run_out_of(BOARD_BONUS1);
    run_out_of(BOARD_BONUS2);
    run_out_of(BOARD_BONUS3);
    run_out_of(BOARD_COUNT);
    CHECK_INT(T->mode, SCORE_WAIT);
    CHECK_INT(run_out_of(SCORE_WAIT), 61);
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "end:1 release:back release:board release:result kill");
}

TEST(a_skip_on_a_board_leaves_its_bottom_row_at_0)
{
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_SONIC);
    score = 300;
    run(1);
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_FLOAT(T->score, 300.0F);
    CHECK_FLOAT(T->total, 0.0F);
    CHECK_INT(T->wait, 9);
    CHECK_INT(T->mode, BOARD_BACK);
    pad.on = 0;
    run_out_of(BOARD_BACK);
    run_out_of(BOARD_BONUS1);
    run_out_of(BOARD_BONUS2);
    run_out_of(BOARD_BONUS3);
    CHECK_FLOAT(T->score, 0.0F);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:0@512,320*2,2/-1.1c mat:0"));
    /* none at its start */
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_SONIC);
    score = 300;
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_INT(T->wait, 60);
}

TEST(tails_board_race_lost_misses)
{
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_TAILS);
    run(1);
    T->mode = SCORE_END;
    race = RACE_LOST;
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "end:2 release:back release:board release:result kill");
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_TAILS);
    run(1);
    T->mode = SCORE_END;
    trace[0] = '\0';
    run(1);
    CHECK(strncmp(trace, "end:1 ", 6) == 0);
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_SONIC);
    run(1);
    T->mode = SCORE_END;
    race = RACE_LOST;
    trace[0] = '\0';
    run(1);
    CHECK(strncmp(trace, "end:1 ", 6) == 0);
}

static Bool board_mission(int character_now, int mission, int score_now)
{
    score = score_now;
    return mission_check_board(character_now, mission);
}

TEST(a_boards_missions)
{
    CHECK(board_mission(CHARACTER_SONIC, MISSION_A, 10000));
    CHECK(!board_mission(CHARACTER_SONIC, MISSION_A, 9999));
    CHECK(board_mission(CHARACTER_TAILS, MISSION_A, 10000));
    CHECK(board_mission(CHARACTER_TAILS, MISSION_B, -5));
    CHECK(!board_mission(CHARACTER_SONIC, MISSION_C, 99999999));
    CHECK(!board_mission(CHARACTER_KNUCKLES, MISSION_B, 0));
    CHECK(!board_mission(CHARACTER_EGGMAN, MISSION_A, 10000));
    CHECK(!board_mission(CHARACTER_BIG, MISSION_A, 10000));
}

TEST(the_minigame_missions_go_to_the_board_or_the_cart)
{
    game_mode = GAME_MODE_TRIAL;
    score = 10000;
    CHECK(mission_check(CHARACTER_SONIC, STAGE_ICECAP, MISSION_A));
    score = 9999;
    CHECK(!mission_check(CHARACTER_SONIC, STAGE_ICECAP, MISSION_A));
    CHECK(!mission_check(CHARACTER_KNUCKLES, STAGE_ICECAP, MISSION_C));
    CHECK(mission_check(CHARACTER_SONIC, STAGE_SUNABOARD, MISSION_B));
    CHECK(!mission_check(CHARACTER_SONIC, STAGE_SUNABOARD, MISSION_C));
    game_mode = 0;
    score = 9000;
    CHECK(mission_check(CHARACTER_KNUCKLES, STAGE_ICECAP, MISSION_A));
    CHECK(!mission_check(CHARACTER_SONIC, STAGE_SUNABOARD, MISSION_A));
    score = 10000;
    CHECK(mission_check(CHARACTER_SONIC, STAGE_SUNABOARD, MISSION_A));
    /* past C every mission needs 999999 */
    score = 999999;
    CHECK(mission_check(CHARACTER_SONIC, STAGE_BEACH, 3));
    CHECK(mission_check(CHARACTER_SONIC, STAGE_BEACH, -1));
    run_time.minutes = 10;
    CHECK(mission_check(CHARACTER_SONIC, STAGE_CART, MISSION_A));
    run_time.hundredths = 1;
    CHECK(!mission_check(CHARACTER_SONIC, STAGE_CART, MISSION_A));
}

TEST(sand_hills_missions_have_their_voice)
{
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_TAILS);
    score = 20000;
    run(1);
    run_out_of(BOARD_BACK);
    run_out_of(BOARD_BONUS1);
    run_out_of(BOARD_BONUS2);
    run_out_of(BOARD_BONUS3);
    run_out_of(BOARD_COUNT);
    trace[0] = '\0';
    run(1);
    CHECK(tracedf("check:2,38,1 card play:%d set:2,38,1", VOICE_TAILS_CLEARED));
    CHECK_INT(M->wait, MISSION_B);
    (void)VOICE_TAILS_CLEARED;
}

/* ---- Sky Chase -------------------------------------------------------------- */

static void shoot_setup(int stage, int character_now)
{
    shown_setup(STAGE_ACT(stage, 0), character_now);
}

TEST(sky_chases_score_takes_its_place_among_the_best)
{
    struct save_scores *best;

    shoot_setup(STAGE_SHOOTING1, CHARACTER_SONIC);
    best = &saves[0].shooting1_scores[0];
    best->score[0] = 500;
    best->score[1] = 300;
    best->score[2] = 100;
    score = 400;
    shoot_hit_rate = 87.0F;
    run(1);
    CHECK_INT(best->score[0], 500);
    CHECK_INT(best->score[1], 400);
    CHECK_INT(best->score[2], 300);
    CHECK_FLOAT(T->bonus1, 400.0F);
    CHECK_FLOAT(T->bonus2, 87.0F);
    CHECK_INT(T->mode, SHOOT_BACK);
    CHECK_INT(T->wait, 60);
    CHECK_STR(trace, "vmu:1 sdestroy load:SCORE_BACK load:SCORE_SHOOT sreset");
    shoot_setup(STAGE_SHOOTING1, CHARACTER_SONIC);
    best = &saves[0].shooting1_scores[0];
    best->score[0] = 500;
    best->score[1] = 300;
    best->score[2] = 100;
    score = 600;
    run(1);
    CHECK_INT(best->score[0], 600);
    CHECK_INT(best->score[1], 500);
    CHECK_INT(best->score[2], 300);
    /* a tie, and a lower score, leave the best as they were */
    shoot_setup(STAGE_SHOOTING1, CHARACTER_SONIC);
    best = &saves[0].shooting1_scores[0];
    best->score[0] = 500;
    best->score[1] = 300;
    best->score[2] = 100;
    score = 100;
    run(1);
    CHECK_INT(best->score[0], 500);
    CHECK_INT(best->score[1], 300);
    CHECK_INT(best->score[2], 100);
}

TEST(tails_scores_are_his_own_and_the_second_act_has_its_own)
{
    shoot_setup(STAGE_SHOOTING2, CHARACTER_TAILS);
    score = 70;
    run(1);
    CHECK_INT(saves[0].shooting2_scores[1].score[0], 70);
    CHECK_INT(saves[0].shooting1_scores[1].score[0], 0);
    CHECK_INT(saves[0].shooting2_scores[0].score[0], 0);
    shoot_setup(STAGE_SHOOTING1, CHARACTER_TAILS);
    score = 70;
    save_slot = 1;
    run(1);
    CHECK_INT(saves[1].shooting1_scores[1].score[0], 70);
}

TEST(sky_chases_rows)
{
    shoot_setup(STAGE_SHOOTING1, CHARACTER_SONIC);
    score = 1234;
    shoot_hit_rate = 56.0F;
    run(1);
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace,
              "const:-0.5,1,1,1 spr:0@0,0*0,0/-1.15 ^0 "
              "spr:1@0,0*0,0/-1.15 ^0 spr:2@0,0*0,0/-1.15 ^0 "
              "const:0,0,0,0 const:-1,1,1,1 spr:0@320,224*60,16/-1.5 ^0 "
              "spr:1@576,304*1,1/-1.5 ^0 spr:1@64,304*1,1/-1.5 ^4000 "
              "spr:1@64,144*1,1/-1.5 ^8000 spr:1@576,144*1,1/-1.5 ^c000 "
              "spr:2@320,304*15,1/-1.5 ^0 spr:2@64,224*4,1/-1.5 ^4000 "
              "spr:2@320,144*15,1/-1.5 ^8000 spr:2@576,224*4,1/-1.5 ^c000 "
              "const:0,0,0,0");
    CHECK_INT(run_out_of(SHOOT_BACK), 60);
    CHECK(traced("play:5"));
    CHECK_INT(T->wait, 20);
    trace[0] = '\0';
    run(1);
    CHECK(traced("mat:1,1,1,1 spr:4@480,176*2,2/-1.1c spr:3@448,176*2,2/"
                 "-1.1c spr:2@416,176*2,2/-1.1c spr:1@384,176*2,2/-1.1c "
                 "mat:0,0,0,0"));
    CHECK_INT(run_out_of(SHOOT_SCORE), 20);
    CHECK(traced("play:5"));
    CHECK_INT(T->mode, SHOOT_RATE);
    CHECK_INT(T->wait, 180);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:6@448,256*2,2/-1.1c spr:5@416,256*2,2/-1.1c mat:0"));
    CHECK_INT(run_out_of(SHOOT_RATE), 180);
    CHECK_INT(T->mode, SHOOT_MISSION);
    CHECK_INT(T->wait, 60);
    CHECK_INT(M->step, STEP_INIT);
}

TEST(sky_chases_numbers_hold_to_their_places)
{
    shoot_setup(STAGE_SHOOTING1, CHARACTER_SONIC);
    score = 123456;
    shoot_hit_rate = 150.0F;
    run(1);
    run_out_of(SHOOT_BACK);
    run_out_of(SHOOT_SCORE);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:9@480,176*2,2/-1.1c spr:9@448,176*"));
    CHECK(traced("spr:0@448,256*2,2/-1.1c spr:0@416,256*2,2/-1.1c "
                 "spr:1@384,256*2,2/-1.1c mat:0"));
}

TEST(a_skip_on_sky_chase_cuts_the_wait)
{
    shoot_setup(STAGE_SHOOTING1, CHARACTER_SONIC);
    run(1);
    run_out_of(SHOOT_BACK);
    run_out_of(SHOOT_SCORE);
    pad.on = PDD_DGT_TB;
    run(1);
    CHECK_INT(T->mode, SHOOT_RATE);
    CHECK_INT(T->wait, 9);
    pad.on = 0;
    CHECK_INT(run_out_of(SHOOT_RATE), 10);
    /* not at its start */
    shoot_setup(STAGE_SHOOTING1, CHARACTER_SONIC);
    pad.on = PDD_DGT_TB;
    run(1);
    CHECK_INT(T->wait, 60);
    run(1);
    CHECK_INT(T->wait, 9);
}

TEST(sky_chase_ends_cleared_and_only_its_second_act_has_voices)
{
    shoot_setup(STAGE_SHOOTING1, CHARACTER_SONIC);
    score = 8000;
    run(1);
    T->mode = SHOOT_MISSION;
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "check:0,36,1 card set:0,36,1");
    shoot_setup(STAGE_SHOOTING2, CHARACTER_SONIC);
    run(1);
    T->mode = SHOOT_MISSION;
    trace[0] = '\0';
    run(1);
    CHECK(tracedf("check:0,37,1 card play:%d set:0,37,1", VOICE_SONIC_CLEARED));
    T->mode = SCORE_END;
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "end:1 release:back release:shoot kill");
    T->mode = SCORE_WAIT;
    T->wait = 1;
    run(1);
    CHECK_INT(T->mode, SCORE_WAIT);
    run(1);
    CHECK_INT(T->mode, SCORE_END);
}

/* ---- the cart ---------------------------------------------------------------- */

static void cart_setup(int act, int character_now)
{
    shown_setup(STAGE_ACT(STAGE_CART, act), character_now);
}

TEST(the_carts_screen_waits_then_records)
{
    cart_setup(0, CHARACTER_SONIC);
    run(1);
    CHECK_STR(trace, "sdestroy load:SCORE_BACK load:SCORE_CART sreset vmu:1");
    CHECK_INT(T->mode, CART_WAIT);
    CHECK_INT(T->wait, 120);
    CHECK_INT(run_out_of(CART_WAIT), 121);
    CHECK_INT(T->mode, CART_SAVE);
    CHECK_INT(T->wait, 60);
    T->record = 0.5F;
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "record");
    CHECK_FLOAT(T->record, 0.0F);
    CHECK_INT(T->mode, CART_BACK);
    cart_setup(0, CHARACTER_SONIC);
    rank = 0;
    run(122);
    run(1);
    CHECK_FLOAT(T->record, 1.0F);
}

TEST(the_carts_rows)
{
    cart_setup(0, CHARACTER_SONIC);
    laps[0].minutes = 1;
    laps[0].seconds = 2;
    laps[0].hundredths = 3;
    laps[1].minutes = 4;
    laps[2].seconds = 5;
    run_time.minutes = 6;
    run_time.seconds = 7;
    run_time.hundredths = 8;
    run(123);
    CHECK_INT(T->mode, CART_BACK);
    trace[0] = '\0';
    run(1);
    CHECK(traced("const:-0.5,1,1,1 spr:0@0,0*0,0/-1.15 ^0 "
                 "spr:1@0,0*0,0/-1.15 ^0 spr:2@0,0*0,0/-1.15 ^0 "
                 "spr:3@0,0*0,0/-1.15 ^0 const:0,0,0,0 const:-1,1,1,1 "
                 "spr:0@320,224*60,12/-1.5"));
    CHECK(!traced("mat:"));
    CHECK_INT(run_out_of(CART_BACK), 60);
    CHECK(traced("play:5"));
    CHECK_INT(T->wait, 30);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:1@320,160*2,2/-1.1c mat:0"));
    CHECK(traced("spr:2@416,160*2,2/-1.1c spr:0@384,160*"));
    CHECK(traced("spr:3@512,160*2,2/-1.1c spr:0@480,160*"));
    CHECK_INT(run_out_of(CART_LAP1), 30);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:4@320,208*"));
    CHECK_INT(run_out_of(CART_LAP2), 30);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:5@416,256*"));
    CHECK_INT(run_out_of(CART_LAP3), 30);
    CHECK_INT(T->mode, CART_TIME);
    CHECK_INT(T->wait, 180);
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:6@320,320*2,2/-1.1c mat:0"));
    CHECK(traced("spr:7@416,320*"));
    CHECK(traced("spr:8@512,320*"));
    CHECK_INT(run_out_of(CART_TIME), 180);
    CHECK_INT(T->mode, CART_MISSION);
    CHECK_INT(T->wait, 10);
}

TEST(the_carts_other_acts_skip_the_missions_and_wait_counting_up)
{
    cart_setup(3, CHARACTER_SONIC);
    run(124);
    run_out_of(CART_BACK);
    run_out_of(CART_LAP1);
    run_out_of(CART_LAP2);
    run_out_of(CART_LAP3);
    run_out_of(CART_TIME);
    CHECK_INT(T->mode, SCORE_WAIT);
    CHECK_INT(T->wait, 10);
    trace[0] = '\0';
    CHECK_INT(run_out_of(SCORE_WAIT), 22);
    CHECK_INT(T->wait, 32);
    CHECK_STR(trace, "cdone");
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "release:back release:cart kill");
}

TEST(a_skip_on_the_cart_goes_on_by_its_act)
{
    cart_setup(0, CHARACTER_SONIC);
    run(123);
    pad.on = PDD_DGT_ST;
    trace[0] = '\0';
    run(1);
    CHECK_INT(T->mode, CART_MISSION);
    CHECK_INT(M->step, STEP_SHOW);
    cart_setup(5, CHARACTER_SONIC);
    run(123);
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_INT(T->mode, SCORE_WAIT);
    CHECK_INT(T->wait, 11);
    /* not before the record */
    cart_setup(0, CHARACTER_SONIC);
    run(1);
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_INT(T->mode, CART_WAIT);
    T->wait = 0;
    run(1);
    CHECK_INT(T->mode, CART_SAVE);
    run(1);
    CHECK_INT(T->mode, CART_BACK);
    /* nor once the mission runs */
    cart_setup(0, CHARACTER_SONIC);
    run(123);
    T->mode = CART_MISSION;
    T->wait = 50;
    M->step = STEP_WAIT;
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_INT(T->mode, CART_MISSION);
}

TEST(the_carts_missions_have_no_voice)
{
    cart_setup(0, CHARACTER_AMY);
    run(123);
    T->mode = CART_MISSION;
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "check:5,35,1 card set:5,35,1");
    run(1);
    CHECK_INT(M->step, STEP_EMBLEM);
    run_out_of_step(STEP_EMBLEM);
    run_out_of_step(STEP_WAIT);
    run(1);
    CHECK_INT(T->mode, SCORE_WAIT);
    CHECK_INT(T->wait, 2);
    trace[0] = '\0';
    CHECK_INT(run_out_of(SCORE_WAIT), 30);
    CHECK_STR(trace, "cdone");
}

static Bool cart_mission(int character_now, int mission, int minutes,
                         int seconds, int hundredths)
{
    run_time.minutes = minutes;
    run_time.seconds = seconds;
    run_time.hundredths = hundredths;
    return mission_check_cart(character_now, mission);
}

TEST(the_carts_mission_a_is_ten_minutes_or_less)
{
    static const int characters[] = {CHARACTER_SONIC, CHARACTER_TAILS,
                                     CHARACTER_KNUCKLES, CHARACTER_AMY,
                                     CHARACTER_E102, CHARACTER_BIG};
    int i;

    for (i = 0; i < 6; i++) {
        CHECK(cart_mission(characters[i], MISSION_A, 10, 0, 0));
        CHECK(cart_mission(characters[i], MISSION_A, 9, 59, 99));
        CHECK(!cart_mission(characters[i], MISSION_A, 10, 0, 1));
        CHECK(cart_mission(characters[i], MISSION_A, 9, 60, 0));
        CHECK(!cart_mission(characters[i], MISSION_A, 9, 60, 1));
        CHECK(cart_mission(characters[i], MISSION_B, 99, 0, 0));
        CHECK(!cart_mission(characters[i], MISSION_C, 0, 0, 0));
    }
    CHECK(!cart_mission(CHARACTER_EGGMAN, MISSION_B, 0, 0, 0));
    CHECK(!cart_mission(CHARACTER_TIKAL, MISSION_A, 0, 0, 0));
    /* the seconds count 100 hundredths each */
    CHECK(cart_mission(CHARACTER_SONIC, MISSION_A, 0, 0, 99));
    CHECK(cart_mission(CHARACTER_SONIC, MISSION_A, 0, 120, 0));
}

/* ---- the boss trial -------------------------------------------------------- */

static void trial_setup(int character_now)
{
    shown_setup(STAGE_ACT(STAGE_CHAOS0, 0), character_now);
    game_mode = GAME_MODE_TRIAL;
}

TEST(a_bosss_time_is_kept_and_counted)
{
    trial_setup(CHARACTER_SONIC);
    time_set(1, 2, 3);
    run(1);
    CHECK_INT(trial_count, 1);
    CHECK_INT(trial_times[0].minutes, 1);
    CHECK_INT(trial_times[0].seconds, 2);
    CHECK_INT(trial_times[0].frames, 3);
    CHECK_INT(TR->character, CHARACTER_SONIC);
    CHECK_INT(TR->mode, TRIAL_WAIT);
    CHECK_INT(TR->wait, 180);
    CHECK_STR(trace, "vmu:1 sdestroy load:SCORE_BACK load:SCORE_BOSS sreset");
    trial_setup(CHARACTER_SONIC);
    trial_count = 3;
    time_set(4, 5, 6);
    run(1);
    CHECK_INT(trial_count, 4);
    CHECK_INT(trial_times[3].minutes, 4);
    CHECK_INT(trial_times[0].minutes, 0);
}

TEST(before_the_last_boss_the_screen_ends)
{
    static const struct {
        int character;
        int bosses;
    } characters[] = {{CHARACTER_SONIC, 5},    {CHARACTER_TAILS, 3},
                      {CHARACTER_KNUCKLES, 3}, {CHARACTER_E102, 2},
                      {CHARACTER_AMY, 1},      {CHARACTER_BIG, 1},
                      {CHARACTER_EGGMAN, 0},   {CHARACTER_TIKAL, 0}};
    int i;

    for (i = 0; i < 8; i++) {
        trial_setup(characters[i].character);
        trial_count = characters[i].bosses - 2;
        run(1);
        if (characters[i].bosses > 0) {
            CHECK_INT(run_out_of(TRIAL_WAIT), 181);
            CHECK_INT(TR->mode, SCORE_END);
            trace[0] = '\0';
            run(1);
            CHECK_STR(trace,
                      "release:back release:boss end:1 kill");
        }
        trial_setup(characters[i].character);
        trial_count = characters[i].bosses - 1;
        run(1);
        trace[0] = '\0';
        CHECK_INT(run_out_of(TRIAL_WAIT), 181);
        CHECK_INT(TR->mode, TRIAL_SAVE);
        CHECK_INT(TR->wait, 60);
        CHECK(tracedf("music:%d", MUSIC_RNDCLEAR));
    }
}

static void trial_to_save(int character_now, int bosses)
{
    trial_setup(character_now);
    trial_count = bosses - 1;
    run(1);
    run_out_of(TRIAL_WAIT);
    CHECK_INT(TR->mode, TRIAL_SAVE);
}

TEST(the_trials_total_sums_every_bosss_time)
{
    int expected;

    trial_setup(CHARACTER_SONIC);
    trial_times[0].minutes = 1;
    trial_times[1].seconds = 30;
    trial_times[2].frames = 59;
    trial_times[3].frames = 59;
    trial_count = 4;
    time_set(0, 0, 1);
    run(1);
    run_out_of(TRIAL_WAIT);
    run(1);
    CHECK_INT(TR->mode, TRIAL_BOSSES);
    CHECK_INT(TR->wait, 60);
#ifdef SA_US
    /* each time's hundredths as shown: 98, 98 and 1, 197 in all; 97 of
     * them, as frames, round up from 58.2 */
    expected = (3600 + 1800 + 119) / 60 * 60 + (int)ceilf(97 * 0.6F);
    CHECK_INT(TR->unk_10, 197);
#else
    expected = 3600 + 1800 + 119;
    CHECK_INT(TR->unk_10, expected);
#endif
    CHECK_INT(TR->total, expected);
}

TEST(the_total_takes_its_place_among_the_best_least_first)
{
    struct save_times *best;

    trial_to_save(CHARACTER_KNUCKLES, 3);
    trial_times[0].minutes = 2;
    best = &saves[0].trial_times[2];
    set_best(&best->time[0], 1, 0, 0);
    set_best(&best->time[1], 3, 0, 0);
    set_best(&best->time[2], 4, 0, 0);
    run(1);
    CHECK_INT(best->time[0].minutes, 1);
    CHECK_INT(best->time[1].minutes, 2);
    CHECK_INT(best->time[2].minutes, 3);
    trial_to_save(CHARACTER_KNUCKLES, 3);
    trial_times[0].minutes = 5;
    best = &saves[0].trial_times[2];
    set_best(&best->time[0], 1, 0, 0);
    set_best(&best->time[1], 3, 0, 0);
    set_best(&best->time[2], 4, 0, 0);
    run(1);
    CHECK_INT(best->time[2].minutes, 4);
    trial_to_save(CHARACTER_KNUCKLES, 3);
    trial_times[0].minutes = 0;
    trial_times[0].seconds = 59;
    trial_times[0].frames = 30;
    best = &saves[0].trial_times[2];
    set_best(&best->time[0], 1, 0, 0);
    set_best(&best->time[1], 2, 0, 0);
    set_best(&best->time[2], 3, 0, 0);
    run(1);
    CHECK_INT(best->time[0].minutes, 0);
    CHECK_INT(best->time[0].seconds, 59);
#ifdef SA_US
    /* 30 frames show as 50 hundredths, and 50 * 0.6F, a little over 30,
     * rounds up to 31 */
    CHECK_INT(best->time[0].frames, 31);
#else
    CHECK_INT(best->time[0].frames, 30);
#endif
    CHECK_INT(best->time[1].minutes, 1);
    CHECK_INT(best->time[2].minutes, 2);
    /* one pass of the sort, from the run up, swapping each pair out of
     * order: the save's 3, 1, 4 and the run's 2 give 1, 3, 2 */
    trial_to_save(CHARACTER_KNUCKLES, 3);
    trial_times[0].minutes = 2;
    best = &saves[0].trial_times[2];
    set_best(&best->time[0], 3, 0, 0);
    set_best(&best->time[1], 1, 0, 0);
    set_best(&best->time[2], 4, 0, 0);
    run(1);
    CHECK_INT(best->time[0].minutes, 1);
    CHECK_INT(best->time[1].minutes, 3);
    CHECK_INT(best->time[2].minutes, 2);
}

TEST(e102s_best_total_is_the_most)
{
    struct save_times *best;

    trial_to_save(CHARACTER_E102, 2);
    trial_times[0].minutes = 2;
    trial_times[0].seconds = 3;
    best = &saves[0].trial_times[4];
    set_best(&best->time[0], 4, 0, 0);
    set_best(&best->time[1], 1, 0, 0);
    run(1);
    CHECK_INT(best->time[0].minutes, 4);
    CHECK_INT(best->time[1].minutes, 2);
    CHECK_INT(best->time[1].seconds, 3);
    CHECK_INT(best->time[2].minutes, 1);
}

TEST(each_characters_trial_record)
{
    static const struct {
        int character;
        int bosses;
        int index;
    } characters[] = {{CHARACTER_SONIC, 5, 0}, {CHARACTER_TAILS, 3, 1},
                      {CHARACTER_KNUCKLES, 3, 2}, {CHARACTER_AMY, 1, 3},
                      {CHARACTER_E102, 2, 4},   {CHARACTER_BIG, 1, 5},
                      {CHARACTER_EGGMAN, 0, 1}};
    int i;
    int j;

    for (i = 0; i < 7; i++) {
        trial_to_save(characters[i].character, characters[i].bosses);
        /* E-102's best is the most left */
        int kept = characters[i].character == CHARACTER_E102 ? 1 : 50;

        for (j = 0; j < SAVE_TRIALS; j++) {
            set_best(&saves[0].trial_times[j].time[0], kept, 0, 0);
            set_best(&saves[0].trial_times[j].time[1], kept, 0, 0);
            set_best(&saves[0].trial_times[j].time[2], kept, 0, 0);
        }
        trial_times[0].minutes = 7;
        run(1);
        for (j = 0; j < SAVE_TRIALS; j++) {
            if (j == characters[i].index) {
                CHECK_INT(saves[0].trial_times[j].time[0].minutes, 7);
            } else {
                CHECK_INT(saves[0].trial_times[j].time[0].minutes, kept);
            }
        }
    }
}

TEST(a_best_total_splits_into_minutes_seconds_and_frames)
{
    struct save_times *best;

    trial_to_save(CHARACTER_AMY, 1);
    trial_times[0].minutes = 61;
    trial_times[0].seconds = 59;
    trial_times[0].frames = 59;
    best = &saves[0].trial_times[3];
    set_best(&best->time[0], 99, 0, 0);
    set_best(&best->time[1], 99, 0, 0);
    set_best(&best->time[2], 99, 0, 0);
    run(1);
    CHECK_INT(best->time[0].minutes, 61);
    CHECK_INT(best->time[0].seconds, 59);
#ifdef SA_US
    /* 59 frames are 98 hundredths, which round to 59 frames again */
    CHECK_INT(best->time[0].frames, 59);
#else
    CHECK_INT(best->time[0].frames, 59);
#endif
}

static const char *trial_modes(int character_now, int bosses)
{
    static char modes[256];
    int steps = 0;

    trial_to_save(character_now, bosses);
    run(1);
    modes[0] = '\0';
    while (TR->mode != TRIAL_TOTAL && steps < 2000) {
        int mode = TR->mode;

        run(1);
        steps++;
        if (TR->mode != mode) {
            snprintf(modes + strlen(modes), sizeof modes - strlen(modes),
                     "%d:%d ", TR->mode, (int)TR->wait);
        }
    }
    return modes;
}

TEST(each_characters_bosses_show_in_turn)
{
    CHECK_STR(trial_modes(CHARACTER_SONIC, 5), "4:30 5:30 6:30 7:30 8:30 14:60 ");
    CHECK_STR(trial_modes(CHARACTER_TAILS, 3), "5:30 6:30 9:30 14:60 ");
    CHECK_STR(trial_modes(CHARACTER_KNUCKLES, 3), "10:30 6:30 7:30 14:60 ");
    CHECK_STR(trial_modes(CHARACTER_AMY, 1), "11:30 14:60 ");
    CHECK_STR(trial_modes(CHARACTER_E102, 2), "12:30 13:30 14:60 ");
    CHECK_STR(trial_modes(CHARACTER_BIG, 1), "7:30 14:60 ");
    CHECK_STR(trial_modes(CHARACTER_EGGMAN, 0), "4:30 5:30 6:30 7:30 8:30 14:60 ");
}

TEST(each_boss_row_ticks_after_31_steps)
{
    trial_to_save(CHARACTER_AMY, 1);
    run(1);
    trace[0] = '\0';
    CHECK_INT(run_out_of(TRIAL_BOSSES), 61);
    CHECK_INT(count_traced("play:5"), 1);
    trace[0] = '\0';
    CHECK_INT(run_out_of(TRIAL_AMY1), 31);
    CHECK_INT(count_traced("play:5"), 1);
    trace[0] = '\0';
    CHECK_INT(run_out_of(TRIAL_TOTAL), 61);
    CHECK(!traced("play:"));
    CHECK_INT(TR->mode, TRIAL_HOLD);
    CHECK_INT(TR->wait, 60);
    CHECK_INT(run_out_of(TRIAL_HOLD), 61);
    CHECK_INT(TR->mode, SCORE_END);
    trace[0] = '\0';
    run(1);
    CHECK_STR(trace, "release:back release:boss end:1 kill");
}

/* the rows a trial's shown draws: each sprite's picture and each time's
 * y, from the trace */
static void check_trial_screen(const char *labels, const char *rows)
{
    char found[256] = "";
    char times[256] = "";
    const char *at = trace;

    while ((at = strstr(at, "spr:")) != NULL) {
        int n;
        float x;
        float y;
        float sx;

        if (sscanf(at, "spr:%d@%f,%f*%f", &n, &x, &y, &sx) == 4) {
            if (sx == 0.0F && x == 0.0F && y == 0.0F) {
                snprintf(found + strlen(found), sizeof found - strlen(found),
                         "%d ", n);
            } else if (sx == 2.0F && x == 320.0F) {
                snprintf(times + strlen(times), sizeof times - strlen(times),
                         "%g ", y + 16.0F);
            }
        }
        at += 4;
    }
    CHECK_STR(found, labels);
    CHECK_STR(times, rows);
}

static void trial_screen(int character_now, int bosses, int mode)
{
    trial_to_save(character_now, bosses);
    run(1);
    TR->mode = mode;
    TR->wait = 100;
    trace[0] = '\0';
    run(1);
}

TEST(each_characters_rows)
{
    trial_screen(CHARACTER_SONIC, 5, TRIAL_BOSSES);
    check_trial_screen("0 1 2 3 4 10 ", "");
    CHECK(traced("spr:0@320,224*60,24/-1.5"));
    CHECK(traced("spr:0@320,384*60,0/-1.5"));
    trial_screen(CHARACTER_SONIC, 5, TRIAL_SONIC1);
    check_trial_screen("0 1 2 3 4 10 ", "128 ");
    trial_screen(CHARACTER_SONIC, 5, TRIAL_SONIC5);
    check_trial_screen("0 1 2 3 4 10 ", "128 176 224 272 320 ");
    trial_screen(CHARACTER_SONIC, 5, TRIAL_TOTAL);
    check_trial_screen("0 1 2 3 4 10 ", "128 176 224 272 320 384 ");
    trial_screen(CHARACTER_TAILS, 3, TRIAL_SONIC2);
    check_trial_screen("1 2 5 10 ", "176 ");
    trial_screen(CHARACTER_TAILS, 3, TRIAL_TAILS3);
    check_trial_screen("1 2 5 10 ", "176 224 272 ");
    trial_screen(CHARACTER_TAILS, 3, TRIAL_HOLD);
    check_trial_screen("1 2 5 10 ", "176 224 272 384 ");
    trial_screen(CHARACTER_KNUCKLES, 3, TRIAL_KNUCKLES1);
    check_trial_screen("6 2 3 10 ", "176 ");
    trial_screen(CHARACTER_KNUCKLES, 3, TRIAL_TOTAL);
    check_trial_screen("6 2 3 10 ", "176 224 272 384 ");
    trial_screen(CHARACTER_AMY, 1, TRIAL_TOTAL);
    check_trial_screen("7 10 ", "224 384 ");
    trial_screen(CHARACTER_E102, 2, TRIAL_E102_1);
    check_trial_screen("8 9 10 ", "176 ");
    trial_screen(CHARACTER_E102, 2, TRIAL_TOTAL);
    check_trial_screen("8 9 10 ", "176 272 384 ");
    trial_screen(CHARACTER_BIG, 1, TRIAL_TOTAL);
    check_trial_screen("3 10 ", "224 384 ");
    trial_screen(CHARACTER_EGGMAN, 0, TRIAL_TOTAL);
    /* a character with no bosses draws the total alone */
    check_trial_screen("", "384 ");
}

TEST(each_row_shows_its_own_bosss_time)
{
    int i;

    trial_to_save(CHARACTER_SONIC, 5);
    for (i = 0; i < 5; i++) {
        trial_times[i].minutes = i + 1;
        trial_times[i].seconds = 0;
        trial_times[i].frames = 0;
    }
    run(1);
    TR->mode = TRIAL_SONIC5;
    TR->wait = 100;
    trace[0] = '\0';
    run(1);
    for (i = 0; i < 5; i++) {
        CHECK(tracedf("spr:%d@320,%d*2,2/-1.1c mat:0", i + 1, 112 + 48 * i));
    }
    trial_to_save(CHARACTER_TAILS, 3);
    for (i = 0; i < 3; i++) {
        trial_times[i].minutes = i + 1;
    }
    run(1);
    TR->mode = TRIAL_TAILS3;
    TR->wait = 100;
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:1@320,160*"));
    CHECK(traced("spr:2@320,208*"));
    CHECK(traced("spr:3@320,256*"));
    trial_to_save(CHARACTER_KNUCKLES, 3);
    for (i = 0; i < 3; i++) {
        trial_times[i].minutes = i + 1;
    }
    run(1);
    TR->mode = TRIAL_SONIC4;
    TR->wait = 100;
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:1@320,160*"));
    CHECK(traced("spr:2@320,208*"));
    CHECK(traced("spr:3@320,256*"));
    trial_to_save(CHARACTER_E102, 2);
    trial_times[0].minutes = 1;
    trial_times[1].minutes = 2;
    run(1);
    TR->mode = TRIAL_E102_2;
    TR->wait = 100;
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:1@320,160*"));
    CHECK(traced("spr:2@320,256*"));
    trial_to_save(CHARACTER_BIG, 1);
    trial_times[0].minutes = 4;
    run(1);
    TR->mode = TRIAL_SONIC4;
    TR->wait = 100;
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:4@320,208*"));
    trial_to_save(CHARACTER_AMY, 1);
    trial_times[0].minutes = 3;
    trial_times[0].frames = 30;
    run(1);
    TR->mode = TRIAL_AMY1;
    TR->wait = 100;
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:3@320,208*"));
    CHECK(traced("spr:0@512,208*2,2/-1.1c spr:5@480,208*"));
}

TEST(the_total_row)
{
    trial_to_save(CHARACTER_AMY, 1);
    trial_times[0].minutes = 61;
    trial_times[0].seconds = 2;
    trial_times[0].frames = 30;
    run(1);
    TR->mode = TRIAL_TOTAL;
    TR->wait = 100;
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:1@320,368*2,2/-1.1c spr:6@288,368*"));
    CHECK(traced("spr:2@416,368*2,2/-1.1c spr:0@384,368*"));
    CHECK(traced("spr:0@512,368*2,2/-1.1c spr:5@480,368*"));
    /* the US release reads the hundredths it summed */
#ifdef SA_US
    TR->unk_10 = 1234;
    trace[0] = '\0';
    run(1);
    CHECK(traced("spr:4@512,368*2,2/-1.1c spr:3@480,368*"));
#endif
}

TEST(the_skip_cuts_the_trials_waits_once_saved)
{
    trial_to_save(CHARACTER_AMY, 1);
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_INT(TR->mode, TRIAL_BOSSES);
    CHECK_INT(TR->wait, 60);
    run(1);
    CHECK_INT(TR->wait, 9);
    TR->mode = TRIAL_HOLD;
    TR->wait = 40;
    run(1);
    CHECK_INT(TR->wait, 9);
    TR->mode = SCORE_WAIT;
    TR->wait = 40;
    run(1);
    CHECK_INT(TR->wait, 39);
    trial_setup(CHARACTER_AMY);
    pad.on = PDD_DGT_ST;
    run(2);
    CHECK_INT(TR->wait, 179);
}

/* ---- each screen's sprites and rows ------------------------------------------ */

#define DRAWN (NJD_SPRITE_ALPHA | NJD_SPRITE_ANGLE)

static char expected[65536];
static char expected_sprites[8192];

typedef void draw_of(struct task *);

/* draw, keeping its trace and sprites in place of the expected ones */
static void draw_now(draw_of *draw)
{
    trace[0] = '\0';
    sprite_log[0] = '\0';
    draw(&shown);
}

/* begin the expected trace with base's */
static void expect(draw_of *base)
{
    draw_now(base);
}

static void expect_time(int which, Float y)
{
    struct score_time time;

    time.minutes = trial_times[which].minutes;
    time.seconds = trial_times[which].seconds;
    time.hundredths = trial_times[which].frames * (100.0F / 60.0F);
    time.x = 288.0F;
    time.y = y;
    score_draw_time(time);
}

static void keep_expected(void)
{
    strcpy(expected, trace);
    strcpy(expected_sprites, sprite_log);
}

static void check_drawn(draw_of *draw)
{
    draw_now(draw);
    CHECK_STR(trace, expected);
    CHECK_STR(sprite_log, expected_sprites);
}

static const char *sprites_of(const char *name, const int *pictures,
                              const int *which, int count)
{
    static char text[512];
    size_t used = 0;
    int i;

    text[0] = '\0';
    for (i = 0; i < count; i++) {
        used += snprintf(text + used, sizeof text - used, "%s%s[%d]:%d/%x",
                         i != 0 ? " " : "", name, which[i], pictures[i],
                         (unsigned)DRAWN);
    }
    return text;
}

static void trial_draw_setup(int character_now)
{
    int i;

    shown_setup(STAGE_ACT(STAGE_CHAOS0, 0), character_now);
    TR->character = character_now;
    for (i = 0; i < TRIAL_TIMES; i++) {
        trial_times[i].minutes = i + 1;
        trial_times[i].seconds = 11 * (i + 1);
        trial_times[i].frames = 7 * (i + 1);
    }
    TR->total = (3 * 3600) + (13 * 60) + 45;
    TR->unk_10 = 187;
}

TEST(each_characters_trial_names_its_bosses)
{
    static const int sonic[] = {0, 1, 2, 3, 4, 10};
    static const int sonic_which[] = {0, 1, 2, 3, 4, 5};
    static const int tails[] = {1, 2, 5, 10};
    static const int tails_which[] = {1, 2, 3, 5};
    static const int knuckles[] = {6, 2, 3, 10};
    static const int knuckles_which[] = {1, 2, 3, 5};
    static const int amy[] = {7, 10};
    static const int amy_which[] = {2, 5};
    static const int e102[] = {8, 9, 10};
    static const int e102_which[] = {1, 3, 5};
    static const int big[] = {3, 10};
    static const int big_which[] = {2, 5};

    trial_draw_setup(CHARACTER_SONIC);
    draw_now(trial_draw);
    CHECK_STR(sprite_log, sprites_of("trial", sonic, sonic_which, 6));
    trial_draw_setup(CHARACTER_TAILS);
    draw_now(trial_draw);
    CHECK_STR(sprite_log, sprites_of("trial", tails, tails_which, 4));
    trial_draw_setup(CHARACTER_KNUCKLES);
    draw_now(trial_draw);
    CHECK_STR(sprite_log, sprites_of("trial", knuckles, knuckles_which, 4));
    trial_draw_setup(CHARACTER_AMY);
    draw_now(trial_draw);
    CHECK_STR(sprite_log, sprites_of("trial", amy, amy_which, 2));
    trial_draw_setup(CHARACTER_E102);
    draw_now(trial_draw);
    CHECK_STR(sprite_log, sprites_of("trial", e102, e102_which, 3));
    trial_draw_setup(CHARACTER_BIG);
    draw_now(trial_draw);
    CHECK_STR(sprite_log, sprites_of("trial", big, big_which, 2));
    /* and the frame, half lit then dark, round the rows and the total */
    CHECK(strncmp(trace, "const:-0.5,1,1,1 ", 17) == 0);
    CHECK(traced("const:0,0,0,0"));
}

static void expect_total(Float y_unused)
{
    struct score_time time;
    int rest = TR->total % 3600;

    (void)y_unused;
    time.minutes = TR->total / 3600;
    time.seconds = rest / 60;
#ifdef SA_US
    time.hundredths = TR->unk_10 % 100;
#else
    time.hundredths = rest % 60 * (100.0F / 60.0F);
#endif
    time.x = 288.0F;
    time.y = 384.0F;
    score_draw_time(time);
}

TEST(sonics_trial_rows_each_show_their_own_bosss_time)
{
    trial_draw_setup(CHARACTER_SONIC);
    expect(trial_draw);
    expect_time(0, 128.0F);
    keep_expected();
    check_drawn(trial_draw_sonic1);
    expect(trial_draw);
    expect_time(0, 128.0F);
    expect_time(1, 176.0F);
    expect_time(2, 224.0F);
    expect_time(3, 272.0F);
    expect_time(4, 320.0F);
    keep_expected();
    check_drawn(trial_draw_sonic5);
    expect_total(384.0F);
    keep_expected();
    check_drawn(trial_draw_total);
}

TEST(tails_trial_rows_start_a_row_down)
{
    trial_draw_setup(CHARACTER_TAILS);
    expect(trial_draw);
    expect_time(0, 176.0F);
    keep_expected();
    check_drawn(trial_draw_sonic2);
    expect(trial_draw);
    expect_time(0, 176.0F);
    expect_time(1, 224.0F);
    expect_time(2, 272.0F);
    expect_total(384.0F);
    keep_expected();
    check_drawn(trial_draw_total);
}

TEST(knuckles_trial_rows)
{
    trial_draw_setup(CHARACTER_KNUCKLES);
    expect(trial_draw);
    expect_time(0, 176.0F);
    keep_expected();
    check_drawn(trial_draw_knuckles1);
    expect(trial_draw);
    expect_time(0, 176.0F);
    expect_time(1, 224.0F);
    expect_time(2, 272.0F);
    expect_total(384.0F);
    keep_expected();
    check_drawn(trial_draw_total);
}

TEST(amys_bigs_and_e102s_trial_rows)
{
    trial_draw_setup(CHARACTER_AMY);
    expect(trial_draw);
    expect_time(0, 224.0F);
    expect_total(384.0F);
    keep_expected();
    check_drawn(trial_draw_total);
    trial_draw_setup(CHARACTER_BIG);
    expect(trial_draw);
    expect_time(0, 224.0F);
    expect_total(384.0F);
    keep_expected();
    check_drawn(trial_draw_total);
    trial_draw_setup(CHARACTER_E102);
    expect(trial_draw);
    expect_time(0, 176.0F);
    expect_time(1, 272.0F);
    expect_total(384.0F);
    keep_expected();
    check_drawn(trial_draw_total);
}

TEST(the_trial_total_splits_its_steps)
{
    struct score_time time;

    trial_draw_setup(CHARACTER_AMY);
    expect(trial_draw_amy1);
    time.minutes = 3;
    time.seconds = 13;
#ifdef SA_US
    time.hundredths = 87;
#else
    time.hundredths = 75;
#endif
    time.x = 288.0F;
    time.y = 384.0F;
    score_draw_time(time);
    keep_expected();
    check_drawn(trial_draw_total);
}

TEST(a_trial_rows_hundredths_are_its_frames_by_100_60ths)
{
    trial_draw_setup(CHARACTER_AMY);
    trial_times[0].minutes = 4;
    trial_times[0].seconds = 5;
    trial_times[0].frames = 30;
    draw_now(trial_draw_amy1);
    /* 4:05:49, the frames' 50 short of a hair */
    strcpy(expected, trace);
    trial_times[0].frames = 0;
    draw_now(trial_draw_amy1);
    CHECK(strcmp(expected, trace) != 0);
}

static void tally_draw_setup(Uint16 stage_act_now, int character_now)
{
    shown_setup(stage_act_now, character_now);
    T->bonus1 = 1000001.0F;
    T->bonus2 = 1000001.0F;
    T->bonus3 = 1000001.0F;
    T->score = 1000001.0F;
}

/* the row at y clamped to 1000000: its last digit 0 at 512 */
static Bool row_clamped(Float y)
{
    return tracedf("spr:0@512,%g*2,2/-1.1c", y - 16.0F) &&
           !tracedf("spr:1@512,%g*2,2/-1.1c", y - 16.0F);
}

TEST(an_acts_rows_clamp_to_a_million)
{
    static const int pictures[] = {0, 1, 2, 3, 4, 5};
    static const int big_pictures[] = {0, 1, 2, 6, 4, 5};
    static const int big_which[] = {0, 1, 2, 6, 4, 5};

    tally_draw_setup(STAGE_ACT(STAGE_WINDY, 0), CHARACTER_SONIC);
    draw_now(act_draw_score);
    CHECK_STR(sprite_log, sprites_of("act", pictures, pictures, 6));
    CHECK(row_clamped(228.0F));
    CHECK(row_clamped(274.0F));
    CHECK(row_clamped(320.0F));
    CHECK(row_clamped(384.0F));
    tally_draw_setup(STAGE_ACT(STAGE_WINDY, 0), CHARACTER_BIG);
    draw_now(act_draw_score);
    CHECK_STR(sprite_log, sprites_of("act", big_pictures, big_which, 6));
    CHECK(row_clamped(274.0F));
    CHECK(row_clamped(320.0F));
}

TEST(the_hammers_and_a_boards_rows_clamp_to_a_million)
{
    static const int pictures[] = {0, 1, 2, 3};

    tally_draw_setup(STAGE_ACT(STAGE_PRACTICE, 0), CHARACTER_SONIC);
    draw_now(mole_draw_score);
    CHECK_STR(sprite_log, sprites_of("mole", pictures, pictures, 4));
    CHECK(row_clamped(176.0F));
    CHECK(row_clamped(224.0F));
    CHECK(row_clamped(272.0F));
    CHECK(row_clamped(336.0F));
    tally_draw_setup(STAGE_ACT(STAGE_SUNABOARD, 0), CHARACTER_SONIC);
    draw_now(board_draw_score);
    CHECK_STR(sprite_log, sprites_of("board", pictures, pictures, 4));
    CHECK(row_clamped(176.0F));
    CHECK(row_clamped(224.0F));
    CHECK(row_clamped(272.0F));
    CHECK(row_clamped(336.0F));
}

TEST(sky_chases_and_the_carts_sprites)
{
    static const int pictures[] = {0, 1, 2, 3};

    tally_draw_setup(STAGE_ACT(STAGE_SHOOTING1, 0), CHARACTER_SONIC);
    draw_now(shoot_draw);
    CHECK_STR(sprite_log, sprites_of("shoot", pictures, pictures, 3));
    tally_draw_setup(STAGE_ACT(STAGE_CART, 0), CHARACTER_SONIC);
    draw_now(cart_draw);
    CHECK_STR(sprite_log, sprites_of("cart", pictures, pictures, 4));
}

static void act_to_count(void);

/* to the mission's show, then step it showing mission, cleared or not */
static void mission_show(int mission, Bool cleared)
{
    to_mission(STAGE_TWINKLE, CHARACTER_SONIC);
    run(1);
    CHECK_INT(M->step, STEP_SHOW);
    M->wait = mission;
    M->cleared = cleared;
    trace[0] = '\0';
    sprite_log[0] = '\0';
    score_step(&shown);
}

TEST(a_shown_mission_names_itself_and_its_result)
{
    char text[256];

    mission_show(2, TRUE);
    snprintf(text, sizeof text,
             "mission[0]:0/%x mission[1]:3/%x mission[2]:5/%x", DRAWN, DRAWN,
             DRAWN);
    CHECK_STR(sprite_log, text);
    mission_show(0, FALSE);
    snprintf(text, sizeof text,
             "mission[0]:0/%x mission[1]:1/%x mission[2]:4/%x", DRAWN, DRAWN,
             DRAWN);
    CHECK_STR(sprite_log, text);
}

TEST(a_shown_mission_in_another_language)
{
    char text[256];

#ifdef SA_US
    /* the result in the text's language is the sprite past the three. the
     * repair names that sprite, which the log knows as other */
    us_language_8c754bfc = 1;
    mission_show(1, TRUE);
    snprintf(text, sizeof text,
             "mission[0]:0/%x mission[1]:2/%x other[0]:5/%x", DRAWN, DRAWN,
             DRAWN);
    CHECK_STR(sprite_log, text);
    /* and it is a sprite of its own, not the read past the three */
    CHECK(!traced("spr:5@past/-1.15"));
    us_language_8c754bfc = 0;
#else
    mission_show(1, TRUE);
    snprintf(text, sizeof text,
             "mission[0]:0/%x mission[1]:2/%x mission[2]:5/%x", DRAWN, DRAWN,
             DRAWN);
    CHECK_STR(sprite_log, text);
#endif
}

/* ---- the edges the counts and the waits turn on ------------------------------- */

TEST(the_trial_total_splits_at_whole_minutes_and_seconds)
{
    trial_draw_setup(CHARACTER_AMY);
    TR->total = 7200;
    TR->unk_10 = 0;
    draw_now(trial_draw_total);
    /* 2:00 */
    CHECK(traced("spr:2@320,368*2,2/-1.1c mat:"));
    CHECK(traced("spr:0@416,368*2,2/-1.1c spr:0@384,368*2,2/-1.1c"));
    TR->total = 3540;
    draw_now(trial_draw_total);
    /* 0:59 */
    CHECK(traced("spr:0@320,368*2,2/-1.1c mat:"));
    CHECK(traced("spr:9@416,368*2,2/-1.1c spr:5@384,368*2,2/-1.1c"));
}

/* the modes a trial's rows pass through, each with the steps it held */
static const char *trial_steps(int character_now, int bosses)
{
    static char modes[256];
    int steps = 0;
    int held = 0;

    trial_to_save(character_now, bosses);
    run(1);
    modes[0] = '\0';
    while (TR->mode != TRIAL_TOTAL && steps < 2000) {
        int mode = TR->mode;

        run(1);
        steps++;
        held++;
        if (TR->mode != mode) {
            snprintf(modes + strlen(modes), sizeof modes - strlen(modes),
                     "%d@%d ", mode, held);
            held = 0;
        }
    }
    return modes;
}

TEST(each_trial_row_holds_31_steps)
{
    CHECK_STR(trial_steps(CHARACTER_SONIC, 5), "3@61 4@31 5@31 6@31 7@31 8@31 ");
    CHECK_STR(trial_steps(CHARACTER_TAILS, 3), "3@61 5@31 6@31 9@31 ");
    CHECK_STR(trial_steps(CHARACTER_KNUCKLES, 3), "3@61 10@31 6@31 7@31 ");
    CHECK_STR(trial_steps(CHARACTER_AMY, 1), "3@61 11@31 ");
    CHECK_STR(trial_steps(CHARACTER_E102, 2), "3@61 12@31 13@31 ");
    CHECK_STR(trial_steps(CHARACTER_BIG, 1), "3@61 7@31 ");
}

/* the stub behind trial_times runs on past its five; the total reads none
 * of what follows them */
TEST(the_trials_total_sums_only_the_five_times)
{
    struct trial_time *past = (struct trial_time *)(void *)trial_times;

    trial_to_save(CHARACTER_SONIC, 5);
    past[TRIAL_TIMES].minutes = 7;
    past[TRIAL_TIMES].frames = 30;
    run(1);
    CHECK_INT(TR->total, 0);
    CHECK_INT(TR->unk_10, 0);
    past[TRIAL_TIMES].minutes = 0;
    past[TRIAL_TIMES].frames = 0;
}

TEST(clearing_the_trial_times_clears_only_the_five)
{
    struct trial_time *past = (struct trial_time *)(void *)trial_times;
    int i;

    for (i = 0; i <= TRIAL_TIMES; i++) {
        past[i].minutes = 1;
        past[i].seconds = 2;
        past[i].frames = 3;
    }
    trial_times_clear();
    for (i = 0; i < TRIAL_TIMES; i++) {
        CHECK_INT(trial_times[i].minutes, 0);
        CHECK_INT(trial_times[i].seconds, 0);
        CHECK_INT(trial_times[i].frames, 0);
    }
    CHECK_INT(past[TRIAL_TIMES].minutes, 1);
    CHECK_INT(past[TRIAL_TIMES].seconds, 2);
    CHECK_INT(past[TRIAL_TIMES].frames, 3);
    past[TRIAL_TIMES].minutes = 0;
    past[TRIAL_TIMES].seconds = 0;
    past[TRIAL_TIMES].frames = 0;
}

TEST(the_saved_best_keep_their_frames)
{
    struct save_times *best;

    trial_to_save(CHARACTER_KNUCKLES, 3);
    trial_times[0].minutes = 9;
    best = &saves[0].trial_times[2];
    set_best(&best->time[0], 1, 0, 30);
    set_best(&best->time[1], 2, 0, 30);
    set_best(&best->time[2], 3, 0, 30);
    /* Amy's, just past Knuckles' three */
    set_best(&saves[0].trial_times[3].time[0], 7, 7, 7);
    run(1);
    CHECK_INT(best->time[0].minutes, 1);
    CHECK_INT(best->time[0].seconds, 0);
    CHECK_INT(best->time[0].frames, 30);
    CHECK_INT(best->time[2].minutes, 3);
    CHECK_INT(best->time[2].frames, 30);
    CHECK_INT(saves[0].trial_times[3].time[0].minutes, 7);
    CHECK_INT(saves[0].trial_times[3].time[0].seconds, 7);
    CHECK_INT(saves[0].trial_times[3].time[0].frames, 7);
}

TEST(a_saved_act_times_frames_count_toward_it)
{
    int index = save_stage_index(CHARACTER_SONIC, STAGE_TWINKLE);
    struct save_time *best = &saves[0].stage_times[index];

    /* 1:00 beats a saved 1:00 and 30 frames */
    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    time_set(1, 0, 0);
    set_best(best, 1, 0, 30);
    act_to_save(STAGE_TWINKLE, CHARACTER_SONIC);
    CHECK_INT(best->frames, 0);
}

TEST(saving_an_act_draws_nothing)
{
    act_setup(STAGE_TWINKLE, CHARACTER_SONIC);
    run(182);
    CHECK_INT(T->mode, ACT_SAVE);
    trace[0] = '\0';
    run(1);
    CHECK(!traced("spr:"));
}

TEST(only_a_boss_skips_the_missions)
{
    shown_setup(STAGE_ACT(STAGE_ACTION_LAST, 0), CHARACTER_SONIC);
    T->mode = ACT_MISSION;
    run(1);
    CHECK_INT(T->mode, ACT_MISSION);
    shown_setup(STAGE_ACT(STAGE_ACTION_LAST + 1, 0), CHARACTER_SONIC);
    T->mode = ACT_MISSION;
    run(1);
    CHECK_INT(T->mode, SCORE_WAIT);
    shown_setup(STAGE_ACT(STAGE_BOSS_LAST, 0), CHARACTER_SONIC);
    T->mode = ACT_MISSION;
    run(1);
    CHECK_INT(T->mode, SCORE_WAIT);
    shown_setup(STAGE_ACT(STAGE_BOSS_LAST + 1, 0), CHARACTER_SONIC);
    T->mode = ACT_MISSION;
    run(1);
    CHECK_INT(T->mode, ACT_MISSION);
}

TEST(the_counts_never_tick)
{
    /* the hammers' */
    mole_setup(3, 2, 1100);
    mole_to_count();
    trace[0] = '\0';
    run_out_of(MOLE_COUNT);
    CHECK(!traced("play:"));
    /* an act's */
    act_setup(STAGE_TWINKLE, CHARACTER_KNUCKLES);
    bonus_points = 500;
    act_to_count();
    trace[0] = '\0';
    run_out_of(ACT_COUNT);
    CHECK(!traced("play:"));
    /* a board's */
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_SONIC);
    score = 1000;
    run(1);
    T->mode = BOARD_COUNT;
    T->wait = 180;
    trace[0] = '\0';
    run_out_of(BOARD_COUNT);
    CHECK(!traced("play:"));
}

TEST(a_boards_count_moves_83_of_the_time_a_step)
{
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_SONIC);
    run(1);
    T->mode = BOARD_COUNT;
    T->wait = 180;
    T->bonus1 = 0.0F;
    T->bonus2 = 200.0F;
    T->bonus3 = 0.0F;
    T->total = 200.0F;
    T->score = 0.0F;
    run(1);
    CHECK_FLOAT(T->score, 83.0F);
    CHECK_FLOAT(T->total, 117.0F);
    CHECK_FLOAT(T->bonus2, 117.0F);
}

/* a skip needs a wait of more than 10 */
TEST(a_skip_at_a_wait_of_10_does_nothing)
{
    mole_setup(3, 2, 1100);
    run(1);
    T->mode = MOLE_BONUS1;
    T->wait = SKIP_WAIT;
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_INT(T->mode, MOLE_BONUS1);
    board_setup(STAGE_SUNABOARD, 0, CHARACTER_SONIC);
    run(1);
    T->mode = BOARD_BONUS1;
    T->wait = SKIP_WAIT;
    T->total = 500.0F;
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_FLOAT(T->total, 500.0F);
    shoot_setup(STAGE_SHOOTING1, CHARACTER_SONIC);
    run(1);
    T->mode = SHOOT_SCORE;
    T->wait = SKIP_WAIT;
    T->score = 0.0F;
    T->total = 500.0F;
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_FLOAT(T->score, 0.0F);
    cart_setup(0, CHARACTER_SONIC);
    run(1);
    T->mode = CART_LAP1;
    T->wait = SKIP_WAIT;
    pad.on = PDD_DGT_ST;
    run(1);
    CHECK_INT(T->mode, CART_LAP1);
}

TEST(sky_chases_best_keep_to_their_three)
{
    shoot_setup(STAGE_SHOOTING1, CHARACTER_SONIC);
    saves[0].shooting1_scores[1].score[0] = 12345;
    score = 400;
    run(1);
    CHECK_INT(saves[0].shooting1_scores[1].score[0], 12345);
}
