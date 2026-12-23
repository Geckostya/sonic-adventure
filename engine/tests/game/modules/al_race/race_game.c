/* modules/al_race/race_game.c: the race's game: the hall's windows, the
 * course's states, the crowd's cheer and what the race records */
#include "check.h"

#include "modules/al_main/dice.h"

#define rand() dice()
#include "al_race/race_game.c"
#undef rand

#include "src/object/objects.h"

static struct race_game game;
static struct race_places places;
static struct race_records records;
static struct alife_chao chao[RACE_LANES];
static struct chao record[RACE_LANES];
static struct task_work works[RACE_LANES];
static struct chao garden_chao[GARDEN_COUNT][4];
static struct chao_node nodes[GARDEN_COUNT][4];
static struct chao_node *lists[GARDEN_COUNT];
static Float distances[CHAO_RACES] = {1000.0F, 2000.0F, 3000.0F, 4000.0F,
                                      5000.0F};
static NJS_POINT3 starts[CHAO_RACES][8];
static NJS_POINT3 targets[20];
const struct race_course race_course = {CHAO_RACES, starts, distances, NULL,
                                        targets};
static PDS_PERIPHERAL pads[4];
static int act, looks[12], removed, steps, rivals, created, voices;
static int busy_cards, card_chao, cards_remain, cards_changed, at_target;
static Bool no_game, no_places, talking, has_emblem;
static struct {
    struct chao *rival, *source;
    int mode, index;
} asked[16];
static struct chao *made_of[16];
static struct race_digit digit;
static int digit_value;
static NJS_POINT3 marked;

/* the heap */
void *heap_calloc(int count, int size)
{
    if (size == sizeof game) {
        memset(&game, 0, sizeof game);
        return no_game ? NULL : &game;
    }
    CHECK_INT(size, sizeof places);
    memset(&places, 0, sizeof places);
    return no_places ? NULL : &places;
}

void heap_free(void *block)
{
    say(block == &game ? "free game;" : "free places;");
}

Uint16 stage_get_stage_act(void)
{
    return 0x2200 + act;
}

/* the menus */
int menu_slot_look(int slot, int look)
{
    looks[slot] = look;
    return 1;
}

void menu_slots_clear(void)
{
    say("clear;");
}

void menu_show_modes(void)
{
    say("modes;");
}

void menu_show_courses(int wide)
{
    say("courses %d;", wide);
}

void menu_show_gardens(void)
{
    say("gardens;");
}

void menu_show_entry(void)
{
    say("entry;");
}

void menu_show_goal(void)
{
    say("goal;");
}

void menu_show_cool(void)
{
    say("cool;");
}

void menu_show_get(void)
{
    say("get;");
}

static Bool panel;

int menu_panel_open(void)
{
    if (panel) {
        return 0;
    }
    panel = TRUE;
    return 1;
}

void menu_panel_close(void)
{
    panel = FALSE;
}

int menu_garden_before(int kind)
{
    return (kind + 3) % 4;
}

int menu_garden_after(int kind)
{
    return (kind + 1) % 4;
}

void menu_spin_create(int course, NJS_POINT3 *pos)
{
    say("spin %d %d;", course, (int)pos->y);
}

void menu_draw_sprite_at(Float x, Float y, Float scale, int frame)
{
    say("sprite %d %d %d;", (int)x, (int)y, frame);
}

void race_draw_digit(struct race_digit *at, Int value, int set)
{
    digit = *at;
    digit_value = value;
}

/* opening a window, as game.c does it */
static int open_at(int state)
{
    game.state = state;
    game.timer = 0;
    places.timer = 0;
    places.step = 0;
    return 1;
}

int race_open_race_window(void)
{
    return open_at(STATE_RACE_WINDOW_INI);
}

int race_open_cups_window(void)
{
    return open_at(STATE_CUPS_WINDOW_INI);
}

int race_open_garden_window(void)
{
    return open_at(STATE_GARDEN_WINDOW_INI);
}

int race_open_chao_window(void)
{
    return open_at(STATE_CHAO_WINDOW_INI);
}

void race_request_voice(int group, int later)
{
    say("voice %d %d;", group, later);
}

/* the cards */
int race_cards_busy(struct race_cards *cards)
{
    return busy_cards;
}

int race_card_has_chao(struct race_cards *cards, int drive)
{
    return card_chao >> drive & 1;
}

int race_card_remains(struct race_cards *cards, int drive)
{
    return cards_remain >> drive & 1;
}

int race_cards_changed(struct race_cards *cards)
{
    return cards_changed;
}

void race_card_save(struct race_cards *cards, int drive,
                    const struct chao *chao)
{
    say("save %d;", drive);
}

/* the entrants */
struct entrant *entrant_init(struct entrant *entrant, NJS_POINT3 *pos)
{
    entrant->flags |= ENTRANT_HELD;
    entrant->pos = *pos;
    return entrant;
}

Bool entrant_ready(struct entrant *entrant)
{
    return (entrant->flags & ENTRANT_READY) != 0;
}

Bool entrant_entered(struct entrant *entrant)
{
    return entrant->state == ENTRANT_ENTERED ||
           entrant->state == ENTRANT_ENTERED_TOLD;
}

Bool entrant_shows_egg(struct entrant *entrant)
{
    return (entrant->flags & ENTRANT_EGG) != 0;
}

void entrant_remove(struct entrant *entrant)
{
    removed++;
}

void entrant_step(struct entrant *entrant)
{
    steps++;
}

void entrant_screen_pos(struct entrant *entrant, NJS_POINT3 *screen)
{
    place(screen, 100.0F * (entrant - places.places), 50.0F, 0.0F);
}

Bool gate_get_spot(NJS_POINT3 *pos, int index)
{
    place(pos, 7.0F * index, 0.0F, 0.0F);
    return TRUE;
}

/* the racers */
struct racer *racer_init(struct racer *racer, int lane)
{
    CHECK_PTR(racer, &game.racers[lane]);
    racer->flags = 0;
    return racer;
}

struct alife_chao *racer_chao(struct racer *racer)
{
    return racer->chao;
}

struct task_work *racer_work(struct racer *racer)
{
    return racer->work;
}

int racer_is_active(struct racer *racer)
{
    return racer->state >= RACER_TO_REST && racer->state <= RACER_RACING;
}

int racer_at_goal(struct racer *racer)
{
    return racer->state == RACER_TO_GOAL || racer->state == RACER_AT_GOAL;
}

int racer_place(struct racer *racer)
{
    return racer->place;
}

int racer_item_behavior(struct racer *racer)
{
    return racer->voice; /* where the test keeps it */
}

void racer_step(struct racer *racer, struct race_path *path, int kind)
{
    steps++;
}

void racer_clear_effect(struct racer *racer)
{
    say("effect %d;", (int)(racer - game.racers));
}

void racer_face_target(struct racer *racer, NJS_POINT3 *target)
{
    CHECK_PTR(target, &targets[16]);
    steps += 100;
}

int standings_lane(struct race_standings *standings, int rank)
{
    return standings->lanes[rank];
}

void standings_draw_marker(struct race_standings *standings, int marker_lane,
                           NJS_POINT3 *pos)
{
    say("marker %d;", marker_lane);
    marked = *pos;
}

int race_path_at_target(struct race_path *path, NJS_POINT3 *point)
{
    return at_target;
}

struct chao_node *chao_get_list(int garden)
{
    CHECK(garden >= 0 && garden < GARDEN_COUNT);
    return lists[garden];
}

Uint8 *chao_get_file_data(void)
{
    return (Uint8 *)&records;
}

struct task *race_create_chao(void (*step)(struct task *task), struct chao *of)
{
    CHECK(created < 16);
    made_of[created++] = of;
    return task_create(0, 0, step);
}

void race_rival_init(struct chao *rival, struct chao *source, int mode,
                     int index)
{
    CHECK(rivals < 16);
    asked[rivals].rival = rival;
    asked[rivals].source = source;
    asked[rivals].mode = mode;
    asked[rivals++].index = index;
}

void race_time_copy(struct race_time *dst, const struct race_time *src)
{
    *dst = *src;
}

void race_time_copy_to(const struct race_time *src, struct race_time *dst)
{
    *dst = *src;
}

int race_time_compare(const struct race_time *left,
                      const struct race_time *right)
{
    int by = (left->minutes - right->minutes) * 3600 +
             (left->seconds - right->seconds) * 60 + left->steps - right->steps;

    return by == 0 ? -1 : by > 0;
}

/* the camera */
void race_camera_release(struct race_camera *camera)
{
    say("release;");
}

int race_camera_get_mode(struct race_camera *camera)
{
    return camera->mode;
}

void race_camera_set_heading(struct race_camera *camera, int heading)
{
    say("heading %d;", heading);
}

/* the rest */
void player_suspend(Uint8 player)
{
    say("suspend;");
}

void player_resume(Uint8 player)
{
    say("resume;");
}

void pad_disable_player(Uint8 player)
{
    say("pad off;");
}

void pad_enable_player(Uint8 player)
{
    say("pad on;");
}

Bool message_busy(void)
{
    return talking;
}

struct task *music_start_later(int music, int wait)
{
    say("music later %d;", wait);
    return NULL;
}

void music_play(int music)
{
    say("music;");
}

void music_stop(void)
{
    say("music off;");
}

void race_fade_in(int over)
{
    say("fade in %d;", over);
}

void race_fade_out(int over)
{
    say("fade out %d;", over);
}

int sound_play_for(int se, int id, int priority, int volume, int updates)
{
    say("sound for %d;", se);
    return 0;
}

Bool emblem_check_mission(struct save *save, int who, int stage, int mission)
{
    CHECK_INT(stage, 0x22);
    say("emblem? %d;", mission);
    return has_emblem;
}

void emblem_set_mission(struct save *save, int who, int stage, int mission)
{
    say("emblem %d;", mission);
}

struct task *emblem_start_count_display(void)
{
    return SELF;
}

static void guide(struct race_game *of)
{
    CHECK_PTR(of, &game);
    say("guide;");
}

/* a game in state, with a Chao in each lane, all rivals, in lane order */
static void begin(int state)
{
    int i, j;

    world_begin();
    made = 1;
    created = rivals = removed = steps = 0;
    memset(&game, 0, sizeof game);
    memset(&places, 0, sizeof places);
    memset(&records, 0, sizeof records);
    memset(chao, 0, sizeof chao);
    memset(record, 0, sizeof record);
    memset(works, 0, sizeof works);
    memset(garden_chao, 0, sizeof garden_chao);
    memset(pads, 0, sizeof pads);
    memset(looks, 0xff, sizeof looks);
    game.places = &places;
    game.records = &records;
    game.state = state;
    game.guide = guide;
    race_game_current = &game;
    race_clear_entries(&game);
    for (i = 0; i < RACE_LANES; i++) {
        chao[i].record = &record[i];
        game.racers[i].chao = &chao[i];
        game.racers[i].work = &works[i];
        game.racers[i].lane = i;
        game.racers[i].place = i;
        game.standings.lanes[i] = i;
        place(&works[i].pos, 10.0F * i, 1.0F, 2.0F);
    }
    for (i = 0; i < GARDEN_COUNT; i++) {
        for (j = 0; j < 4; j++) {
            nodes[i][j].chao = &garden_chao[i][j];
            nodes[i][j].next = j < 3 ? &nodes[i][j + 1] : NULL;
        }
        lists[i] = &nodes[i][0];
    }
    for (i = 0; i < 4; i++) {
        per_info[i] = &pads[i];
        pad_press_repeat[i] = 0;
    }
    for (i = 0; i < CHAO_RACES; i++) {
        for (j = 0; j < 8; j++) {
            place(&starts[i][j], i, j, 0.0F);
        }
    }
    edit_mode = 0;
    act = ACT_HALL;
    panel = no_tasks = FALSE;
    busy_cards = card_chao = cards_changed = cards_remain = at_target = 0;
    DICE(0.0);
    world_log[0] = 0;
}

static void enter(int lane, int kind, int index)
{
    game.entries[lane].kind = kind;
    game.entries[lane].index = index;
    game.entry_count++;
    if (kind == ENTRY_CARD) {
        game.card_drives |= 1 << index;
    }
}

TEST(a_game_is_made_once)
{
    int i;

    begin(0);
    race_game_current = NULL;
    no_game = TRUE;
    CHECK_PTR(race_game_create(), NULL);
    CHECK_PTR(race_game_current, NULL);
    no_game = FALSE;
    character = 5;
    CHECK_PTR(race_game_create(), &game);
    CHECK_PTR(race_game_current, &game);
    CHECK_PTR(game.places, &places);
    CHECK_PTR(game.records, &records);
    CHECK_INT(game.state, STATE_ENTRANCE_INIT);
    CHECK_INT(game.character, 5);
    CHECK_PTR(game.guide, race_guide_racers);
    CHECK_INT(rivals, 8);
    for (i = 0; i < 8; i++) {
        CHECK_PTR(asked[i].rival, &game.chao[i]);
        CHECK_PTR(asked[i].source, NULL);
        CHECK_INT(asked[i].mode, RIVAL_RANDOM);
        CHECK_INT(asked[i].index, i);
    }
    CHECK_INT(stub_calls("race_records_reset_unmarked"), 1);
    CHECK_INT(stub_calls("card_drives_start"), 1);
    CHECK_INT(stub_calls("race_path_init"), 1);
    /* a second leaves the first current */
    CHECK_PTR(race_game_create(), NULL);
    CHECK_PTR(race_game_current, &game);
}

TEST(a_game_is_freed_with_what_it_took)
{
    begin(0);
    game.flags = GAME_SUSPENDED;
    panel = TRUE;
    race_game_free(&game);
    CHECK_LOG("free places;resume;free game;");
    CHECK_PTR(race_game_current, NULL);
    CHECK_INT(panel, FALSE);
    begin(0);
    game.places = NULL;
    race_game_free(&game);
    CHECK_LOG("free game;");
    race_game_free(NULL);
    CHECK_LOG("%s", "");
    CHECK_INT(stub_calls("card_drives_end"), 3);
}

TEST(a_step_runs_the_act_s_side)
{
    begin(STATE_ENTRANCE);
    game.steps = 0xfffe;
    CHECK_INT(race_game_step(&game), FALSE);
    CHECK_INT(steps, 8);
    CHECK_INT(places.timer, 1);
    CHECK_INT(game.steps, 0xffff);
    CHECK_INT(stub_calls("race_cards_drop_absent"), 0);
    game.flags = GAME_WATCH_CARDS | GAME_POLL_CARDS;
    race_game_step(&game);
    CHECK_INT(game.steps, 0);
    CHECK_INT(stub_calls("race_cards_drop_absent"), 1);
    CHECK_INT(stub_calls("card_drives_take_changes"), 1);
    game.flags = GAME_CHANGE_ACT;
    CHECK_INT(race_game_step(&game), TRUE);
    CHECK_LOG("free places;");
    CHECK_PTR(game.places, NULL);
    CHECK_INT(game.flags, 0);
    act = ACT_COURSE;
    game.places = &places;
    game.state = STATE_RE_INIT;
    game.flags = GAME_CHANGE_ACT;
    CHECK_INT(race_game_step(&game), TRUE);
    CHECK_PTR(game.places, &places);
    CHECK_INT(stub_calls("collision_mesh_collect_all"), 1);
    CHECK_INT(stub_calls("race_clock_draw"), 1);
    CHECK_LOG("marker 1;");
    CHECK_VEC(marked, 0.0F, 9.0F, 2.0F, 0.0F);
}

TEST(the_entrance_opens_with_a_first_win_s_emblem)
{
    begin(STATE_ENTRANCE_INIT);
    enter(3, ENTRY_CARD, 2);
    game.kind = 2;
    game.flags = GAME_WON | GAME_FIRST_WIN;
    race_hall_step(&game);
    CHECK_LOG("release;pad off;emblem? 2;emblem 2;");
    CHECK_INT(game.state, STATE_MEDAL_GET);
    CHECK_PTR(game.emblem_display, SELF);
    CHECK_INT(game.flags, 0);
    CHECK_INT(game.entry_count, 0);
    CHECK_INT(game.entries[3].kind, ENTRY_RIVAL);
    CHECK_INT(game.entries[3].index, 8);
    CHECK_INT(game.card_drives, 0);
    CHECK_INT(game.camera.mode, RACE_CAMERA_HALL);
    game.timer = 119;
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_MEDAL_GET);
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_VMS_ERROR_CHECK);
    CHECK_PTR(game.emblem_display, NULL);
    /* the save may have it already */
    begin(STATE_ENTRANCE_INIT);
    game.flags = GAME_FIRST_WIN;
    has_emblem = TRUE;
    race_hall_step(&game);
    CHECK_LOG("release;pad off;emblem? 0;");
    CHECK_INT(game.state, STATE_VMS_ERROR_CHECK);
}

TEST(a_result_not_saved_waits_for_a_press)
{
    begin(STATE_VMS_ERROR_CHECK);
    game.flags = GAME_NOT_SAVED;
    race_hall_step(&game);
    CHECK_INT(stub_calls("menu_draw_message"), 1);
    CHECK_INT(game.state, STATE_VMS_ERROR_CHECK);
    pads[0].press = PDD_DGT_TA;
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_ENTRANCE_INIT2);
    CHECK_INT(game.flags, 0);
    race_hall_step(&game);
    CHECK_LOG("pad on;");
    CHECK_INT(game.state, STATE_ENTRANCE);
    begin(STATE_VMS_ERROR_CHECK);
    game.flags = GAME_RACED;
    race_hall_step(&game);
    race_hall_step(&game);
    CHECK_LOG("music later 10;pad on;");
}

TEST(a_hint_holds_the_entrance)
{
    begin(STATE_ENTRANCE);
    talking = TRUE;
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_HINT_BOX);
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_HINT_BOX);
    talking = FALSE;
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_HINT_BOX_WAIT);
    CHECK_LOG("pad off;");
    race_hall_step(&game);
    race_hall_step(&game);
    race_hall_step(&game);
    CHECK_LOG("%s", "");
    race_hall_step(&game);
    CHECK_LOG("pad on;release;");
    CHECK_INT(game.state, STATE_ENTRANCE);
}

TEST(the_race_window_picks_a_mode)
{
    begin(STATE_ENTRANCE);
    race_open_race_window();
    game.mode = 2;
    race_hall_step(&game);
    CHECK_LOG("release;suspend;modes;");
    CHECK_INT(game.camera.mode, RACE_CAMERA_HALL_FIXED);
    CHECK_INT(game.mode, RACE_RECORDED);
    CHECK_INT(places.step, 1);
    pads[0].press = PDD_DGT_TA;
    race_hall_step(&game);
    CHECK_INT(looks[0], LOOK_HIDDEN);
    CHECK_INT(looks[4], LOOK_HIDDEN);
    places.timer = MENU_PANEL_STEPS;
    race_hall_step(&game);
    CHECK_INT(looks[4], LOOK_PLAIN);
    CHECK_INT(places.step, 2);
    pads[0].press = 0;
    pad_press_repeat[0] = PDD_DGT_KD;
    race_hall_step(&game);
    CHECK_INT(looks[0], LOOK_PULSE_YELLOW);
    CHECK_INT(game.mode, 1);
    edit_mode = 1;
    pads[0].press = PDD_DGT_TA;
    race_hall_step(&game);
    CHECK_INT(game.mode, 1);
    CHECK_INT(game.state, STATE_RACE_WINDOW);
    edit_mode = 0;
    pad_press_repeat[0] = 0;
    race_hall_step(&game);
    CHECK_LOG("clear;");
    CHECK_INT(game.state, STATE_CUPS_WINDOW_INI);
}

TEST(the_race_window_goes_back)
{
    begin(STATE_RACE_WINDOW);
    panel = TRUE;
    game.flags = GAME_SUSPENDED;
    race_hall_step(&game);
    CHECK_INT(places.step, 2); /* the panel is up already */
    pad_press_repeat[0] = PDD_DGT_KU;
    pads[0].press = PDD_DGT_TA;
    world_log[0] = 0;
    race_hall_step(&game);
    CHECK_LOG("clear;release;resume;place 0;");
    CHECK_INT(game.state, STATE_ENTRANCE_RE_INIT);
    CHECK_INT(game.mode, RACE_RECORDED);
    CHECK_FLOAT(PLAYER(0)->pos.x, 2052.0F);
    CHECK_INT(panel, FALSE);
    places.places[7].state = 5;
    race_hall_step(&game);
    CHECK_INT(places.places[7].state, 0);
    CHECK_INT(game.state, STATE_ENTRANCE);
}

/* step the cups window with a press of button on the d-pad */
static int cup(int button)
{
    pad_press_repeat[0] = button;
    cups_window_step(&game);
    pad_press_repeat[0] = 0;
    return game.kind;
}

TEST(the_cups_window_hides_the_last_cup)
{
    begin(STATE_CUPS_WINDOW_INI);
    records.flags = 7;
    game.kind = 3;
    race_hall_step(&game);
    CHECK_LOG("courses 0;");
    CHECK_INT(game.kind, 0);
    CHECK_INT(looks[0], LOOK_PULSE);
    CHECK_INT(looks[1], LOOK_RED);
    CHECK_INT(looks[4], LOOK_HIDDEN);
    CHECK_INT(looks[5], LOOK_PLAIN);
    CHECK_INT(cup(PDD_DGT_KL), CUPS_WINDOW_BACK);
    CHECK_INT(stub_calls("race_records_draw"), 2);
    CHECK_INT(cup(PDD_DGT_KL), 3);
    CHECK_INT(looks[5], LOOK_PULSE_YELLOW);
    CHECK_INT(stub_calls("race_records_draw"), 2);
    CHECK_INT(cup(PDD_DGT_KR), CUPS_WINDOW_BACK);
    CHECK_INT(cup(PDD_DGT_KR), 0);
    CHECK_INT(cup(PDD_DGT_KR), 1);
    CHECK_INT(cup(PDD_DGT_KU), CUPS_WINDOW_BACK);
    CHECK_INT(cup(PDD_DGT_KD), 1);
    edit_mode = 1;
    CHECK_INT(cup(PDD_DGT_KD), 1);
    edit_mode = 0;
    records.flags = 15;
    game.kind = 3;
    CHECK_INT(cup(PDD_DGT_KR), 4);
    CHECK_INT(cup(0), 4);
    CHECK_INT(looks[4], LOOK_PULSE);
}

TEST(a_cup_opens_the_gardens)
{
    begin(STATE_CUPS_WINDOW);
    places.step = 1;
    game.kind = 2;
    pads[0].press = PDD_DGT_TA;
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_GARDEN_WINDOW_INI);
    CHECK_INT(game.flags, GAME_POLL_CARDS);
    CHECK_INT(game.kind, 2);
    begin(STATE_CUPS_WINDOW);
    places.step = 1;
    game.kind = CUPS_WINDOW_BACK;
    pads[0].press = PDD_DGT_TA;
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_RACE_WINDOW_INI);
    CHECK_INT(game.kind, 0);
}

TEST(the_garden_window_reads_the_cards_first)
{
    begin(STATE_GARDEN_WINDOW_INI);
    busy_cards = 1;
    race_hall_step(&game);
    CHECK_LOG("gardens;");
    race_hall_step(&game);
    CHECK_INT(places.step, 1);
    CHECK_INT(stub_calls("race_load_cards"), 0);
    busy_cards = 0;
    race_hall_step(&game);
    CHECK_INT(places.step, 2);
    CHECK_INT(stub_calls("race_load_cards"), 1);
    busy_cards = 1;
    race_hall_step(&game);
    CHECK_INT(places.step, 2);
    busy_cards = 0;
    race_hall_step(&game);
    CHECK_INT(places.step, 3);
    race_hall_step(&game);
    CHECK_INT(looks[0], LOOK_PULSE_YELLOW);
    pad_press_repeat[0] = PDD_DGT_KR;
    race_hall_step(&game);
    pad_press_repeat[0] = 0;
    pads[0].press = PDD_DGT_TA;
    race_hall_step(&game);
    CHECK_INT(looks[1], LOOK_PULSE);
    CHECK_INT(places.step, 4);
    busy_cards = 1;
    race_hall_step(&game);
    CHECK_INT(created, 0);
    busy_cards = 0;
    race_hall_step(&game);
    CHECK_INT(places.kind, GARDEN_STATION_SQUARE);
    CHECK_INT(created, 4);
    CHECK_INT(game.state, STATE_CHAO_WINDOW_INI);
}

TEST(the_garden_window_goes_back_or_opens_again)
{
    begin(STATE_GARDEN_WINDOW);
    places.step = 3;
    places.kind = GARDEN_WINDOW_BACK;
    game.flags = GAME_POLL_CARDS;
    pads[0].press = PDD_DGT_TA;
    garden_window_step(&game);
    CHECK_INT(game.state, STATE_CUPS_WINDOW_INI);
    CHECK_INT(game.flags, 0);
    CHECK_INT(places.kind, 0);
    begin(STATE_GARDEN_WINDOW);
    places.step = 3;
    enter(0, 0, 0);
    cards_changed = 1;
    pads[0].press = PDD_DGT_TA;
    garden_window_step(&game);
    CHECK_INT(game.state, STATE_GARDEN_WINDOW_INI);
    CHECK_INT(game.entry_count, 0);
}

/* the chao window over places ready by mask, in mode */
static void board(int mask, int mode)
{
    int i;

    begin(STATE_CHAO_WINDOW_INI);
    game.mode = mode;
    for (i = 0; i < RACE_LANES; i++) {
        places.places[i].flags = mask >> i & 1 ? ENTRANT_READY : 0;
    }
}

TEST(the_chao_window_starts_on_the_first_ready)
{
    board(0x0c, RACE_RECORDED);
    race_hall_step(&game);
    CHECK_LOG("entry;sprite 200 25 1;");
    CHECK_INT(places.cursor, 2);
    CHECK_INT(places.places[7].state, ENTRANT_BOARD);
    CHECK_INT(places.places[2].flags, ENTRANT_READY | ENTRANT_NAME);
    CHECK_INT(digit_value, 1);
    CHECK_FLOAT(digit.color.b, 0.875F);
    race_hall_step(&game);
    CHECK_INT(places.step, 2);
    world_log[0] = 0;
    race_hall_step(&game);
    CHECK_LOG("sound %d;sprite 200 25 1;", SE_PICK);
    CHECK_INT(places.places[2].state, ENTRANT_CURSOR);
    CHECK_INT(places.step, 5);
    /* none ready puts it on back */
    board(0, RACE_GROUP);
    race_hall_step(&game);
    CHECK_INT(places.cursor, BOARD_BACK);
    CHECK_INT(looks[1], LOOK_PULSE_YELLOW);
    CHECK_INT(digit_value, 8);
    CHECK_FLOAT(digit.color.r, 1.0F);
    race_hall_step(&game);
    CHECK_INT(places.step, 5);
}

TEST(a_single_entry_goes_to_start)
{
    board(0x0c, RACE_MATCHED);
    game.state = STATE_CHAO_WINDOW;
    places.step = 5;
    places.cursor = 2;
    places.kind = GARDEN_MYSTIC_RUINS;
    pads[0].press = PDD_DGT_TA;
    chao_window_step(&game);
    CHECK_INT(game.entries[0].kind, GARDEN_MYSTIC_RUINS);
    CHECK_INT(game.entries[0].index, 2);
    CHECK_INT(game.entry_count, 1);
    CHECK_INT(places.cursor, BOARD_START);
    CHECK_INT(places.places[2].state, ENTRANT_ENTERED);
    CHECK_INT(places.step, 4);
    world_log[0] = 0;
    pads[0].press = 0;
    chao_window_step(&game);
    /* the entered one is marked with the cursor away */
    CHECK_LOG("sprite 200 50 0;");
    CHECK_INT(looks[0], LOOK_PULSE_YELLOW);
    CHECK_INT(digit_value, 0);
    CHECK_FLOAT(digit.color.r, 1.0F);
    CHECK_FLOAT(digit.color.b, 0.0F);
    /* a second doesn't enter */
    places.cursor = 3;
    pads[0].press = PDD_DGT_TA;
    chao_window_step(&game);
    CHECK_INT(game.entry_count, 1);
    CHECK_INT(places.cursor, 3);
    /* start sends them once the cards are idle */
    places.cursor = BOARD_START;
    chao_window_step(&game);
    CHECK_INT(places.step, 6);
    busy_cards = 1;
    pads[0].press = PDD_DGT_TL;
    chao_window_step(&game);
    CHECK_INT(places.step, 7);
    CHECK_INT(game.state, STATE_CHAO_WINDOW);
    busy_cards = 0;
    chao_window_step(&game);
    CHECK_INT(game.state, STATE_CHAO_DEMO_0);
    CHECK_INT(removed, 8);
}

TEST(a_group_enters_and_takes_out)
{
    board(0xff, RACE_GROUP);
    game.state = STATE_CHAO_WINDOW;
    places.step = 5;
    places.cursor = 4;
    pads[0].press = PDD_DGT_TA;
    chao_window_step(&game);
    CHECK_INT(game.entry_count, 1);
    CHECK_INT(places.cursor, 4);
    CHECK_INT(places.step, 4);
    chao_window_step(&game); /* the same one enters once */
    CHECK_INT(game.entry_count, 1);
    CHECK_INT(places.places[4].state, ENTRANT_ENTERED);
    CHECK_INT(places.step, 5);
    pads[0].press = 0;
    pad_press_repeat[0] = PDD_DGT_KR;
    chao_window_step(&game);
    CHECK_INT(places.cursor, 6);
    CHECK_INT(places.step, 2);
    CHECK_INT(places.places[4].state, ENTRANT_ENTERED);
    pad_press_repeat[0] = 0;
    chao_window_step(&game);
    CHECK_INT(places.places[6].state, ENTRANT_CURSOR);
    pad_press_repeat[0] = PDD_DGT_KL;
    pads[0].press = PDD_DGT_TB; /* nothing entered here to take out */
    chao_window_step(&game);
    CHECK_INT(game.entry_count, 1);
    CHECK_INT(places.places[6].state, ENTRANT_BOARD);
    CHECK_INT(places.cursor, 4);
    CHECK_INT(places.step, 5);
    pad_press_repeat[0] = 0;
    chao_window_step(&game);
    CHECK_INT(game.entry_count, 0);
    CHECK_INT(game.entries[0].kind, ENTRY_RIVAL);
    CHECK_INT(game.entries[0].index, 8);
    CHECK_INT(places.step, 2);
}

TEST(the_board_holds_what_was_entered)
{
    board(0xff, RACE_GROUP);
    enter(0, 1, 0);
    enter(1, 1, 5);
    enter(2, 2, 6);
    places.kind = 1;
    race_hall_step(&game);
    race_hall_step(&game);
    CHECK_INT(places.places[0].state, ENTRANT_ENTERED);
    CHECK_INT(places.places[5].state, ENTRANT_ENTERED);
    CHECK_INT(places.places[6].state, ENTRANT_BOARD);
    CHECK_INT(places.step, 5); /* its first is entered, so none is picked */
    /* a full race takes no more */
    game.entry_count = 8;
    places.cursor = 1;
    pads[0].press = PDD_DGT_TA;
    chao_window_step(&game);
    CHECK_INT(game.entry_count, 8);
    places.places[3].flags |= ENTRANT_EGG;
    game.entry_count = 3;
    places.cursor = 3;
    chao_window_step(&game);
    CHECK_INT(game.entry_count, 3);
    places.step = 3;
    pads[0].press = 0;
    chao_window_step(&game);
    CHECK_INT(places.places[3].state, ENTRANT_BOARD);
}

TEST(the_board_slides_and_goes_back)
{
    board(0xff, RACE_GROUP);
    places.kind = 1;
    places.step = 5;
    pads[0].press = PDD_DGT_TL;
    chao_window_step(&game);
    CHECK_INT(places.kind, 0);
    CHECK_INT(game.state, STATE_CHAO_WINDOW_SLIDE);
    CHECK_INT(removed, 8);
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_CHAO_WINDOW_INI);
    CHECK_INT(created, 4);
    CHECK_INT(places.step, 0);
    places.step = 5;
    pads[0].press = PDD_DGT_TR;
    chao_window_step(&game);
    CHECK_INT(places.kind, 1);
    game.state = STATE_CHAO_WINDOW;
    places.cursor = BOARD_START;
    pads[0].press = PDD_DGT_TA;
    game.entry_count = 0;
    chao_window_step(&game);
    CHECK_INT(places.step, 5);
    pads[0].press = PDD_DGT_TB;
    chao_window_step(&game);
    CHECK_INT(game.state, STATE_CHAO_WINDOW);
    places.cursor = BOARD_BACK;
    pads[0].press = PDD_DGT_TA;
    edit_mode = 1;
    chao_window_step(&game);
    CHECK_INT(game.state, STATE_CHAO_WINDOW);
    edit_mode = 0;
    enter(0, 1, 1);
    chao_window_step(&game);
    CHECK_INT(game.state, STATE_GARDEN_WINDOW_INI);
    CHECK_INT(game.entry_count, 1); /* back keeps the entries */
    places.kind = ENTRY_CARD;
    places.step = 5;
    cards_changed = 1;
    chao_window_step(&game);
    CHECK_INT(game.entry_count, 0);
    CHECK_INT(stub_calls("menu_draw_drives"), 1);
}

/* the cursor at from, moved by button over places ready by mask */
static int moved(int mask, int from, int button)
{
    board(mask, RACE_GROUP);
    places.cursor = from;
    pad_press_repeat[0] = button;
    race_board_cursor(&game);
    return places.cursor;
}

TEST(the_cursor_goes_over_ready_places)
{
    /* right and left, round the row */
    CHECK_INT(moved(0xff, 0, PDD_DGT_KR), 2);
    CHECK_INT(moved(0xff, 6, PDD_DGT_KR), 0);
    CHECK_INT(moved(0x41, 0, PDD_DGT_KR), 6);
    CHECK_INT(moved(0x01, 0, PDD_DGT_KR), 0);
    CHECK_INT(moved(0xff, 7, PDD_DGT_KR), 1);
    CHECK_INT(moved(0xff, 0, PDD_DGT_KL), 6);
    CHECK_INT(moved(0x22, 1, PDD_DGT_KL), 5);
    CHECK_INT(moved(0x02, 1, PDD_DGT_KL), 1);
    /* start and back trade */
    CHECK_INT(moved(0xff, BOARD_START, PDD_DGT_KR), BOARD_BACK);
    CHECK_INT(moved(0xff, BOARD_BACK, PDD_DGT_KR), BOARD_START);
    CHECK_INT(moved(0xff, BOARD_START, PDD_DGT_KL), BOARD_BACK);
    CHECK_INT(moved(0xff, BOARD_BACK, PDD_DGT_KL), BOARD_START);
    /* down */
    CHECK_INT(moved(0xff, 2, PDD_DGT_KD), 3);
    CHECK_INT(moved(0x05, 0, PDD_DGT_KD), BOARD_START);
    CHECK_INT(moved(0x81, 0, PDD_DGT_KD), 7);
    CHECK_INT(moved(0x55, 4, PDD_DGT_KD), BOARD_BACK);
    CHECK_INT(moved(0xff, 3, PDD_DGT_KD), BOARD_START);
    CHECK_INT(moved(0xff, 5, PDD_DGT_KD), BOARD_BACK);
    CHECK_INT(moved(0xff, BOARD_START, PDD_DGT_KD), BOARD_START);
    /* up */
    CHECK_INT(moved(0xff, 3, PDD_DGT_KU), 2);
    CHECK_INT(moved(0x48, 3, PDD_DGT_KU), 6);
    CHECK_INT(moved(0xaa, 3, PDD_DGT_KU), 3);
    CHECK_INT(moved(0xff, 2, PDD_DGT_KU), 2);
    CHECK_INT(moved(0x0f, BOARD_BACK, PDD_DGT_KU), 3);
    CHECK_INT(moved(0x05, BOARD_START, PDD_DGT_KU), 2);
    CHECK_INT(moved(0, BOARD_START, PDD_DGT_KU), BOARD_START);
    board(0xff, RACE_GROUP);
    edit_mode = 1;
    pad_press_repeat[0] = PDD_DGT_KR;
    race_board_cursor(&game);
    CHECK_INT(places.cursor, 0);
}

TEST(the_board_fills_from_a_garden)
{
    static const int flags[4][2] = {{CHAO_GOLD | CHAO_PAL, ENTRANT_GOLD},
                                    {CHAO_PAL | CHAO_BEGG, ENTRANT_PAL},
                                    {CHAO_BEGG, ENTRANT_BEGG},
                                    {0, ENTRANT_EGG}};
    int i;

    begin(0);
    places.kind = GARDEN_EGG_CARRIER;
    garden_chao[GARDEN_EGG_CARRIER][1].type = CHAO_EGG;
    CHECK_INT(race_place_chao(&game, PLACE_BOARD), 1);
    CHECK_INT(created, 3);
    CHECK_PTR(made_of[1], &garden_chao[GARDEN_EGG_CARRIER][2]);
    CHECK_INT(places.places[1].flags, ENTRANT_HELD | ENTRANT_EGG);
    CHECK_INT(places.places[2].flags, ENTRANT_HELD);
    CHECK_INT(places.places[4].flags, 0);
    CHECK_PTR(MADE(1)->task.step, entrant_chao_start);
    CHECK_PTR(ENTRANT_VARS(MADE(1)->task.work)->entrant, &places.places[2]);
    CHECK_VEC(MADE(1)->task.work->pos, 2088.0F, 38.0F, 0.0F, 60.0F);
    for (i = 0; i < 4; i++) {
        begin(0);
        garden_chao[0][0].type = 0x80 | CHAO_EGG;
        garden_chao[0][0].flags = flags[i][0];
        race_board_fill(&game);
        CHECK_INT(places.places[0].flags, ENTRANT_HELD | flags[i][1]);
        CHECK_INT(created, 3);
        begin(0);
        places.kind = ENTRY_CARD;
        card_chao = 0x0b;
        game.chao[3].type = CHAO_EGG;
        game.chao[3].flags = flags[i][0];
        game.chao[1].type = CHAO_NOTHING;
        CHECK_INT(race_board_fill(&game), 1);
        CHECK_INT(created, 1);
        CHECK_PTR(made_of[0], &game.chao[0]);
        CHECK_INT(places.places[3].flags, ENTRANT_HELD | flags[i][1]);
        CHECK_INT(places.places[1].flags, 0);
    }
    game.places = NULL;
    CHECK_INT(race_place_chao(&game, PLACE_BOARD), 0);
    CHECK_INT(race_place_chao(&game, 9), 1);
}

TEST(the_starts_take_each_entry)
{
    int i;

    begin(0);
    game.kind = 3;
    enter(0, GARDEN_MYSTIC_RUINS, 1);
    enter(1, ENTRY_CARD, 2);
    game.chao[2].type = 0x81;
    game.chao[3].flags = CHAO_BEGG;
    CHECK_INT(race_place_chao(&game, PLACE_STARTS), 1);
    CHECK_INT(created, 8);
    CHECK_PTR(made_of[0], &garden_chao[GARDEN_MYSTIC_RUINS][1]);
    CHECK_PTR(made_of[1], &game.chao[2]);
    CHECK_INT(game.chao[2].type, 1);
    CHECK_PTR(made_of[2], &game.chao[0]);
    CHECK_PTR(made_of[3], &game.chao[1]);
    CHECK_PTR(made_of[4], &game.chao[3]);
    CHECK_PTR(made_of[7], &game.chao[6]);
    for (i = 0; i < 8; i++) {
        CHECK_VEC(MADE(i)->task.work->pos, 3.0F, i, 0.0F, 0.0F);
        CHECK_PTR(RACER_VARS(MADE(i)->task.work)->racer, &game.racers[i]);
        CHECK_INT(game.racers[i].flags, i == 4 ? RACER_LATE_START : 0);
    }
    CHECK_PTR(MADE(0)->task.step, race_chao_start);
    no_tasks = TRUE;
    CHECK_INT(race_place_chao(&game, PLACE_STARTS), 0);
}

TEST(a_chao_s_first_step_sets_it_up)
{
    begin(0);
    race_chao_start(SELF);
    CHECK_INT(stub_calls("race_chao_init"), 1);
    CHECK_PTR(SELF->step, race_chao_step);
    CHECK_PTR(SELF->destructor, race_chao_destroy);
    entrant_chao_start(SELF);
    CHECK_INT(stub_calls("entrant_chao_init"), 1);
    CHECK_PTR(SELF->step, entrant_chao_step);
    CHECK_PTR(SELF->destructor, entrant_chao_destroy);
}

static void skills(struct chao *of, int each)
{
    of->skills.run = of->skills.swim = each;
    of->skills.fly = of->skills.power = each;
}

TEST(the_gates_take_random_rivals)
{
    int i;

    begin(0);
    enter(1, ENTRY_CARD, 0);
    game.card_drives = 0;
    CHECK_INT(race_place_chao(&game, PLACE_GATES), 1);
    CHECK_INT(game.card_drives, 1);
    CHECK_INT(created, 8);
    CHECK_INT(rivals, 7);
    CHECK_PTR(made_of[1], &game.chao[0]);
    for (i = 0; i < 7; i++) {
        CHECK_PTR(asked[i].rival, &game.chao[1 + i]);
        CHECK_PTR(asked[i].source, NULL);
        CHECK_INT(asked[i].mode, RIVAL_RANDOM);
        CHECK_INT(asked[i].index, 1 + i);
    }
    CHECK_INT(game.entries[0].index, 1);
    CHECK_INT(game.entries[7].index, 7);
    CHECK_FLOAT(MADE(3)->task.work->pos.x, 21.0F);
    CHECK_PTR(ENTRANT_VARS(MADE(3)->task.work)->entrant, &places.places[3]);
    no_tasks = TRUE;
    CHECK_INT(race_place_chao(&game, PLACE_GATES), 0);
    /* with the last cup won, the first is a black egg's */
    begin(0);
    records.flags = RACE_KIND_WON(RACE_KIND_LAST);
    race_gates_fill(&game);
    CHECK_INT(asked[0].mode, RIVAL_BLACK_EGG);
    CHECK_INT(asked[1].mode, RIVAL_RANDOM_2);
    CHECK_INT(asked[7].mode, RIVAL_RANDOM_2);
    CHECK_INT(game.flags, 0);
}

TEST(the_gates_match_the_strongest)
{
    begin(0);
    game.mode = RACE_GROUP;
    enter(0, 0, 1);
    enter(1, ENTRY_CARD, 5);
    enter(2, 2, 0);
    skills(&garden_chao[0][1], 100);
    skills(&game.chao[5], 200);
    skills(&garden_chao[2][0], 200);
    race_gates_fill(&game);
    CHECK_INT(rivals, 5);
    CHECK_PTR(asked[0].source, &garden_chao[2][0]);
    CHECK_INT(asked[0].mode, RIVAL_VARIED);
    skills(&garden_chao[2][0], 9999);
    records.flags = RACE_KIND_WON(RACE_KIND_LAST);
    created = rivals = 0;
    made = 1;
    race_gates_fill(&game);
    CHECK_INT(asked[0].mode, RIVAL_BLACK_EGG);
    CHECK_INT(asked[1].mode, RIVAL_VARIED);
}

TEST(the_gates_match_the_best_with_eggs)
{
    static const int each[4] = {8999, 9000, 9999, 9998};
    static const int modes[4] = {RIVAL_VARIED, RIVAL_SILVER_EGG, RIVAL_GOLD_EGG,
                                 RIVAL_SILVER_EGG};
    int i;

    for (i = 0; i < 4; i++) {
        begin(0);
        game.mode = RACE_MATCHED;
        records.flags = RACE_KIND_WON(RACE_KIND_LAST);
        enter(0, ENTRY_CARD, 5);
        skills(&game.chao[5], each[i]);
        race_gates_fill(&game);
        CHECK_INT(asked[6].mode, modes[i]);
        CHECK_INT(asked[0].mode, i ? modes[i] : RIVAL_BLACK_EGG);
        CHECK_INT(game.flags, i ? GAME_RIVAL_3 : 0);
    }
}

TEST(the_gates_show_before_the_course)
{
    begin(STATE_CHAO_DEMO_0);
    race_hall_step(&game);
    CHECK_LOG("sound %d;", SE_TO_GATES);
    CHECK_INT(places.places[7].state, ENTRANT_GATES);
    CHECK_INT(game.flags, GAME_WATCH_CARDS);
    CHECK_INT(places.timer, 1);
    places.timer = 120;
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_CHAO_DEMO_1);
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_CHAO_DEMO_2);
    created = 0;
    made = 1;
    race_hall_step(&game);
    CHECK_INT(removed, 8);
    CHECK_INT(game.state, STATE_ENTRANCE_RE_INIT);
    CHECK_INT(game.flags, GAME_WATCH_CARDS | GAME_TO_COURSE);
    race_hall_step(&game);
    steps = 0;
    race_hall_step(&game);
    CHECK_INT(steps, 0); /* the step ends there */
    CHECK_INT(game.state, STATE_INIT);
    CHECK_INT(game.flags, GAME_WATCH_CARDS | GAME_CHANGE_ACT);
    CHECK_INT(game.camera.mode, RACE_CAMERA_WATCH);
    CHECK_INT(game.racers[7].state, RACER_TO_RESTART);
    CHECK_INT(removed, 16);
    CHECK_INT(created, 8);
    CHECK_INT(game.cheer.timer, 1200);
    begin(STATE_CHAO_DEMO_3);
    race_hall_step(&game);
    CHECK_INT(game.state, STATE_CHAO_DEMO_3);
}

TEST(the_course_shows_each_lane_then_starts)
{
    int i;

    begin(STATE_INIT);
    race_run(&game);
    CHECK_LOG("release;suspend;");
    CHECK_INT(game.camera.mode, RACE_CAMERA_AHEAD);
    CHECK_INT(game.racers[7].state, RACER_TO_WAIT);
    CHECK_INT(game.state, STATE_WAIT);
    for (i = 0; i < 46; i++) {
        race_run(&game);
    }
    CHECK_INT(game.lane, 0);
    game.camera_timer = 9;
    race_run(&game);
    CHECK_INT(game.lane, 1);
    CHECK_INT(game.camera_timer, 0);
    for (i = 0; i < 48 * 7 - 1; i++) {
        race_run(&game);
    }
    CHECK_INT(game.lane, 7);
    CHECK_INT(game.state, STATE_WAIT);
    race_run(&game);
    CHECK_LOG("release;sound %d;sound %d;", SE_START_1, SE_START_2);
    CHECK_INT(game.lane, 0);
    CHECK_INT(game.state, STATE_RACE);
    CHECK_INT(game.racers[7].state, RACER_TO_RACE);
    CHECK_INT(looks[0], LOOK_POP);
    CHECK_INT(game.flags, GAME_RACED | GAME_SUSPENDED);
    CHECK_INT(game.camera.mode, RACE_CAMERA_COURSE_FIXED);
}

TEST(a_leader_walks_until_the_crowd_cheers)
{
    int i;

    begin(STATE_RACE);
    enter(5, 0, 0); /* a race of rivals alone is over at once */
    game.cheer.timer = 60000;
    for (i = 0; i < 8; i++) {
        game.racers[i].state = RACER_RACING;
        game.racers[i].distance = 161.0F;
    }
    game.racers[1].distance = 160.0F;
    game.racers[2].state = RACER_WALKING;
    game.racers[3].state = RACER_RESTING;
    game.racers[4].state = RACER_WAITING;
    race_run(&game);
    CHECK_LOG("guide;");
    CHECK_INT(game.racers[0].state, RACER_TO_WALK);
    CHECK_INT(game.racers[1].state, RACER_RACING);
    CHECK_INT(game.racers[2].state, RACER_WALKING);
    CHECK_INT(game.racers[3].state, RACER_RESTING);
    CHECK_INT(game.racers[4].state, RACER_WAITING);
    CHECK_FLOAT(game.average_distance, 160.875F);
    CHECK_INT(stub_calls("race_clock_step"), 1);
    CHECK_INT(stub_calls("standings_update"), 1);
    /* once it has begun, or with the mean near, they race again */
    game.racers[0].state = RACER_RESTING;
    game.standings.lanes[0] = 2;
    game.standings.lanes[2] = 0;
    race_run(&game);
    CHECK_INT(game.racers[2].state, RACER_TO_RACE);
    CHECK_INT(game.racers[3].state, RACER_TO_RACE);
    CHECK_INT(game.racers[0].state, RACER_RESTING); /* the first rests on */
    CHECK_INT(game.racers[0].place, 2);
    CHECK_INT(game.racers[2].place, 0);
    game.average_distance = 0.0F;
    game.racers[1].distance = 500.0F;
    game.cheer.state = CHEER_CHEERING;
    game.racers[1].state = RACER_WALKING;
    race_run(&game);
    CHECK_INT(game.racers[1].state, RACER_TO_RACE);
}

TEST(a_race_ends_at_its_timeout)
{
    begin(STATE_RACE);
    enter(5, 0, 0); /* a race of rivals alone is over at once */
    game.cheer.timer = 60000;
    game.timer = RACE_TIMEOUT - 1;
    race_run(&game);
    CHECK_INT(game.state, STATE_RACE);
    race_run(&game);
    CHECK_INT(game.state, STATE_RACEEND);
}

TEST(a_winner_takes_the_camera_and_the_records)
{
    begin(STATE_RACE);
    game.kind = 1;
    game.lane = 5;
    enter(2, 0, 0);
    game.racers[2].distance = 2000.0F;
    game.racers[2].state = RACER_RACING;
    game.racers[2].place = 0;
    race_finish_racers(&game);
    CHECK_INT(game.racers[2].state, RACER_RACING);
    game.racers[2].distance = 2001.0F;
    race_finish_racers(&game);
    CHECK_INT(game.racers[2].state, RACER_FINISHING);
    CHECK_LOG("%s", "");
    at_target = 1;
    game.clock.time.seconds = 40;
    race_finish_racers(&game);
    CHECK_LOG("goal;sound %d;release;", SE_FINISH);
    CHECK_INT(looks[0], LOOK_POP + 1);
    CHECK_INT(game.racers[2].state, RACER_TO_GOAL);
    CHECK_INT(game.lane, 2);
    CHECK_INT(game.saved_lane, 5);
    CHECK_INT(game.camera.mode, RACE_CAMERA_FRONT);
    CHECK_INT(game.flags, GAME_WON | GAME_FIRST_WIN);
    CHECK_INT(records.flags, RACE_KIND_WON(1));
    CHECK_INT(record[2].race_times[1].seconds, 40);
    CHECK_INT(stub_calls("race_records_enter"), 1);
    CHECK_INT(game.state, STATE_RACEEND);
}

TEST(a_later_place_wins_nothing)
{
    begin(STATE_RACE);
    enter(2, 0, 0);
    enter(3, 0, 1);
    at_target = 1;
    game.racers[0].state = RACER_FINISHING; /* a rival, in first place */
    game.racers[2].state = RACER_FINISHING;
    race_finish_racers(&game);
    CHECK_LOG("goal;sound %d;release;", SE_FINISH);
    CHECK_INT(game.lane, 0);
    CHECK_INT(game.flags, 0);
    CHECK_INT(stub_calls("race_records_enter"), 1);
    CHECK_INT(game.state, STATE_RACE); /* lane 3 is still out */
    game.racers[3].state = RACER_AT_GOAL;
    race_finish_racers(&game);
    CHECK_INT(game.state, STATE_RACEEND);
    /* only a recorded race is won, and only once first */
    begin(STATE_RACE);
    enter(0, 0, 0);
    game.mode = RACE_GROUP;
    at_target = 1;
    game.racers[0].state = RACER_FINISHING;
    race_finish_racers(&game);
    CHECK_INT(game.flags, 0);
    game.mode = RACE_RECORDED;
    records.flags = 1;
    game.racers[0].state = RACER_FINISHING;
    race_finish_racers(&game);
    CHECK_INT(game.flags, GAME_WON);
}

TEST(the_late_come_home_as_it_ends)
{
    begin(STATE_RACEEND);
    enter(1, 0, 0);
    game.racers[1].distance = 1001.0F;
    game.racers[1].state = RACER_WALKING;
    game.racers[2].distance = 1000.0F;
    game.racers[2].state = RACER_RACING;
    game.timer = 98;
    race_run(&game);
    CHECK_INT(game.racers[1].state, RACER_FINISHING);
    CHECK_INT(game.racers[2].state, RACER_RACING);
    CHECK_LOG("%s", "");
    at_target = 1;
    race_run(&game);
    CHECK_LOG("fade out 35;");
    CHECK_INT(game.racers[1].state, RACER_TO_GOAL);
    CHECK_INT(stub_calls("race_records_enter"), 0);
    game.timer = 109;
    race_run(&game);
    CHECK_LOG("music off;");
    game.timer = 167;
    race_run(&game);
    CHECK_INT(game.state, STATE_RACEEND);
    race_run(&game);
    CHECK_INT(game.state, STATE_COMMENDATION_INI);
    CHECK_INT(game.racers[7].state, RACER_TO_PODIUM);
    CHECK_INT(stub_calls("racer_cancel_item"), 8);
}

TEST(a_win_is_commended)
{
    begin(STATE_COMMENDATION_INI);
    targets[8].y = 5.0F;
    game.kind = 3;
    game.flags = GAME_WON | GAME_FIRST_WIN | GAME_WATCH_CARDS;
    enter(0, 0, 0);
    race_run(&game);
    CHECK_LOG("music;sound %d;spin 3 15;get;fade in 47;", SE_WON);
    CHECK_INT(steps, 800);
    CHECK_INT(looks[0], LOOK_POP + 2);
    CHECK_INT(record[0].race_wins, 8);
    CHECK_INT(game.flags, GAME_WON | GAME_FIRST_WIN);
    CHECK_INT(game.state, STATE_COMMENDATION_2);
    CHECK_INT(game.result_lane, 8);
    begin(STATE_COMMENDATION_INI);
    game.flags = GAME_WON;
    enter(0, 0, 0);
    race_run(&game);
    CHECK_LOG("music;sound %d;spin 0 15;cool;fade in 47;", SE_WON);
}

/* whether a lost race of kind sounds, with won in the records */
static Bool sounds(int kind, int won, int mode)
{
    begin(STATE_COMMENDATION_INI);
    game.kind = kind;
    game.mode = mode;
    records.flags = won;
    race_run(&game);
    return strstr(world_log, "sound") != NULL;
}

TEST(a_loss_sounds_by_the_wrong_bits)
{
    CHECK_INT(sounds(0, 0, RACE_RECORDED), TRUE);
    CHECK_INT(sounds(0, 0, RACE_GROUP), FALSE);
    /* the flags are met with the kind itself, not with its bit */
    CHECK_INT(sounds(0, RACE_KIND_WON(0), RACE_RECORDED), TRUE);
    CHECK_INT(sounds(1, RACE_KIND_WON(0), RACE_RECORDED), FALSE);
    CHECK_INT(sounds(1, RACE_KIND_WON(1), RACE_RECORDED), TRUE);
}

TEST(the_changed_are_saved_one_by_one)
{
    begin(STATE_COMMENDATION_0);
    cards_remain = 0x10;
    enter(1, ENTRY_CARD, 4);
    enter(3, ENTRY_CARD, 5);
    game.racers[1].flags = game.racers[3].flags = RACER_CHANGED;
    race_run(&game);
    CHECK_LOG("save 4;");
    CHECK_INT(game.state, STATE_COMMENDATION_1);
    busy_cards = 1;
    race_run(&game);
    CHECK_INT(game.state, STATE_COMMENDATION_1);
    busy_cards = 0;
    race_run(&game);
    CHECK_INT(game.state, STATE_COMMENDATION_0);
    race_run(&game);
    CHECK_LOG("%s", "");
    CHECK_INT(game.state, STATE_COMMENDATION_2);
    CHECK_INT(game.flags, GAME_NOT_SAVED); /* its card is gone */
    CHECK_INT(game.racers[3].flags, 0);
    begin(STATE_COMMENDATION_0);
    cards_remain = 0xff;
    enter(1, ENTRY_CARD, 4);
    game.racers[1].chao = NULL;
    game.racers[1].flags = RACER_CHANGED;
    race_run(&game);
    CHECK_INT(game.flags, GAME_NOT_SAVED);
}

TEST(the_course_goes_back_to_the_hall)
{
    begin(STATE_COMMENDATION_2);
    act = ACT_COURSE;
    game.timer = 629;
    game.flags = GAME_SUSPENDED;
    game.places = NULL;
    CHECK_INT(race_game_step(&game), FALSE);
    CHECK_INT(game.state, STATE_COMMENDATION_2);
    CHECK_INT(stub_calls("collision_mesh_collect_all"), 0);
    CHECK_LOG("%s", ""); /* no marker either */
    edit_mode = 1;
    race_game_step(&game);
    CHECK_INT(game.timer, 0);
    edit_mode = 0;
    game.timer = 630;
    CHECK_INT(race_game_step(&game), TRUE);
    CHECK_LOG("clear;resume;marker 1;");
    CHECK_INT(game.state, STATE_ENTRANCE_INIT);
    CHECK_INT(game.flags, 0);
    CHECK_PTR(game.places, &places);
    CHECK_INT(stub_calls("racer_destroy_chao"), 8);
}

/* the camera in mode, with a press on pad */
static void steer(int mode, int pad, int press)
{
    memset(pads, 0, sizeof pads);
    pads[pad].press = press;
    game.camera.mode = mode;
    race_camera_input(&game);
}

TEST(the_pads_steer_the_course_s_camera)
{
    int i;

    begin(STATE_RACE);
    for (i = 0; i < 4; i++) {
        steer(RACE_CAMERA_WATCH, i, PDD_DGT_KR);
        CHECK_INT(game.lane, i + 1);
    }
    CHECK_INT(game.camera_timer, 4);
    game.lane = 7;
    steer(RACE_CAMERA_WATCH, 3, PDD_DGT_KR);
    CHECK_INT(game.lane, 0);
    steer(RACE_CAMERA_WATCH, 2, PDD_DGT_KL);
    CHECK_INT(game.lane, 7);
    steer(RACE_CAMERA_FOLLOW, 1, PDD_DGT_KL);
    CHECK_INT(game.lane, 6);
    CHECK_INT(game.camera_timer, 1);
    steer(RACE_CAMERA_FOLLOW, 1, PDD_DGT_KR);
    CHECK_INT(game.lane, 7);
    steer(RACE_CAMERA_WATCH, 1, PDD_DGT_KD);
    CHECK_INT(game.camera.mode, RACE_CAMERA_FOLLOW);
    steer(RACE_CAMERA_FOLLOW, 3, PDD_DGT_KU);
    CHECK_INT(game.camera.mode, RACE_CAMERA_WATCH);
    /* the cheer holds the lane for a step, and the editor always */
    game.flags = GAME_CHEERING;
    steer(RACE_CAMERA_WATCH, 0, PDD_DGT_KR);
    CHECK_INT(game.lane, 7);
    CHECK_INT(game.flags, 0);
    race_follow_previous(&game);
    game.flags = GAME_CHEERING;
    race_follow_previous(&game);
    race_follow_next(&game);
    CHECK_INT(game.lane, 6);
    edit_mode = 1;
    steer(RACE_CAMERA_FOLLOW, 0, PDD_DGT_KR);
    CHECK_INT(game.lane, 6);
}

TEST(the_camera_s_timer_moves_it_on)
{
    begin(STATE_RACE);
    game.camera_timer = 138;
    steer(RACE_CAMERA_COURSE_FIXED, 0, 0);
    CHECK_INT(game.camera.mode, RACE_CAMERA_COURSE_FIXED);
    steer(RACE_CAMERA_COURSE_FIXED, 0, 0);
    CHECK_INT(game.camera.mode, RACE_CAMERA_WATCH);
    CHECK_INT(game.camera_timer, 1);
    game.saved_lane = 6;
    game.camera_timer = 150;
    steer(RACE_CAMERA_FRONT, 0, 0);
    CHECK_INT(game.lane, 0);
    steer(RACE_CAMERA_FRONT, 0, 0);
    CHECK_INT(game.lane, 6);
    CHECK_INT(game.camera.mode, RACE_CAMERA_WATCH);
    CHECK_INT(game.racers[6].flags, RACER_NAMED); /* named as it leaves */
    game.state = STATE_COMMENDATION_INI;
    steer(RACE_CAMERA_WATCH, 0, 0);
    CHECK_INT(game.camera.mode, RACE_CAMERA_FINISH);
    CHECK_INT(game.camera.phase, 0);
}

/* whether the camera in mode names lane 0 at timer */
static Bool names(int mode, int timer)
{
    game.racers[0].flags = 0;
    game.camera_timer = timer;
    steer(mode, 0, 0);
    return game.racers[0].flags == RACER_NAMED;
}

TEST(the_camera_names_whom_it_follows)
{
    static const int modes[4] = {RACE_CAMERA_AHEAD, RACE_CAMERA_FRONT,
                                 RACE_CAMERA_FRONT_2, RACE_CAMERA_BEHIND};
    int i;

    begin(STATE_RACE);
    for (i = 0; i < 4; i++) {
        CHECK_INT(names(modes[i], 44), TRUE);
        CHECK_INT(names(modes[i], 45), FALSE);
    }
    CHECK_INT(names(RACE_CAMERA_FOLLOW, 30), FALSE);
    CHECK_INT(names(RACE_CAMERA_FOLLOW, 31), TRUE);
    CHECK_INT(names(RACE_CAMERA_FOLLOW, 107), TRUE);
    CHECK_INT(names(RACE_CAMERA_FOLLOW, 108), FALSE);
    CHECK_INT(names(RACE_CAMERA_WATCH, 31), FALSE);
    world_log[0] = 0;
    game.lane = 4;
    CHECK_INT(names(RACE_CAMERA_FINISH, 179), TRUE);
    CHECK_LOG("sound for %d;", SE_WINNER);
    CHECK_INT(game.lane, 0);
    CHECK_INT(names(RACE_CAMERA_FINISH, 180), FALSE);
    world_log[0] = 0;
    game.racers[0].voice = 1;
    steer(RACE_CAMERA_FOLLOW, 0, 0);
    CHECK_LOG("heading 0;");
}

/* step the cheer, with a press of a on pad or none at -1 */
static void cheer(int pad)
{
    memset(pads, 0, sizeof pads);
    if (pad >= 0) {
        pads[pad].press = PDD_DGT_TA;
    }
    race_cheer_step(&game.cheer, &game);
}

TEST(a_press_cheers_the_followed_lane)
{
    static const int sounds_of[8] = {SE_CHEER_0, SE_CHEER_1, SE_CHEER_2,
                                     SE_CHEER_3, SE_CHEER_4, SE_CHEER_5,
                                     SE_CHEER_6, SE_CHEER_7};
    int i;

    for (i = 0; i < 8; i++) {
        begin(STATE_RACE);
        game.cheer.timer = 100;
        game.lane = i;
        cheer(i % 4);
        CHECK_LOG("sound %d;", sounds_of[i]);
    }
    cheer(0);
    cheer(0);
    cheer(0);
    cheer(0);
    CHECK_LOG("%s", "");
    cheer(0);
    CHECK_LOG("sound %d;", SE_CHEER_7);
    game.cheer.sound_wait = 0;
    edit_mode = 1;
    cheer(0);
    cheer(-1);
    CHECK_LOG("%s", "");
}

/* have the crowd choose, by dice already thrown */
static int chosen(void)
{
    game.cheer.state = CHEER_WAIT;
    game.cheer.timer = 10;
    game.timer = 11;
    world_log[0] = 0;
    cheer(-1);
    return game.cheer.state == CHEER_CHOSEN ? game.cheer.lane : -1;
}

TEST(the_crowd_chooses_the_later_of_two_places)
{
    begin(STATE_RACE);
    game.standings.lanes[4] = 1;
    enter(1, 0, 0);
    DICE(0.25, 0.51);
    CHECK_INT(chosen(), 1);
    CHECK_LOG("release;sound %d;", SE_CONFIRM);
    CHECK_INT(game.lane, 1);
    CHECK_INT(game.camera.mode, RACE_CAMERA_FOLLOW);
    CHECK_INT(game.cheer.timer, 0);
    DICE(0.51, 0.25);
    CHECK_INT(chosen(), 1);
    /* a rival, half the time */
    DICE(0.0, 0.0, 0.49);
    CHECK_INT(chosen(), 0);
    DICE(0.0, 0.0, 0.5);
    CHECK_INT(chosen(), -1);
    /* none of these */
    enter(0, 0, 0);
    DICE(0.0);
    CHECK_INT(chosen(), 0);
    game.racers[0].state = RACER_AT_GOAL;
    CHECK_INT(chosen(), -1);
    game.racers[0].state = RACER_FINISHING;
    CHECK_INT(chosen(), -1);
    game.racers[0].state = RACER_WALKING;
    CHECK_INT(chosen(), -1);
    game.racers[0].state = RACER_RACING;
    game.racers[0].flags = RACER_CLIMBING;
    CHECK_INT(chosen(), -1);
    CHECK_LOG("%s", "");
    game.cheer.timer = 11;
    cheer(-1);
    CHECK_INT(game.cheer.state, CHEER_WAIT);
}

TEST(the_crowd_takes_the_last_once_the_rest_are_home)
{
    begin(STATE_RACE);
    enter(2, 0, 0);
    game.cheer.lane = 2;
    game.racers[6].state = RACER_AT_GOAL;
    CHECK_INT(chosen(), 7);
    /* but not when the one before was a rival */
    game.cheer.lane = 3;
    CHECK_INT(chosen(), 0);
}

TEST(a_press_starts_the_cheering)
{
    begin(STATE_RACE);
    game.cheer.state = CHEER_CHOSEN;
    game.cheer.lane = game.lane = 3;
    cheer(-1);
    CHECK_INT(stub_calls("sparkle_create_glint"), 1);
    CHECK_INT(game.cheer.state, CHEER_CHOSEN);
    cheer(2);
    CHECK_LOG("voice 3 0;effect 3;");
    CHECK_INT(game.cheer.state, CHEER_CHEERING);
    game.cheer.state = CHEER_CHOSEN;
    game.racers[3].flags = RACER_HELD;
    cheer(0);
    CHECK_LOG("voice 3 1;effect 3;");
    game.cheer.state = CHEER_CHOSEN;
    game.cheer.lane = game.lane = 6;
    cheer(0);
    CHECK_LOG("effect 6;");
    game.cheer.state = CHEER_CHOSEN;
    game.cheer.timer = 119;
    cheer(0);
    CHECK_INT(game.cheer.state, CHEER_DONE);
    game.cheer.state = CHEER_CHOSEN;
    game.cheer.timer = 0;
    game.lane = 5;
    cheer(0);
    CHECK_INT(game.cheer.state, CHEER_DONE);
    CHECK_LOG("%s", "");
    game.timer = 1000;
    DICE(0.5);
    cheer(0);
    CHECK_INT(game.cheer.state, CHEER_WAIT);
    CHECK_INT(game.cheer.timer, 1660);
}

TEST(five_rounds_of_three_end_the_cheering)
{
    int i;

    begin(STATE_RACE);
    game.cheer.state = CHEER_CHEERING;
    game.cheer.lane = 2;
    for (i = 0; i < 14; i++) {
        cheer(i % 4);
        CHECK_INT(game.cheer.state, CHEER_CHEERING);
        CHECK_INT(game.cheer.rounds, (i + 1) / 3);
    }
    CHECK_INT(game.racers[2].flags, RACER_CHEERED);
    CHECK_INT(game.flags, GAME_CHEERING);
    cheer(0);
    CHECK_INT(game.cheer.state, CHEER_DONE);
    CHECK_LOG("%s", "");
    /* or half a second without a round */
    begin(STATE_RACE);
    game.cheer.state = CHEER_CHEERING;
    for (i = 0; i < 31; i++) {
        cheer(-1);
    }
    CHECK_INT(game.cheer.state, CHEER_CHEERING);
    cheer(-1);
    CHECK_INT(game.cheer.state, CHEER_DONE);
    /* the last two lanes sound */
    begin(STATE_RACE);
    game.cheer.state = CHEER_CHEERING;
    game.cheer.lane = 6;
    game.cheer.sound_wait = 2;
    cheer(0);
    CHECK_LOG("%s", "");
    DICE(0.0);
    cheer(0);
    CHECK_LOG("sound %d;", SE_CHEER_6);
    game.cheer.lane = 7;
    DICE(0.0, 0.0, 0.5);
    cheer(0);
    CHECK_LOG("sound %d;", SE_CHEER_7);
}

TEST(a_best_time_is_recorded)
{
    struct race_time *best = &record[1].race_times[2];

    begin(STATE_RACE);
    game.kind = 2;
    enter(1, ENTRY_CARD, 0);
    game.clock.time.minutes = 1;
    game.clock.time.steps = 3;
    race_record_time(&game, 1);
    CHECK_INT(best->minutes, 1);
    CHECK_INT(best->steps, 3);
    CHECK_INT(game.racers[1].flags, RACER_CHANGED);
    game.racers[1].flags = 0;
    race_record_time(&game, 1); /* an equal one changes nothing */
    CHECK_INT(game.racers[1].flags, 0);
    game.clock.time.steps = 4;
    race_record_time(&game, 1);
    CHECK_INT(best->steps, 3);
    game.clock.time.steps = 2;
    game.entries[1].kind = 0;
    race_record_time(&game, 1);
    CHECK_INT(best->steps, 2);
    CHECK_INT(game.racers[1].flags, 0);
}

TEST(a_win_is_recorded_once)
{
    begin(STATE_COMMENDATION_INI);
    game.kind = 2;
    game.standings.lanes[0] = 5;
    enter(5, ENTRY_CARD, 1);
    game.flags = GAME_WATCH_CARDS;
    race_record_win(&game);
    CHECK_INT(record[5].race_wins, 0);
    CHECK_INT(game.flags, 0);
    game.flags = GAME_WON;
    record[5].race_wins = 1;
    race_record_win(&game);
    CHECK_INT(record[5].race_wins, 5);
    CHECK_INT(game.racers[5].flags, RACER_CHANGED);
    game.racers[5].flags = 0;
    race_record_win(&game);
    CHECK_INT(game.racers[5].flags, 0);
    game.racers[5].chao = NULL;
    race_record_win(&game);
    CHECK_INT(record[5].race_wins, 5);
}

TEST(the_entries_are_shuffled)
{
    int i, seen = 0;

    begin(0);
    for (i = 0; i < 8; i++) {
        enter(i, i & 1, i);
    }
    race_shuffle_entries(&game);
    for (i = 0; i < 8; i++) {
        CHECK_INT(game.entries[i].index, i);
    }
    DICE(0.999);
    race_shuffle_entries(&game);
    CHECK_INT(game.entries[0].index, 7);
    for (i = 1; i < 8; i++) {
        CHECK_INT(game.entries[i].index, i - 1);
    }
    DICE(0.3, 0.9, 0.1, 0.5, 0.7, 0.2);
    race_shuffle_entries(&game);
    for (i = 0; i < 8; i++) {
        CHECK_INT(game.entries[i].kind, game.entries[i].index & 1);
        seen |= 1 << game.entries[i].index;
    }
    CHECK_INT(seen, 0xff);
}

TEST(others_find_the_racers)
{
    NJS_POINT3 pos = {9.0F, 9.0F, 9.0F};

    begin(STATE_RACE);
    CHECK_INT(race_get_racer_pos(&pos, 8), 0);
    CHECK_INT(race_get_racer_pos(&pos, 7), 1);
    CHECK_VEC(pos, 70.0F, 1.0F, 2.0F, 0.0F);
    game.racers[0].work = NULL;
    CHECK_INT(race_get_racer_pos(&pos, 0), 0);
    chao[5].task = SELF;
    game.racers[2].chao = NULL;
    CHECK_INT(race_lane_of_task(SELF), 5);
    CHECK_INT(race_lane_of_task(NULL), -1);
    CHECK_INT(race_lane_of_task(&MADE(0)->task), -1);
    race_game_current = NULL;
    CHECK_INT(race_lane_of_task(SELF), -1);
    CHECK_INT(race_get_racer_pos(&pos, 7), 0);
    CHECK_FLOAT(pos.x, 70.0F);
}

TEST(the_marker_stands_over_the_followed)
{
    begin(STATE_RACE);
    game.lane = 3;
    race_draw_marker(&game);
    CHECK_LOG("marker 4;");
    CHECK_VEC(marked, 30.0F, 9.0F, 2.0F, 0.0F);
    game.racers[3].work = NULL;
    race_draw_marker(&game);
    game.lane = 0;
    game.state = STATE_COMMENDATION_INI;
    race_draw_marker(&game);
    game.state = STATE_COMMENDATION_2;
    race_draw_marker(&game);
    CHECK_LOG("%s", "");
}

TEST(the_player_is_suspended_once)
{
    begin(0);
    CHECK_INT(race_resume_player(&game), 0);
    CHECK_INT(race_suspend_player(&game), 1);
    CHECK_INT(race_suspend_player(&game), 0);
    CHECK_LOG("suspend;");
    CHECK_INT(race_resume_player(&game), 1);
    CHECK_INT(race_resume_player(&game), 0);
    CHECK_LOG("resume;");
    CHECK_INT(race_places_free(&game), 1);
    CHECK_INT(race_places_free(&game), 1);
    CHECK_LOG("free places;");
    no_places = TRUE;
    CHECK_INT(race_places_create(&game), 0);
    CHECK_PTR(game.places, NULL);
}

TEST(the_debug_page_prints_and_helps)
{
    begin(STATE_RACE);
    game.lane = 4;
    fun_0cb8c942(&game);
    CHECK_LOG("print 11 RACE;");
    fun_0cb8c956(&game);
    CHECK_INT(stub_calls("racer_print_motion"), 1);
    fun_0cb8c9e0(&game);
    CHECK_LOG("print 4 FLAG;print 6 VMS;");
    CHECK_INT(game.racers[4].flags, 0);
    record[4].race_wins = 3;
    pads[0].on = PDD_DGT_TY;
    pads[0].press = PDD_DGT_TL | PDD_DGT_TR;
    fun_0cb8c9e0(&game);
    CHECK_INT(game.racers[4].flags, RACER_CHEERED);
    CHECK_INT(record[4].skills.run, 9999);
    CHECK_INT(record[4].skills.swim, 9500);
    CHECK_INT(record[4].race_wins, 0);
    CHECK_INT(game.flags, GAME_WON);
}
