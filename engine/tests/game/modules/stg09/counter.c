/* modules/stg09/counter.c: a four-digit counter whose digits roll and lock */
#include "check.h"

#include "stg09/counter.c"

#include "src/object/objects.h"

static Bool far;
static int heap_rings;
static NJS_MATERIAL materials[10];
static NJS_MODEL board;

Bool placement_try_leave_by(struct task *task, Float range)
{
    return leaves;
}

int player_in_range(const NJS_POINT3 *pos, Float range)
{
    CHECK_FLOAT(range, 300.0F);
    return !far;
}

int gold_heap_get_rings(void)
{
    return heap_rings;
}

static void begin(int index)
{
    world_begin();
    board.mats = materials;
    counter_object.model = &board;
    WORK->scl.x = index;
    counter_step(SELF);
}

static void step(int steps)
{
    while (steps--) {
        SELF->step(SELF);
    }
}

/* the number the board shows, read off its textures */
static int shown(void)
{
    return ((64 - materials[THOUSANDS_MATERIAL].attr_texId) * 1000) +
           ((64 - materials[HUNDREDS_MATERIAL].attr_texId) * 100) +
           ((64 - materials[TENS_MATERIAL].attr_texId) * 10) + 64 -
           materials[ONES_MATERIAL].attr_texId;
}

/* steps until the next digit locks */
static int lock(void)
{
    int locked = LOCKED(WORK), steps = 0;

    while (LOCKED(WORK) == locked) {
        CHECK(steps++ < 1000);
        step(1);
    }
    return steps;
}

TEST(it_shows_the_heap_from_the_first)
{
    heap_rings = 345;
    begin(2);
    step(1);
    CHECK_INT(shown(), 345);
    CHECK_INT(counter_get(2), 345);
    heap_rings = 9;
    step(100);
    CHECK_INT(shown(), 345); /* and only then */
}

TEST(a_new_number_rolls_and_locks_from_the_ones)
{
    begin(1);
    step(1);
    CHECK_INT(counter_set(1, 4821), TRUE);
    CHECK_INT(lock(), 101);
    step(1);
    CHECK_INT(shown() % 10, 1);
    CHECK_LOG("%s", "");
    lock();
    CHECK_LOG("sound %d;", SE_LOCK);
    step(1);
    CHECK_INT(shown() % 100, 21);
    CHECK_NEAR(lock(), 62, 1);
    step(1);
    CHECK_INT(shown() % 1000, 821);
    lock();
    step(1);
    CHECK_INT(shown(), 4821);
    CHECK_INT(LOCKED(WORK), 4);
    step(500);
    CHECK_INT(shown(), 4821);
}

TEST(it_holds_four_digits_at_most)
{
    begin(1);
    counter_set(1, 9998);
    CHECK_INT(counter_get(1), 9998);
    counter_set(1, 123456);
    CHECK_INT(counter_get(1), 9999);
}

TEST(only_a_counter_that_stands_can_be_set)
{
    begin(4);
    CHECK_INT(counter_set(3, 1), FALSE);
    CHECK_INT(counter_get(3), -1);
    CHECK_INT(counter_set(-1, 1), FALSE);
    CHECK_INT(counter_set(COUNTERS, 1), FALSE);
    CHECK_INT(counter_get(-1), -1);
    CHECK_INT(counter_get(COUNTERS), -1);
    CHECK_INT(counter_set(4, 1), TRUE);
    SELF->destructor(SELF);
    CHECK_INT(counter_set(4, 1), FALSE);
}

TEST(the_first_to_take_an_index_keeps_it)
{
    struct task *second;

    begin(1);
    step(1);
    counter_set(1, 10);
    second = task_create(TASK_WORK, 0, counter_step);
    second->work->scl.x = 1.0F;
    counter_step(second);
    CHECK_INT(counter_get(1), 10);
    second->destructor(second);
    CHECK_INT(counter_get(1), 10);
    SELF->destructor(SELF);
    CHECK_INT(counter_get(1), -1);
}

TEST(a_touch_rolls_the_first_counter_alone)
{
    begin(0);
    step(1);
    CHECK_INT(LOCKED(WORK), 4);
    WORK->collision->flags |= COLLISION_HIT;
    step(1);
    CHECK_INT(LOCKED(WORK), 0);
    WORK->collision->flags = 0;
    begin(1);
    step(1);
    WORK->collision->flags |= COLLISION_HIT;
    step(1);
    CHECK_INT(LOCKED(WORK), 4);
}

/* past a thousand the lamp flashes, 25 steps to a flash */
TEST(a_large_number_flashes_the_lamp)
{
    int steps, dark = 0;

    heap_rings = 1001;
    begin(1);
    for (steps = 0; steps < 26 * 4; steps++) {
        step(1);
        dark += materials[LAMP_MATERIAL].attr_texId == LAMP_FLASH_TEXTURE;
    }
    CHECK_INT(dark, 4 * 8);
    heap_rings = 1000;
    begin(1);
    dark = 0;
    FLASH(WORK) = 0;
    for (steps = 0; steps < 200; steps++) {
        step(1);
        dark += materials[LAMP_MATERIAL].attr_texId == LAMP_FLASH_TEXTURE;
    }
    CHECK_INT(dark, 0);
}

TEST(far_off_it_stands_still)
{
    begin(1);
    far = TRUE;
    step(10);
    CHECK_INT(WORK->timer, 0);
    CHECK_INT(draws, 0);
    CHECK_INT(registers, 0);
}

TEST(its_timer_stops_at_its_most)
{
    begin(1);
    step(1);
    WORK->timer = (Sint16)65535;
    step(1);
    CHECK_INT((Uint16)WORK->timer, 65535);
}
