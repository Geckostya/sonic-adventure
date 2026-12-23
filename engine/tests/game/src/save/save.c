/* saves, src/save/save.c: a new game's defaults, the progress's store and
 * load through a save, the save's CRC-16, and the port's toggles kept in
 * its flags. the minigames' resets are the test's own, which mark what they
 * were given */
#include <string.h>

#include "check.h"

#include "save/save.c"

/* the game's progress, which a save keeps and loads */
int play_time;
Sint8 lives;
int save_slot;
Uint8 event_flags[FLAG_COUNT];
Sint8 events_played[EVENT_COUNT];
Uint8 dat_8c7a2718[CHARACTER_COUNT];
Sint8 stage_clears[CHARACTER_COUNT][STAGE_COUNT];
struct story_record story_records[CHARACTER_COUNT];
int port_toggles[TOGGLES];
int port_chosen[TOGGLES];

static int character = CHARACTER_SONIC;
static int character_set = -1;
int get_character(void)
{
    return character;
}
void set_character_number(Sint16 number)
{
    character_set = number;
}

static int icecap_resets, sunaboard_resets, cart_resets, ring_resets;
void board_reset_icecap_scores(struct save *save)
{
    icecap_resets++;
    save->icecap_scores[0].score[0] = 111;
}
void board_reset_sunaboard_scores(struct save *save)
{
    sunaboard_resets++;
    save->sunaboard_scores[1].score[2] = 222;
}
void cart_reset_times(struct save *save)
{
    cart_resets++;
    save->cart_times[5].time[4].frames = 33;
}
void ring_reset(void)
{
    ring_resets++;
}

/* CRC-16/X-25, written apart from save.c's: reflected 0x1021, from 0xffff,
 * the result inverted */
static Uint16 crc_x25(const Uint8 *bytes, size_t length)
{
    Uint32 crc = 0xffff;
    size_t i;
    int bit;

    for (i = 0; i < length; i++) {
        for (bit = 0; bit < 8; bit++) {
            Uint32 mix = (crc ^ (bytes[i] >> bit)) & 1;

            crc >>= 1;
            if (mix) {
                crc ^= 0x8408;
            }
        }
    }
    return (Uint16)~crc;
}

static Uint16 expected_checksum(const struct save *save)
{
    return crc_x25((const Uint8 *)save + sizeof save->checksum,
                   sizeof *save - sizeof save->checksum);
}

static void check_new_game(const struct save *save)
{
    int i;

    CHECK_INT(save->play_time, 0);
    for (i = 0; i < SAVE_STAGES; i++) {
        CHECK_INT(save->stage_scores[i], 0);
        CHECK_INT(save->stage_rings[i], 0);
    }
    /* the least times start at 99'59"59, E-102's most-left times at 0 */
    for (i = 0; i < LEAST_TIMES; i++) {
        CHECK_INT(save->stage_times[i].minutes, 99);
        CHECK_INT(save->stage_times[i].seconds, 59);
        CHECK_INT(save->stage_times[i].frames, 59);
    }
    for (i = LEAST_TIMES; i < SAVE_STAGE_TIMES; i++) {
        CHECK_INT(save->stage_times[i].minutes, 0);
        CHECK_INT(save->stage_times[i].seconds, 0);
        CHECK_INT(save->stage_times[i].frames, 0);
    }
    CHECK_INT(save->shooting1_scores[0].score[0], 8000);
    CHECK_INT(save->shooting1_scores[1].score[2], 3000);
    CHECK_INT(save->shooting2_scores[0].score[1], 15000);
    CHECK_INT(save->shooting2_scores[1].score[0], 20000);
    CHECK_INT(save->mole_scores.score[0], 2000);
    CHECK_INT(save->mole_scores.score[1], 1500);
    CHECK_INT(save->mole_scores.score[2], 1000);
    /* Sonic's trial: 12'00, 13'30, 15'00. E-102's runs the other way: the
     * most time left first */
    CHECK_INT(save->trial_times[0].time[0].minutes, 12);
    CHECK_INT(save->trial_times[0].time[1].seconds, 30);
    CHECK_INT(save->trial_times[4].time[0].minutes, 4);
    CHECK_INT(save->trial_times[4].time[2].minutes, 3);
    CHECK_INT(save->trial_times[5].time[2].seconds, 45);
    /* the minigames' own resets ran on it */
    CHECK_INT(save->icecap_scores[0].score[0], 111);
    CHECK_INT(save->sunaboard_scores[1].score[2], 222);
    CHECK_INT(save->cart_times[5].time[4].frames, 33);
    for (i = 0; i < SAVE_CHARACTERS; i++) {
        CHECK_INT(save->lives[i], LIVES_START);
    }
    /* Sonic alone is playable, and starts in Station Square */
    for (i = 0; i < FLAG_COUNT / 8; i++) {
        CHECK_INT((Uint8)save->event_flags[i],
                  i == FLAG_PLAYABLE_SONIC / 8 ? 1 << FLAG_PLAYABLE_SONIC % 8
                                                : 0);
    }
    CHECK_INT(save->story_records[CHARACTER_SONIC].stage_act,
              STAGE_ACT(STAGE_STATION_SQUARE, 0));
    CHECK_INT(save->story_records[CHARACTER_TAILS].stage_act, 0);
    CHECK_INT(save->stage, NO_STAGE);
    CHECK_INT(save->character, 0);
    CHECK_INT(save->checksum, expected_checksum(save));
}

/* ---- new games ---- */

TEST(reset_all_writes_a_new_game_to_every_save)
{
    int i;

    memset(saves, 0x77, sizeof saves);
    save_reset_all();
    for (i = 0; i < SAVE_COUNT; i++) {
        check_new_game(&saves[i]);
    }
    CHECK(save_check_all(saves));
    CHECK_INT(icecap_resets, 1);
    CHECK_INT(sunaboard_resets, 1);
    CHECK_INT(cart_resets, 1);
    CHECK_INT(ring_resets, 1);
}

TEST(reset_writes_a_new_game_to_the_slot_alone)
{
    memset(saves, 0x77, sizeof saves);
    save_slot = 1;
    save_reset();
    check_new_game(&saves[1]);
    CHECK_INT((Uint8)saves[0].flags, 0x77);
    CHECK_INT((Uint8)saves[2].stage_scores[0], 0x77);
    CHECK_INT(ring_resets, 1);
}

TEST(reset_of_the_last_slot)
{
    save_slot = SAVE_COUNT - 1;
    save_reset();
    check_new_game(&saves[SAVE_COUNT - 1]);
    CHECK_INT(saves[0].checksum, 0);
}

TEST(a_new_game_keeps_the_toggles_on_at_its_reset)
{
    port_toggles[TOGGLE_WIDE] = TRUE;
    save_reset_all();
    CHECK_INT(saves[0].flags, SAVE_WIDE);
    port_toggles[TOGGLE_WIDE] = FALSE;
    port_toggles[TOGGLE_FAST] = TRUE;
    save_slot = 2;
    save_reset();
    CHECK_INT(saves[2].flags, SAVE_FAST);
    CHECK_INT(saves[2].checksum, expected_checksum(&saves[2]));
    /* the readout's toggle has no bit */
    port_toggles[TOGGLE_FAST] = FALSE;
    port_toggles[TOGGLE_READOUT] = TRUE;
    save_reset();
    CHECK_INT(saves[2].flags, 0);
}

/* ---- the checksum ---- */

TEST(the_checksum_is_crc_16_x25_of_all_but_itself)
{
    int i;

    for (i = 0; i < (int)sizeof saves[0]; i++) {
        ((Uint8 *)&saves[0])[i] = (Uint8)(i * 7 + 3);
    }
    CHECK_INT(save_checksum(&saves[0]), expected_checksum(&saves[0]));
    /* the reference's own check value: CRC-16/X-25 of "123456789" */
    CHECK_INT(crc_x25((const Uint8 *)"123456789", 9), 0x906e);
}

TEST(the_checksum_reads_neither_word_of_itself)
{
    Uint16 crc;

    save_reset_all();
    crc = save_checksum(&saves[0]);
    saves[0].checksum = 0xdeadbeef;
    CHECK_INT(save_checksum(&saves[0]), crc);
}

TEST(every_byte_of_a_save_changes_its_checksum)
{
    /* a property: a CRC catches each single bit flipped */
    Uint16 crc;
    size_t i;

    save_reset_all();
    crc = saves[0].checksum;
    for (i = sizeof saves[0].checksum; i < sizeof saves[0]; i += 7) {
        ((Uint8 *)&saves[0])[i] ^= 0x10;
        CHECK(save_checksum(&saves[0]) != crc);
        ((Uint8 *)&saves[0])[i] ^= 0x10;
    }
    CHECK_INT(save_checksum(&saves[0]), crc);
}

TEST(check_all_finds_a_bad_save_anywhere)
{
    int i;

    save_reset_all();
    CHECK(save_check_all(saves));
    for (i = 0; i < SAVE_COUNT; i++) {
        saves[i].play_time++;
        CHECK(!save_check_all(saves));
        saves[i].play_time--;
    }
    /* a checksum with only its high half changed still matches: the
     * compare takes the low 16 bits */
    saves[1].checksum |= 0xabcd0000;
    CHECK(save_check_all(saves));
    saves[1].checksum ^= 1;
    CHECK(!save_check_all(saves));
}

TEST(check_all_of_all_zero_saves_fails)
{
    /* zeros' CRC isn't zero */
    memset(saves, 0, sizeof saves);
    CHECK(!save_check_all(saves));
}

TEST(check_all_reads_three_saves_from_where_it_starts)
{
    static struct save four[SAVE_COUNT + 1];
    int i;

    save_reset_all();
    for (i = 0; i < SAVE_COUNT; i++) {
        four[i + 1] = saves[i];
    }
    /* the first is bad, the last three good */
    CHECK(!save_check_all(four));
    CHECK(save_check_all(four + 1));
}

/* ---- store and load ---- */

static void play_some(void)
{
    int i;

    play_time = 123456;
    lives = 9;
    stage_last_cleared = STAGE_ACT(STAGE_CASINO, 1);
    for (i = 0; i < FLAG_COUNT; i++) {
        event_flags[i] = (i % 3 == 0);
    }
    for (i = 0; i < EVENT_COUNT; i++) {
        events_played[i] = (i % 5 == 1);
    }
    for (i = 0; i < CHARACTER_COUNT; i++) {
        int s;

        dat_8c7a2718[i] = (Uint8)(0x80 + i);
        story_records[i].time = (Sint8)i;
        story_records[i].unk_01 = 0x55;
        story_records[i].seq = (Sint16)(-1 - i);
        story_records[i].section = (Sint16)(100 + i);
        story_records[i].entrance = (Sint16)(i * 3);
        story_records[i].stage_act = (Uint16)(0x1000 + i);
        story_records[i].wait_at = (Uint16)(0xff00 + i);
        for (s = 0; s < STAGE_COUNT; s++) {
            stage_clears[i][s] = (Sint8)(i * STAGE_COUNT + s);
        }
    }
}

static void forget_progress(void)
{
    play_time = 0;
    lives = 0;
    stage_last_cleared = 0;
    memset(event_flags, 0x7, sizeof event_flags);
    memset(events_played, 0x7, sizeof events_played);
    memset(dat_8c7a2718, 0, sizeof dat_8c7a2718);
    memset(story_records, 0, sizeof story_records);
    memset(stage_clears, 0, sizeof stage_clears);
}

TEST(store_packs_the_progress_and_seals_it)
{
    int i;

    save_reset_all();
    save_slot = 2;
    character = CHARACTER_KNUCKLES;
    play_some();
    save_store();
    CHECK_INT(saves[2].play_time, 123456);
    CHECK_INT(saves[2].character, CHARACTER_KNUCKLES);
    CHECK_INT(saves[2].stage, STAGE_ACT(STAGE_CASINO, 1));
    /* Knuckles' lives are the save's third */
    CHECK_INT(saves[2].lives[2], 9);
    CHECK_INT(saves[2].lives[0], LIVES_START);
    /* flags 0, 3, 6: bits 0, 3 and 6 of the first byte */
    CHECK_INT((Uint8)saves[2].event_flags[0], 0x49);
    CHECK_INT((Uint8)saves[2].events_played[0], 0x42);
    for (i = 0; i < CHARACTER_COUNT; i++) {
        CHECK_INT(saves[2].unk_2e0[i], 0x80 + i);
        CHECK_INT(saves[2].story_records[i].seq, -1 - i);
        CHECK_INT(saves[2].story_records[i].wait_at, 0xff00 + i);
        CHECK_INT(saves[2].stage_clears[i][STAGE_COUNT - 1],
                  (Sint8)(i * STAGE_COUNT + STAGE_COUNT - 1));
    }
    CHECK(save_check_all(saves));
    /* the other saves are as they were */
    check_new_game(&saves[0]);
    check_new_game(&saves[1]);
}

TEST(store_keeps_the_saves_records_it_doesnt_touch)
{
    save_reset_all();
    save_slot = 0;
    saves[0].stage_scores[3] = 4567;
    saves[0].trial_times[2].time[1].minutes = 1;
    saves[0].flags = SAVE_NO_MESSAGES;
    saves[0].unk_259[1] = 0x42;
    play_some();
    save_store();
    CHECK_INT(saves[0].stage_scores[3], 4567);
    CHECK_INT(saves[0].trial_times[2].time[1].minutes, 1);
    CHECK_INT(saves[0].flags, SAVE_NO_MESSAGES);
    CHECK_INT(saves[0].unk_259[1], 0x42);
}

TEST(store_keeps_a_story_records_unknown_byte_from_the_save)
{
    save_reset_all();
    saves[0].story_records[3].unk_01 = 0x21;
    play_some();
    save_store();
    CHECK_INT(saves[0].story_records[3].unk_01, 0x21);
    forget_progress();
    save_load();
    /* and a load leaves the progress's own */
    CHECK_INT(story_records[3].unk_01, 0);
}

TEST(store_packs_only_flags_of_exactly_one)
{
    save_reset_all();
    memset(event_flags, 0, sizeof event_flags);
    memset(events_played, 0, sizeof events_played);
    event_flags[8] = 1;
    event_flags[9] = 2;
    event_flags[10] = 0xff;
    events_played[EVENT_COUNT - 1] = 1;
    events_played[EVENT_COUNT - 2] = -1;
    save_store();
    CHECK_INT((Uint8)saves[0].event_flags[1], 0x01);
    CHECK_INT((Uint8)saves[0].events_played[EVENT_COUNT / 8 - 1], 0x80);
    /* the bit FLAG_PLAYABLE_SONIC had in the new game is gone: the store
     * packs every flag anew */
    CHECK_INT((Uint8)saves[0].event_flags[FLAG_PLAYABLE_SONIC / 8], 0);
}

TEST(each_characters_lives_go_to_its_own_place)
{
    static const struct {
        int character, place;
    } places[] = {
        {CHARACTER_SONIC, 0},    {CHARACTER_EGGMAN, 0}, {CHARACTER_TAILS, 1},
        {CHARACTER_KNUCKLES, 2}, {CHARACTER_TIKAL, 0},  {CHARACTER_AMY, 3},
        {CHARACTER_E102, 4},     {CHARACTER_BIG, 5},
    };
    int i, j;

    for (i = 0; i < 8; i++) {
        save_reset_all();
        character = places[i].character;
        lives = (Sint8)(20 + i);
        save_store();
        for (j = 0; j < SAVE_CHARACTERS; j++) {
            CHECK_INT(saves[0].lives[j],
                      j == places[i].place ? 20 + i : LIVES_START);
        }
    }
}

TEST(store_then_load_gives_the_progress_back)
{
    Uint8 flags[FLAG_COUNT];
    Sint8 played[EVENT_COUNT];
    Sint8 clears[CHARACTER_COUNT][STAGE_COUNT];
    int i;

    save_reset_all();
    save_slot = 1;
    character = CHARACTER_AMY;
    play_some();
    memcpy(flags, event_flags, sizeof flags);
    memcpy(played, events_played, sizeof played);
    memcpy(clears, stage_clears, sizeof clears);
    save_store();
    forget_progress();
    save_load();
    CHECK_INT(play_time, 123456);
    CHECK_INT(lives, 9);
    CHECK_INT(stage_last_cleared, STAGE_ACT(STAGE_CASINO, 1));
    CHECK_MEM(event_flags, flags, sizeof flags);
    CHECK_MEM(events_played, played, sizeof played);
    CHECK_MEM(stage_clears, clears, sizeof clears);
    for (i = 0; i < CHARACTER_COUNT; i++) {
        CHECK_INT(dat_8c7a2718[i], 0x80 + i);
        CHECK_INT(story_records[i].time, i);
        CHECK_INT(story_records[i].seq, -1 - i);
        CHECK_INT(story_records[i].section, 100 + i);
        CHECK_INT(story_records[i].entrance, i * 3);
        CHECK_INT(story_records[i].stage_act, 0x1000 + i);
        CHECK_INT(story_records[i].wait_at, 0xff00 + i);
    }
}

TEST(load_of_a_new_game_gives_its_flags_and_story)
{
    int i;

    save_reset_all();
    forget_progress();
    save_load();
    for (i = 0; i < FLAG_COUNT; i++) {
        CHECK_INT(event_flags[i], i == FLAG_PLAYABLE_SONIC);
    }
    for (i = 0; i < EVENT_COUNT; i++) {
        CHECK_INT(events_played[i], 0);
    }
    CHECK_INT(story_records[CHARACTER_SONIC].stage_act,
              STAGE_ACT(STAGE_STATION_SQUARE, 0));
    CHECK_INT(stage_last_cleared, NO_STAGE);
    CHECK_INT(lives, LIVES_START);
    CHECK_INT(play_time, 0);
}

TEST(load_unpacks_a_whole_byte_of_flags_its_top_bit_too)
{
    save_reset_all();
    saves[0].event_flags[2] = (Sint8)0x81;
    saves[0].events_played[0] = (Sint8)0xff;
    save_load();
    CHECK_INT(event_flags[16], 1);
    CHECK_INT(event_flags[17], 0);
    CHECK_INT(event_flags[23], 1);
    CHECK_INT(event_flags[24], 0);
    CHECK_INT(events_played[7], 1);
    CHECK_INT(events_played[8], 0);
}

TEST(load_reads_no_checksum)
{
    save_reset_all();
    saves[0].play_time = 42;
    saves[0].checksum ^= 0xffff;
    save_load();
    CHECK_INT(play_time, 42);
}

TEST(load_takes_the_lives_and_character_by_release)
{
    save_reset_all();
    saves[0].character = CHARACTER_BIG;
    saves[0].lives[5] = 7;
    saves[0].lives[0] = 3;
    character = CHARACTER_SONIC;
    save_load();
#ifdef SA_US
    /* the US release reads the lives of the character playing now, and
     * leaves the character as it is */
    CHECK_INT(lives, 3);
    CHECK_INT(character_set, -1);
#else
    /* the reference reads the save's character, and plays as it */
    CHECK_INT(lives, 7);
    CHECK_INT(character_set, CHARACTER_BIG);
#endif
}

TEST(update_stores_the_time_character_and_stage_alone)
{
    save_reset_all();
    save_slot = 2;
    character = CHARACTER_E102;
    play_some();
    save_update();
    CHECK_INT(saves[2].play_time, 123456);
    CHECK_INT(saves[2].character, CHARACTER_E102);
    CHECK_INT(saves[2].stage, STAGE_ACT(STAGE_CASINO, 1));
    CHECK_INT(saves[2].lives[4], LIVES_START);
    CHECK_INT((Uint8)saves[2].event_flags[0], 0);
    CHECK_INT(saves[2].unk_2e0[0], 0);
    CHECK(save_check_all(saves));
}

TEST(store_and_update_keep_the_toggles_now_and_other_flags)
{
    save_reset_all();
    saves[0].flags = SAVE_NO_MESSAGES | SAVE_WIDE;
    port_toggles[TOGGLE_FAST] = TRUE;
    save_store();
    CHECK_INT(saves[0].flags, SAVE_NO_MESSAGES | SAVE_FAST);
    port_toggles[TOGGLE_FAST] = FALSE;
    port_toggles[TOGGLE_WIDE] = TRUE;
    save_update();
    CHECK_INT(saves[0].flags, SAVE_NO_MESSAGES | SAVE_WIDE);
}

TEST(load_gives_each_toggle_the_player_hasnt_chosen_its_saved_state)
{
    save_reset_all();
    saves[0].flags = SAVE_WIDE;
    port_toggles[TOGGLE_FAST] = TRUE;
    save_load();
    CHECK_INT(port_toggles[TOGGLE_WIDE], TRUE);
    CHECK_INT(port_toggles[TOGGLE_FAST], FALSE);
    /* a chosen toggle stays as the player set it */
    port_chosen[TOGGLE_WIDE] = TRUE;
    port_toggles[TOGGLE_WIDE] = FALSE;
    saves[0].flags = SAVE_WIDE | SAVE_FAST;
    save_load();
    CHECK_INT(port_toggles[TOGGLE_WIDE], FALSE);
    CHECK_INT(port_toggles[TOGGLE_FAST], TRUE);
    /* SAVE_NO_MESSAGES turns no toggle on */
    port_chosen[TOGGLE_WIDE] = FALSE;
    saves[0].flags = SAVE_NO_MESSAGES;
    save_load();
    CHECK_INT(port_toggles[TOGGLE_WIDE], FALSE);
    CHECK_INT(port_toggles[TOGGLE_FAST], FALSE);
}

TEST(the_stage_lists_name_each_characters_records)
{
    /* the table nothing reads still adds up to the save's records */
    int i;
    int total = 0;

    for (i = 0; i < SAVE_CHARACTERS; i++) {
        total += save_stage_lists[i].count;
    }
    CHECK_INT(total, SAVE_STAGES);
    CHECK_INT(save_stage_lists[5].count, SAVE_FISHING_STAGES);
    CHECK_INT(big_stages[2], STAGE_ACT(STAGE_ICECAP, 3));
}
