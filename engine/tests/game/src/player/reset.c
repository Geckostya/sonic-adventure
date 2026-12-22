/* src/player/reset.c: a player put back at its start, or held still */
#include "check.h"

#include "player/reset.c"

static struct task_work works[2], *placed;
static struct task_motion motions[2], *cleared;
static struct player records[2], *cleared_record;
static int places, held, clears;

void stage_place_player(struct task_work *work)
{
    placed = work;
    places++;
}

void pad_disable_player(Uint8 player)
{
    held = player;
}

struct player *player_get(Uint8 player)
{
    return &records[player];
}

void player_clear_speed(struct task_motion *motion, struct player *record)
{
    cleared = motion;
    cleared_record = record;
    clears++;
}

TEST(each_player_is_placed_by_its_own_work)
{
    player_work[0] = &works[0];
    player_work[1] = &works[1];
    player_place_start(1);
    CHECK_PTR(placed, &works[1]);
    player_place_start(0);
    CHECK_PTR(placed, &works[0]);
    CHECK_INT(places, 2);
}

TEST(a_player_with_no_task_is_not_placed)
{
    player_work[0] = &works[0];
    player_work[1] = NULL;
    player_place_start(1);
    CHECK_INT(places, 0);
}

TEST(a_held_player_loses_its_pad_and_its_speed)
{
    int i;

    for (i = 0; i < 2; i++) {
        player_motion[i] = &motions[i];
        held = -1;
        player_hold(i);
        CHECK_INT(held, i);
        CHECK_PTR(cleared, &motions[i]);
        CHECK_PTR(cleared_record, &records[i]);
    }
    CHECK_INT(clears, 2);
}
