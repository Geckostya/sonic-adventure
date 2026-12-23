/* modules/al_race/game.c: what the race's objects ask of the game */
#include "check.h"

#include <ninja.h>
#include <sg_xpt.h>
#include <stdlib.h>
#include "al_main/chao.h"
#include "al_race/entrant.h"
#include "al_race/game.h"
#include "al_race/race_camera.h"
#include "al_race/racer.h"
#include "al_race/standings.h"
#include "chao/chao.h"
#include "sound/stream.h"
#include "system/util.h"

/* the image's voices come as zeros here, so the test writes its own */
#define const
#include "al_race/game.c"
#undef const

static struct race_game game;
static struct race_places places;
static int voice;
static char row[2][40];

int standings_lane(struct race_standings *standings, int rank)
{
    return standings->lanes[rank];
}

void stream_request_voice(int which)
{
    voice = which;
}

void njPrintC(Int loc, const char *text)
{
    row[(loc & 0xffff) - 5][loc >> 16] = text[0];
}

static void begin(void)
{
    race_game_current = &game;
    game.places = &places;
}

TEST(with_no_game_nothing_answers)
{
    int value = 9;

    CHECK_INT(race_get_kind(&value), 0);
    CHECK_INT(race_get_followed_lane(&value), 0);
    CHECK_INT(fun_0cb8b510(&value, 0), 0);
    CHECK_INT(fun_0cb8b566(), 0);
    CHECK_INT(race_get_entry_kind(&value, 0), 0);
    CHECK_INT(race_open_race_window(), 0);
    CHECK_INT(race_open_cups_window(), 0);
    CHECK_INT(race_open_garden_window(), 0);
    CHECK_INT(race_open_chao_window(), 0);
    CHECK_INT(fun_0cb8b7ea(), -1);
    CHECK_PTR(race_racer_at_place(0), NULL);
    CHECK_INT(fun_0cb8b860(0, 0), -1);
    CHECK_INT(race_cracker_kind(), 0);
    CHECK_INT(value, 9);
}

/* each window opens only from its own states */
TEST(a_window_opens_from_the_ones_beside_it)
{
    static const struct {
        int (*open)(void);
        int from[3], to;
    } windows[] = {
        {race_open_race_window,
         {STATE_ENTRANCE, STATE_CUPS_WINDOW, -1},
         STATE_RACE_WINDOW_INI},
        {race_open_cups_window,
         {STATE_RACE_WINDOW, STATE_GARDEN_WINDOW, -1},
         STATE_CUPS_WINDOW_INI},
        {race_open_garden_window,
         {STATE_CUPS_WINDOW, STATE_GARDEN_WINDOW, STATE_CHAO_WINDOW},
         STATE_GARDEN_WINDOW_INI},
        {race_open_chao_window,
         {STATE_GARDEN_WINDOW, -1, -1},
         STATE_CHAO_WINDOW_INI},
    };
    int window, state, i;

    begin();
    for (window = 0; window < 4; window++) {
        for (state = 0; state <= STATE_COMMENDATION_2; state++) {
            int opens = 0;

            for (i = 0; i < 3; i++) {
                opens |= state == windows[window].from[i];
            }
            game.state = state;
            game.timer = places.step = places.timer = 5;
            CHECK_INT(windows[window].open(), opens);
            CHECK_INT(game.state, opens ? windows[window].to : state);
            CHECK_INT(game.timer, opens ? 0 : 5);
            CHECK_INT(places.step, opens ? 0 : 5);
            CHECK_INT(places.timer, opens ? 0 : 5);
        }
    }
    game.places = NULL; /* it says it opened, and stays shut */
    game.state = STATE_ENTRANCE;
    CHECK_INT(race_open_race_window(), 1);
    CHECK_INT(game.state, STATE_ENTRANCE);
}

TEST(the_game_answers)
{
    static struct chao record;
    static struct alife_chao chao;
    int value;

    begin();
    game.kind = 4;
    game.lane = 6;
    places.timer = 77;
    CHECK_INT(race_get_kind(&value), 1);
    CHECK_INT(value, 4);
    CHECK_INT(race_get_followed_lane(&value), 1);
    CHECK_INT(value, 6);
    CHECK_INT(fun_0cb8b510(&value, 0), 1);
    CHECK_INT(value, 77);
    CHECK_INT(fun_0cb8b510(&value, 1), 0);
    game.standings.lanes[3] = 5;
    game.racers[5].lane = 5;
    game.racers[5].distance = 12.7F;
    game.racers[5].chao = &chao;
    chao.record = &record;
    record.skills.run = 1;
    record.skills.swim = 2;
    record.skills.fly = 3;
    record.skills.power = 4;
    CHECK_INT(fun_0cb8b860(3, 0), 5);
    CHECK_INT(fun_0cb8b860(3, 1), 12);
    for (value = 2; value < 6; value++) {
        CHECK_INT(fun_0cb8b860(3, value), value - 1);
    }
    CHECK_INT(fun_0cb8b860(3, 6), -1);
}

TEST(an_entry_s_kind)
{
    int kind, value;

    begin();
    for (kind = 0; kind < 8; kind++) {
        game.entries[2].kind = kind;
        value = 99;
        CHECK_INT(race_get_entry_kind(&value, 2), kind <= ENTRY_RIVAL);
        CHECK_INT(value, kind <= ENTRY_RIVAL ? kind : 99);
    }
}

TEST(crackers_for_the_first_three)
{
    int i;

    begin();
    for (i = 0; i < RACE_LANES; i++) {
        game.standings.lanes[i] = RACE_LANES - 1 - i;
        game.entries[i].kind = ENTRY_RIVAL;
    }
    CHECK_INT(race_cracker_kind(), 0);
    game.entries[4].kind = ENTRY_CARD; /* fourth */
    CHECK_INT(race_cracker_kind(), 0);
    game.entries[5].kind = ENTRY_CARD;
    CHECK_INT(race_cracker_kind(), 1);
    game.entries[7].kind = GARDEN_EGG_CARRIER;
    CHECK_INT(race_cracker_kind(), 2);
}

TEST(each_group_of_voices_keeps_its_first_apart)
{
    int group, i;

    for (i = 0; i < 18; i++) {
        race_voice_list[i] = 100 + i;
    }
    for (i = 0; i < 500; i++) {
        for (group = 0; group < 6; group++) {
            const struct race_voices *voices = &race_voice_groups[group];
            int start = 100 + (int)(voices->voices - race_voice_list);

            race_request_voice(group, 0);
            CHECK(voice >= start && voice < start + voices->first);
            race_request_voice(group, 1);
            CHECK(voice >= start + voices->first &&
                  voice < start + voices->count);
        }
    }
    voice = 0;
    race_request_voice(6, 0);
    CHECK_INT(voice, 0);
}

TEST(bits_print_from_the_lowest)
{
    Uint32 bits = 0x80000005;

    race_print_bits32(&bits, 1, 5);
    CHECK_STR(row[0] + 1, "OXOXXXXXXXXXXXXXXXXXXXXXXXXXXXXO");
    CHECK_INT(row[1][1], '^');
    CHECK_INT(row[1][2], 0);
    CHECK_INT(row[1][29], '^');
    memset(row, 0, sizeof row);
    race_print_bits8(&bits, 0, 5);
    CHECK_STR(row[0], "OXOXXXXX");
    memset(row, 0, sizeof row);
    race_print_bits16(&bits, 0, 5);
    CHECK_STR(row[0], "OXOXXXXXXXXXXXXX");
}
