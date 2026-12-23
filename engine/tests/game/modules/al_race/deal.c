/* modules/al_race/deal.c: the race's items, shuffled out to the lanes */
#include <stdlib.h>

static unsigned seed = 1;

static int test_rand(void)
{
    seed = (seed * 1103515245) + 12345;
    return seed >> 16 & RAND_MAX;
}

#include "check.h"

#define rand test_rand
#include "al_race/deal.c"
#include "system/shuffle.c"
#undef rand

#include "src/object/objects.h"

static struct unit dealer, items[DEAL_ITEMS + 2];
static Bool no_scenery;
static int set_lane;
static struct task *set_task;

struct task *scenery_add(const struct task_desc *desc, void *arg)
{
    if (no_scenery) {
        return NULL;
    }
    CHECK_INT(desc->size, sizeof(struct deal_work));
    unit_init(&dealer);
    desc->init(&dealer.task, arg);
    return &dealer.task;
}

static void set_racer(struct task *task, int lane)
{
    set_task = task;
    set_lane = lane;
}

/* an item standing at its own number */
static struct task *item(int i)
{
    unit_init(&items[i]);
    place(&items[i].body.work.pos, i, 0.0F, 0.0F);
    return &items[i].task;
}

static void add(int count)
{
    int i;

    for (i = 0; i < count; i++) {
        CHECK_INT(deal_add(item(i), set_racer, i), TRUE);
    }
}

TEST(a_deal_opens_empty)
{
    CHECK_INT(deal_state, DEAL_IDLE);
    CHECK_PTR(deal_create(TRUE), &dealer.task);
    CHECK_INT(deal_state, DEAL_OPEN);
    CHECK_INT(deal_count, 0);
    /* and there is but one */
    CHECK_PTR(deal_create(TRUE), NULL);
    deal_destroy(&dealer.task);
    CHECK_INT(deal_state, DEAL_IDLE);
    CHECK_PTR(deal_create(TRUE), &dealer.task);
}

TEST(a_shut_deal_kills_its_items)
{
    deal_create(FALSE);
    CHECK_INT(deal_add(item(0), NULL, 0), FALSE);
    CHECK_LOG("kill;");
    CHECK_INT(deal_count, 0);
    /* a second create leaves it shut */
    deal_create(TRUE);
    CHECK_INT(deal_add(item(0), NULL, 0), FALSE);
    CHECK_LOG("kill;");
}

TEST(an_item_before_the_deal_waits)
{
    no_scenery = TRUE;
    CHECK_PTR(deal_create(TRUE), NULL);
    CHECK_INT(deal_add(item(0), NULL, 0), FALSE);
    CHECK_LOG("%s", "");
}

TEST(a_full_deal_kills_the_rest)
{
    deal_create(TRUE);
    add(DEAL_ITEMS);
    CHECK_INT(deal_add(item(DEAL_ITEMS), NULL, 0), FALSE);
    CHECK_LOG("kill;");
    CHECK_INT(deal_count, DEAL_ITEMS);
}

TEST(it_deals_once_it_holds_an_item)
{
    NJS_POINT3 pos;

    deal_create(TRUE);
    deal_step(&dealer.task);
    CHECK_INT(deal_state, DEAL_OPEN);
    add(2);
    edit_mode = 1;
    deal_step(&dealer.task);
    CHECK_INT(deal_state, DEAL_OPEN);
    CHECK_INT(deal_take(&pos, 0), 0);
    edit_mode = 0;
    deal_step(&dealer.task);
    CHECK_INT(deal_state, DEAL_DEALT);
    CHECK_INT(deal_count, RACE_LANES);
    CHECK_INT(deal_add(item(3), NULL, 0), FALSE);
    CHECK_LOG("kill;");
}

/* every item goes to one lane, each lane gets at most one, and the entries
 * left over get none */
static void deal_out(int count)
{
    NJS_POINT3 pos;
    int lane, taken = 0, lanes = 0;

    deal_create(TRUE);
    add(count);
    deal_step(&dealer.task);
    deal_step(&dealer.task); /* it deals but once */
    for (lane = 0; lane < RACE_LANES; lane++) {
        if (deal_take(&pos, lane)) {
            int i = (int)pos.x;

            CHECK(i < count);
            CHECK_INT(taken >> i & 1, 0);
            taken |= 1 << i;
            lanes++;
            CHECK_INT(set_lane, lane);
            CHECK_PTR(set_task, &items[i].task);
        }
    }
    CHECK_INT(lanes, count < RACE_LANES ? count : RACE_LANES);
    deal_destroy(&dealer.task);
}

TEST(each_item_goes_to_a_lane_of_its_own)
{
    int count, times;

    for (times = 0; times < 200; times++) {
        for (count = 1; count <= DEAL_ITEMS; count++) {
            deal_out(count);
        }
    }
}

TEST(each_item_reaches_every_lane)
{
    static int reached[RACE_LANES][RACE_LANES];
    NJS_POINT3 pos;
    int times, lane, i;

    for (times = 0; times < 8000; times++) {
        deal_create(TRUE);
        add(RACE_LANES);
        deal_step(&dealer.task);
        for (lane = 0; lane < RACE_LANES; lane++) {
            CHECK_INT(deal_take(&pos, lane), 1);
            reached[(int)pos.x][lane]++;
        }
        deal_destroy(&dealer.task);
    }
    for (i = 0; i < RACE_LANES; i++) {
        for (lane = 0; lane < RACE_LANES; lane++) {
            CHECK_NEAR(reached[i][lane], 8000.0F / RACE_LANES,
                       8000.0F / RACE_LANES / 5.0F);
        }
    }
}

TEST(a_lane_that_isnt_one_takes_nothing)
{
    NJS_POINT3 pos = {9.0F, 9.0F, 9.0F};

    deal_create(TRUE);
    add(RACE_LANES);
    deal_step(&dealer.task);
    CHECK_INT(deal_take(&pos, -1), 0);
    CHECK_INT(deal_take(&pos, RACE_LANES), 0);
    CHECK_INT(deal_take(NULL, 0), 0);
    CHECK_FLOAT(pos.x, 9.0F);
    /* an item with no set is still taken, and again */
    deal_items[2].set = NULL;
    CHECK_INT(deal_take(&pos, 2), 1);
    CHECK_INT(deal_take(&pos, 2), 1);
    CHECK_PTR(set_task, NULL);
}
