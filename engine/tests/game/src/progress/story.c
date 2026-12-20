/* the stories' tables, src/progress/story.c: each character's table and
 * length, the last story in place of every character's while it runs, no
 * story for the others, and the rows themselves: their scripts, stages,
 * acts, entrances and names */
#include "check.h"

#include <string.h>

#include "progress/story.c"

static const struct {
    int character;
    int length;
} lengths[] = {
    {CHARACTER_SONIC, 16}, {CHARACTER_TAILS, 12}, {CHARACTER_KNUCKLES, 12},
    {CHARACTER_AMY, 9},    {CHARACTER_E102, 9},   {CHARACTER_BIG, 8},
};

TEST(each_characters_table_and_length)
{
    int i;

    last_story = 0;
    for (i = 0; i < 6; i++) {
        CHECK(story_get_table(lengths[i].character) != NULL);
        CHECK_INT(story_get_length(lengths[i].character), lengths[i].length);
    }
    CHECK_PTR(story_get_table(CHARACTER_SONIC), sonic_story);
    CHECK_PTR(story_get_table(CHARACTER_TAILS), tails_story);
    CHECK_PTR(story_get_table(CHARACTER_KNUCKLES), knuckles_story);
    CHECK_PTR(story_get_table(CHARACTER_AMY), amy_story);
    CHECK_PTR(story_get_table(CHARACTER_E102), e102_story);
    CHECK_PTR(story_get_table(CHARACTER_BIG), big_story);
}

TEST(characters_without_a_story)
{
    static const int others[] = {CHARACTER_EGGMAN, CHARACTER_TIKAL,
                                 CHARACTER_COUNT, -1, 100};
    int i;

    last_story = 0;
    for (i = 0; i < 5; i++) {
        CHECK_PTR(story_get_table(others[i]), NULL);
        CHECK_INT(story_get_length(others[i]), 0);
    }
}

TEST(the_last_story_for_every_character)
{
    static const int all[] = {CHARACTER_SONIC, CHARACTER_EGGMAN,
                              CHARACTER_TAILS, CHARACTER_KNUCKLES,
                              CHARACTER_TIKAL, CHARACTER_AMY,
                              CHARACTER_E102,  CHARACTER_BIG,
                              -1,              100};
    static const int flags[] = {1, -1, 0x100};
    int f;
    int i;

    for (f = 0; f < 3; f++) {
        last_story = flags[f];
        for (i = 0; i < 10; i++) {
            CHECK_PTR(story_get_table(all[i]), last_story_sections);
            CHECK_INT(story_get_length(all[i]), 4);
        }
    }
}

/* every row of every table */
TEST(every_section_has_a_script_a_field_and_a_name_property)
{
    int i;

    for (i = -1; i < 6; i++) {
        struct story_section *table;
        int length;
        int s;

        last_story = i < 0;
        table = story_get_table(i < 0 ? 0 : lengths[i].character);
        length = story_get_length(i < 0 ? 0 : lengths[i].character);
        for (s = 0; s < length; s++) {
            int t;

            CHECK(table[s].script != NULL);
            CHECK(table[s].script != &script_idle);
            CHECK(table[s].stage == STAGE_STATION_SQUARE ||
                  table[s].stage == STAGE_EGG_CARRIER ||
                  table[s].stage == STAGE_EGG_CARRIER_INSIDE ||
                  table[s].stage == STAGE_MYSTIC_RUINS ||
                  table[s].stage == STAGE_PAST);
            CHECK(table[s].act <= 5);
            CHECK(table[s].entrance >= 0 && table[s].entrance <= 5);
            CHECK(table[s].name[0] != '\0');
            CHECK(strlen(table[s].name) < sizeof table[s].name);
            /* each section runs a script of its own */
            for (t = 0; t < s; t++) {
                CHECK(table[t].script != table[s].script);
            }
        }
    }
}

static void check_section(struct story_section *section,
                          struct story_script *script, int stage, int act,
                          int entrance, const char *name)
{
    CHECK_PTR(section->script, script);
    CHECK_INT(section->stage, stage);
    CHECK_INT(section->act, act);
    CHECK_INT(section->entrance, entrance);
    CHECK_STR(section->name, name);
}

TEST(the_stories_first_and_last_sections)
{
    last_story = 0;
    check_section(&sonic_story[0], &script_sonic_opening, STAGE_STATION_SQUARE,
                  3, 0, "OPENING  - CHAOS0");
    check_section(&sonic_story[15], &script_sonic_ending, STAGE_MYSTIC_RUINS,
                  0, 0, "ENDING");
    check_section(&tails_story[0], &script_tails_opening, STAGE_STATION_SQUARE,
                  3, 0, "OPENING  - BEACH");
    check_section(&tails_story[11], &script_tails_ending, STAGE_MYSTIC_RUINS,
                  0, 0, "ENDING");
    check_section(&knuckles_story[0], &script_knuckles_opening,
                  STAGE_MYSTIC_RUINS, 1, 0, "OPENING");
    check_section(&knuckles_story[11], &script_knuckles_ending2,
                  STAGE_MYSTIC_RUINS, 1, 0, "ENDING2");
    check_section(&amy_story[0], &script_amy_opening, STAGE_STATION_SQUARE, 0,
                  0, "OPENING  - MOVIE");
    check_section(&amy_story[8], &script_amy_zero, STAGE_EGG_CARRIER, 0, 0,
                  "ZERO");
    check_section(&e102_story[0], &script_e102_birth_e101, STAGE_MYSTIC_RUINS,
                  3, 0, "BIRTH    - E101");
    check_section(&e102_story[8], &script_e102_e101r, STAGE_EGG_CARRIER, 0, 0,
                  "E-101 R");
    check_section(&big_story[0], &script_big_opening, STAGE_MYSTIC_RUINS, 2, 0,
                  "OPENING");
    check_section(&big_story[7], &script_big_ending, STAGE_MYSTIC_RUINS, 2, 0,
                  "ENDING");
    check_section(&last_story_sections[0], &script_last_opening_1,
                  STAGE_MYSTIC_RUINS, 2, 0, "OPENING 1");
    check_section(&last_story_sections[2], &script_last_angry, STAGE_PAST, 2,
                  0, "CHAOS GET ANGRY");
    check_section(&last_story_sections[3], &script_last_chaos_emerald,
                  STAGE_MYSTIC_RUINS, 1, 0, "LAST CHAOS-EMERALD");
}

TEST(sections_entered_other_than_at_0)
{
    /* Sonic and Tails meet at the beach, Knuckles comes to the past and
     * to the deck and Chaos 6 by other ways */
    CHECK_INT(sonic_story[1].entrance, 1);
    CHECK_INT(sonic_story[13].entrance, 1);
    CHECK_PTR(sonic_story[13].script, &script_sonic_fire);
    CHECK_INT(knuckles_story[2].entrance, 1);
    CHECK_INT(knuckles_story[7].entrance, 5);
    CHECK_INT(knuckles_story[9].entrance, 1);
    CHECK_INT(knuckles_story[9].act, 5);
}

TEST(the_past_sections)
{
    static const struct {
        struct story_section *section;
        int act;
    } past[] = {
        {&sonic_story[13], 2},    {&tails_story[6], 0},
        {&knuckles_story[2], 0},  {&knuckles_story[5], 1},
        {&knuckles_story[8], 2},  {&amy_story[3], 0},
        {&e102_story[3], 1},      {&big_story[5], 1},
        {&last_story_sections[2], 2},
    };
    int i;

    for (i = 0; i < 9; i++) {
        CHECK_INT(past[i].section->stage, STAGE_PAST);
        CHECK_INT(past[i].section->act, past[i].act);
    }
}

TEST(the_idle_script_does_nothing)
{
    script_idle.init();
    script_idle.step(0);
    script_idle.step(-1);
    CHECK(script_idle.init == script_idle_init);
    CHECK(script_idle.step == script_idle_step);
}
