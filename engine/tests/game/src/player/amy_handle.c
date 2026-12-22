/* src/player/amy_handle.c: the handle Amy is called to */
#include "check.h"

#include "player/amy_handle.c"

static struct task_work work;
static int character, action, calls;
static Bool answers;
static NJS_POINT3 at = {10.0F, 20.0F, 30.0F};

int get_character(void)
{
    return character;
}

int amy_get_action(int player)
{
    CHECK_INT(player, 0);
    return action;
}

Bool amy_call_to_handle(void)
{
    calls++;
    return answers;
}

static void stick(int x, int y)
{
    pad_records[0].x1 = x;
    pad_records[0].y1 = y;
}

static void setup(void)
{
    player_work[0] = &work;
    character = CHARACTER_AMY;
    action = -1;
    answers = TRUE;
    stick(0, 0);
}

TEST(the_stick_points_up_as_0_and_right_as_a_quarter_turn)
{
    static const struct {
        int x, y, ang;
    } ways[] = {{0, -127, 0},      {127, 0, 0x4000},  {0, 127, 0x8000},
                {-127, 0, 0xc000}, {90, -90, 0x2000}, {90, 90, 0x6000},
                {-90, 90, 0xa000}, {-90, -90, 0xe000}};
    unsigned i;
    Angle ang;

    for (i = 0; i < sizeof ways / sizeof ways[0]; i++) {
        stick(ways[i].x, ways[i].y);
        ang = 0x1234;
        CHECK_INT(amy_read_stick(&ang), TRUE);
        CHECK_NEAR((Sint16)(ang - ways[i].ang), 0, 1);
    }
}

TEST(a_stick_counts_from_59_out)
{
    Angle ang = 0x1234;

    /* 58 * 256 is 14848, and 59 * 256 is 15104 */
    stick(58, 0);
    CHECK_INT(amy_read_stick(&ang), FALSE);
    stick(0, 58);
    CHECK_INT(amy_read_stick(&ang), FALSE);
    stick(0, 0);
    CHECK_INT(amy_read_stick(&ang), FALSE);
    CHECK_INT(ang, 0x1234);
    stick(59, 0);
    CHECK_INT(amy_read_stick(&ang), TRUE);
    stick(0, -59);
    CHECK_INT(amy_read_stick(&ang), TRUE);
    /* both axes count together */
    stick(42, 42);
    CHECK_INT(amy_read_stick(&ang), TRUE);
    stick(41, 41);
    CHECK_INT(amy_read_stick(&ang), FALSE);
}

TEST(an_offered_handle_keeps_its_place_and_angle)
{
    struct amy_handle *handle;

    setup();
    handle = amy_offer_handle(&at, 0x3000);
    CHECK_PTR(handle, amy_get_handle());
    CHECK_FLOAT(handle->pos.x, 10.0F);
    CHECK_FLOAT(handle->pos.y, 20.0F);
    CHECK_FLOAT(handle->pos.z, 30.0F);
    CHECK_INT(handle->ang, 0x3000);
    CHECK_INT(handle->held, FALSE);
    CHECK_INT(handle->pushed, FALSE);
    CHECK_INT(calls, 1);
    /* with no place it stays where it was */
    handle = amy_offer_handle(NULL, 0x5000);
    CHECK_FLOAT(handle->pos.x, 10.0F);
    CHECK_INT(handle->ang, 0x5000);
}

TEST(only_amy_in_play_is_called)
{
    setup();
    amy_offer_handle(&at, 0x3000);
    character = CHARACTER_AMY + 1;
    CHECK_PTR(amy_offer_handle(NULL, 0x7000), NULL);
    character = CHARACTER_AMY;
    player_work[0] = NULL;
    CHECK_PTR(amy_offer_handle(NULL, 0x7000), NULL);
    CHECK_INT(calls, 1);
    CHECK_INT(amy_get_handle()->ang, 0x3000);
}

TEST(a_held_handle_follows_a_push_and_keeps_the_last_way)
{
    struct amy_handle *handle;

    setup();
    action = AMY_HOLDING_HANDLE;
    stick(127, 0);
    handle = amy_offer_handle(&at, 0);
    CHECK_INT(handle->held, TRUE);
    CHECK_INT(handle->pushed, TRUE);
    CHECK_NEAR(handle->stick_ang, 0x4000, 1);
    stick(0, 0);
    handle = amy_offer_handle(&at, 0);
    CHECK_INT(handle->held, TRUE);
    CHECK_INT(handle->pushed, FALSE);
    CHECK_NEAR(handle->stick_ang, 0x4000, 1);
}

TEST(a_push_without_the_handle_does_nothing)
{
    setup();
    stick(127, 0);
    CHECK_INT(amy_offer_handle(&at, 0)->pushed, FALSE);
    CHECK_INT(amy_get_handle()->stick_ang, 0);
}

TEST(a_call_unanswered_lets_go_of_the_handle)
{
    setup();
    action = AMY_HOLDING_HANDLE;
    stick(127, 0);
    answers = FALSE;
    CHECK_PTR(amy_offer_handle(&at, 0x3000), NULL);
    CHECK_INT(amy_get_handle()->held, FALSE);
    CHECK_INT(amy_get_handle()->pushed, FALSE);
    CHECK_INT(amy_get_handle()->ang, 0x3000);
}
