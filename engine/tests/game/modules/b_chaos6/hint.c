/* modules/b_chaos6/hint.c: when Tikal's four hints show */
#include "check.h"

#include "b_chaos6/hint.c"

#include "modules/b_chaos0/children.h"

static struct chaos chaos;
static int retries, character, step_count, shown[4], shown_at[4];

int stage_get_retries(void)
{
    return retries;
}

int get_character(void)
{
    return character;
}

struct task *tikal_hint_create(struct script_page *pages, Sint32 voice)
{
    int hint;

    switch (voice) {
    case 186:
        CHECK_PTR(pages, chaos6_freeze_pages);
        hint = HINT_FREEZE;
        break;
    case 845:
        CHECK_PTR(pages, chaos6_satellites_pages);
        hint = HINT_SATELLITES;
        break;
    case 848:
        CHECK_PTR(pages, chaos6_lure_pages);
        hint = HINT_LURE;
        break;
    default:
        CHECK_INT(voice, 850);
        CHECK_PTR(pages, chaos6_near_pages);
        hint = HINT_NEAR;
        break;
    }
    shown[hint]++;
    shown_at[hint] = step_count;
    return NULL;
}

/* run it for 8000 steps, and check the step each hint shows on, or 0 */
static void run(int who, int lost, Float health, int freeze, int satellites,
                int lure, int near)
{
    int i;
    int expected[4];

    expected[0] = freeze;
    expected[1] = satellites;
    expected[2] = lure;
    expected[3] = near;
    children_begin();
    memset(chaos6_hint_shown, 0, sizeof chaos6_hint_shown);
    memset(shown, 0, sizeof shown);
    memset(shown_at, 0, sizeof shown_at);
    character = who;
    retries = lost;
    chaos.health = health;
    chaos_record = &chaos;
    task_create(TASK_WORK, 1, chaos6_hint_step);
    for (step_count = 1; step_count <= 8000; step_count++) {
        STEP_CHILD(0);
    }
    for (i = 0; i < 4; i++) {
        CHECK_INT(shown_at[i], expected[i]);
        CHECK_INT(shown[i], expected[i] != 0);
    }
}

TEST(fighters_hear_what_freezes_him)
{
    run(CHARACTER_SONIC, 0, 6.0F, 5401, 7201, 0, 0);
    run(CHARACTER_KNUCKLES, 0, 6.0F, 5401, 7201, 0, 0);
    run(CHARACTER_SONIC, 0, 5.9F, 0, 7201, 0, 0);
    run(CHARACTER_SONIC, 0, 3.0F, 0, 7201, 0, 0);
    run(CHARACTER_SONIC, 0, 2.9F, 0, 0, 0, 0);
    run(CHARACTER_SONIC, 1, 1.0F, 1, 0, 0, 0);
    run(CHARACTER_KNUCKLES, 2, 3.0F, 1, 7201, 0, 0);
}

TEST(big_hears_where_to_cast)
{
    run(CHARACTER_BIG, 0, 0.0F, 0, 0, 1, 7201);
    run(CHARACTER_BIG, 1, 0.0F, 0, 0, 0, 1);
    run(CHARACTER_TAILS, 1, 6.0F, 0, 0, 0, 0);
}

TEST(it_tells_while_a_hint_holds_the_next_back)
{
    int i;

    run(CHARACTER_SONIC, 0, 2.0F, 0, 0, 0, 0);
    character = CHARACTER_BIG;
    retries = 1;
    STEP_CHILD(0);
    CHECK_INT(shown[HINT_NEAR], 1);
    CHECK_INT(chaos6_hint_waiting, FALSE);
    for (i = 0; i < 600; i++) {
        STEP_CHILD(0);
        CHECK_INT(chaos6_hint_waiting, TRUE);
    }
    STEP_CHILD(0);
    CHECK_INT(chaos6_hint_waiting, FALSE);
}
