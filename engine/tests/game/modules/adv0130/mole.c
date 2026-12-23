/* modules/adv0130/mole.c: the Hedgehog Hammer inside the Egg Carrier: the
 * round and the board as Emerald Coast's, then the clears a win counts and
 * the items it gives Amy */
#include "check.h"

#include "adv0130/mole.c"

#define OWN_TASK_KILL
#define OWN_SOUND_AT
#include "modules/stg00/mole_cases.h"

static Uint8 flags[FLAG_COUNT];
static struct player hero_state;

Bool event_flag_check(int flag)
{
    return flags[flag];
}

void event_flag_set(int flag)
{
    flags[flag] = 1;
}

void pad_enable_player(Uint8 player)
{
    say("pad on %d;", player);
}

void pad_disable_player(Uint8 player)
{
    say("pad off %d;", player);
}

struct player *player_get(Uint8 player)
{
    CHECK_INT(player, 0);
    return &hero_state;
}

void message_cut(void)
{
    say("cut;");
}

void event_load(int number)
{
    say("event %d;", number);
}

void event_start(void)
{
    say("start;");
}

Uint16 stage_get_stage_act(void)
{
    return 0x2001;
}

/* a round just over, in the Egg Carrier afloat or sunk */
static void begin_end(int score, Bool sunk)
{
    begin();
    memset(flags, 0, sizeof flags);
    memset(&hero_state, 0, sizeof hero_state);
    memset(stage_clears, 0, CHARACTER_COUNT * sizeof stage_clears[0]);
    flags[FLAG_AMY_EC_SINK] = (Uint8)sunk;
    body->mode = MOLE_PLAY;
    game->time_left = -101;
    game->score = score;
}

/* the messages from here to the wait, each held MOLE_MESSAGE_STEPS */
static void run_end(void)
{
    int steps, last = MESSAGE_NONE, held = 0;

    fight_log[0] = 0;
    for (steps = 0; body->mode == MOLE_END; steps++) {
        CHECK(steps < 2000);
        mole_end(mole, body);
        if (game->message != last || body->mode != MOLE_END) {
            CHECK(last == MESSAGE_NONE || held == MOLE_MESSAGE_STEPS + 1);
            held = 0;
            if (game->message != MESSAGE_NONE) {
                say("message %d;", game->message);
            }
        }
        last = game->message;
        held++;
    }
    CHECK_INT(body->mode, MOLE_WAIT);
}

TEST(a_loss_shows_game_over_and_saves_its_score)
{
    begin_end(1999, FALSE);
    mole_play(mole, body);
    CHECK_LOG("");
    run_end();
    CHECK_LOG("message 0;pad on 0;");
    CHECK_INT(saves[save_slot].mole_scores.score[0], 1999);
    CHECK_INT(stage_clears[CHARACTER_AMY][0x20], 0);
    CHECK_INT(flags[FLAG_AMY_HAMMER_WON], 0);
    CHECK_INT(mole_best, 2000);
}

TEST(a_win_counts_a_clear_and_gives_the_feather)
{
    begin_end(2000, FALSE);
    mole_play(mole, body);
    CHECK_LOG("pad off 0;");
    run_end();
    CHECK_LOG("message 1;message 2;pad on 0;cut;event 365;start;");
    CHECK_INT(stage_clears[CHARACTER_AMY][0x20], 1);
    CHECK_INT(stage_clears[CHARACTER_AMY][STAGE_PRACTICE], 1);
    CHECK_INT(flags[FLAG_AMY_HAMMER_WON], 1);
    CHECK_INT(flags[FLAG_AMY_WARRIOR_FEATHER], 1);
    CHECK_INT(flags[FLAG_AMY_LONG_HAMMER], 0);
    CHECK_INT(hero_state.upgrades, PLAYER_AMY_WARRIOR_FEATHER);
}

TEST(a_win_with_the_feather_gives_no_other_afloat)
{
    begin_end(5000, FALSE);
    flags[FLAG_AMY_WARRIOR_FEATHER] = 1;
    mole_play(mole, body);
    CHECK_LOG("");
    run_end();
    CHECK_LOG("message 1;pad on 0;message 3;");
    CHECK_INT(hero_state.upgrades, 0);
    CHECK_INT(mole_best, 5000);
    CHECK_INT(flags[FLAG_AMY_LONG_HAMMER], 0);
}

TEST(sunk_it_gives_the_long_hammer_from_three_thousand)
{
    begin_end(2999, TRUE);
    mole_play(mole, body);
    CHECK_LOG("");
    run_end();
    CHECK_LOG("message 1;pad on 0;message 3;");
    CHECK_INT(flags[FLAG_AMY_LONG_HAMMER], 0);

    begin_end(3000, TRUE);
    mole_play(mole, body);
    CHECK_LOG("pad off 0;");
    run_end();
    CHECK_LOG("message 1;message 2;pad on 0;cut;event 364;start;message 3;");
    CHECK_INT(flags[FLAG_AMY_LONG_HAMMER], 1);
    CHECK_INT(hero_state.upgrades, PLAYER_AMY_LONG_HAMMER);

    begin_end(3000, TRUE);
    flags[FLAG_AMY_LONG_HAMMER] = 1;
    mole_play(mole, body);
    CHECK_LOG("");
    run_end();
    CHECK_LOG("message 1;pad on 0;message 3;");
}

TEST(clears_count_no_further_than_127)
{
    begin_end(2000, FALSE);
    stage_clears[CHARACTER_AMY][0x20] = 127;
    stage_clears[CHARACTER_AMY][STAGE_PRACTICE] = 126;
    mole_play(mole, body);
    mole_end(mole, body);
    CHECK_INT(stage_clears[CHARACTER_AMY][0x20], 127);
    CHECK_INT(stage_clears[CHARACTER_AMY][STAGE_PRACTICE], 127);
}

TEST(a_machine_that_goes_gives_the_pad_back)
{
    begin();
    mole->destructor(mole);
    CHECK_LOG("pad on 0;");
}
