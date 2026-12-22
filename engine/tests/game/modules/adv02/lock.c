/* modules/adv02/lock.c: the locks of the Mystic Ruins' stones and statues */
#include "check.h"

#include "adv02/lock.c"

#include "src/object/objects.h"

struct key_slot key_slots[KEY_KINDS];
Uint8 event_flags[FLAG_COUNT];
static NJS_OBJECT worlds[4];
static int worlds_made;
static Bool in_control;
static Bool near;

Bool placement_try_leave_by(struct task *task, Float range)
{
    CHECK_FLOAT(range, 500.0F * 500.0F);
    return leaves;
}

Bool event_in_control(void)
{
    return in_control;
}

int player_in_range(const NJS_POINT3 *pos, Float range)
{
    CHECK_PTR(pos, &WORK->pos);
    CHECK_FLOAT(range, 50.0F);
    return near;
}

NJS_OBJECT *world_object_alloc(void)
{
    return &worlds[worlds_made++];
}

void world_object_free(NJS_OBJECT *object)
{
    say("free %d;", (int)(object - worlds));
}

void world_add(Sint32 flags, struct task *task, NJS_OBJECT *object)
{
    CHECK_INT(flags, LOCK_FLAGS);
    say("add %d;", (int)(object - worlds));
}

void world_remove(struct task *task, NJS_OBJECT *object)
{
    say("remove %d;", (int)(object - worlds));
}

int debug_print(Int loc, const char *format, ...)
{
    say("%s;", format);
    return 0;
}

Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    return 1;
}

void handy_key_step(struct task *task)
{
}

/* a kind's lock past its first step, for a character */
static void begin(int who, Float kind)
{
    world_begin();
    character = who;
    WORK->scl.x = kind;
    WORK->ang.y = 0x3000;
    lock_step(SELF);
}

static void step(int steps)
{
    while (steps--) {
        lock_step(SELF);
    }
}

/* a live key by the lock, put in it */
static struct task_work *put_key(int kind, Float x, Float y, Float z)
{
    struct task_work *key = PLAYER(1);

    place(&key->pos, WORK->pos.x + x, WORK->pos.y + y, WORK->pos.z + z);
    key->ang.y = 0;
    key_slots[kind].key = &players[1].task;
    key_slots[kind].in_lock = TRUE;
    return key;
}

/* the steps the lock stays in a state */
static int steps_in(int state)
{
    int steps;

    for (steps = 0; WORK->submode == state; steps++) {
        CHECK(steps < 5000);
        step(1);
    }
    return steps;
}

TEST(each_character_has_locks_of_its_own)
{
    /* the kinds of each, a bit for each */
    static const int kinds[CHARACTER_COUNT] = {3, 0, 3, 12, 0, 0, 2, 1};
    int who, kind, other;

    world_begin();
    for (who = 0; who < CHARACTER_COUNT; who++) {
        character = who;
        for (kind = 0; kind < KEY_KINDS; kind++) {
            memset(event_flags, 0, sizeof event_flags);
            CHECK_INT(lock_flag(kind), FALSE);
            lock_set_flag(kind, TRUE);
            for (other = 0; other < KEY_KINDS; other++) {
                CHECK_INT(lock_flag(other),
                          other == kind && (kinds[who] >> kind & 1));
            }
            lock_set_flag(kind, FALSE);
            CHECK_INT(lock_flag(kind), FALSE);
        }
    }
}

TEST(a_scale_past_the_kinds_is_the_last)
{
    begin(CHARACTER_SONIC, 1.0F);
    CHECK_INT(KIND(WORK), KEY_WINDY_STONE);
    CHECK_PTR(lock_slots[KEY_WINDY_STONE].lock, SELF);
    lock_slots[KEY_WINDY_STONE].lock = NULL;
    WORK->mode = LOCK_INIT;
    WORK->scl.x = 9.0F;
    step(1);
    CHECK_INT(KIND(WORK), KEY_SILVER_STATUE);
}

/* the clamp below 0 never holds (a known @bug) */
TEST(a_scale_below_none_is_the_last_too)
{
    begin(CHARACTER_SONIC, -1.0F);
    CHECK_INT(KIND(WORK), KEY_SILVER_STATUE);
}

TEST(an_empty_lock_stands_in_the_world)
{
    place((NJS_POINT3 *)ice_stone_lock_object.pos, 1.0F, 2.0F, 3.0F);
    begin(CHARACTER_SONIC, 0.0F);
    CHECK_LOG("add 0;");
    CHECK_INT(WORK->submode, LOCK_EMPTY);
    CHECK_INT(made, 1);
    CHECK_FLOAT(worlds[0].pos[0], 11.0F);
    CHECK_FLOAT(worlds[0].pos[1], 22.0F);
    CHECK_FLOAT(worlds[0].pos[2], 33.0F);
    CHECK_INT(worlds[0].ang[1], 0x3000);
    step(100);
    CHECK_INT(WORK->submode, LOCK_EMPTY);
    CHECK_INT(draws, 100);
    CHECK_PTR(drawn[0].what, &ice_stone_lock_object);
}

TEST(a_second_lock_of_a_kind_takes_no_place)
{
    lock_slots[KEY_ICE_STONE].lock = &players[1].task;
    begin(CHARACTER_SONIC, 0.0F);
    CHECK_LOG("%s", "");
    step(3);
    CHECK_INT(draws, 0);
    /* and leaves the first's as it ends */
    lock_destroy(SELF);
    CHECK_LOG("%s", "");
    CHECK_PTR(lock_slots[KEY_ICE_STONE].lock, &players[1].task);
}

TEST(the_world_tests_it_only_near_a_player)
{
    begin(CHARACTER_SONIC, 0.0F);
    WORK->flags = 0x40;
    near = TRUE;
    step(1);
    CHECK_INT(WORK->flags, 0x40 | WORLD_TESTED);
    near = FALSE;
    step(1);
    CHECK_INT(WORK->flags, 0x40);
}

TEST(a_locks_key_comes_back_with_it)
{
    struct task_work *key;

    world_begin();
    character = CHARACTER_BIG;
    lock_set_flag(KEY_ICE_STONE, TRUE);
    begin(CHARACTER_BIG, 0.0F);
    CHECK_INT(WORK->submode, LOCK_HOLDS);
    CHECK_INT(made, 2);
    key = &MADE(0)->body.work;
    CHECK_PTR(MADE(0)->task.step, handy_key_step);
    CHECK_VEC(key->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_FLOAT(key->scl.x, KEY_ICE_STONE);
    CHECK(key->scl.y >= IN_LOCK_SCL_Y);
    /* a live one is enough */
    lock_slots[KEY_ICE_STONE].lock = NULL;
    key_slots[KEY_ICE_STONE].key = &MADE(0)->task;
    WORK->mode = LOCK_INIT;
    step(1);
    CHECK_INT(made, 2);
    /* it is held to the lock */
    place(&key->pos, 0.0F, 0.0F, 0.0F);
    step(1);
    CHECK_VEC(key->pos, 10.0F, 20.0F, 30.0F, 0.0F);
    CHECK_INT(key->ang.y, 0x3000);
}

TEST(a_key_rises_crosses_and_sinks_in)
{
    struct task_work *key;

    begin(CHARACTER_SONIC, 1.0F);
    world_log[0] = 0;
    key = put_key(KEY_WINDY_STONE, 6.0F, 3.0F, 8.0F);
    step(1);
    CHECK_INT(WORK->submode, LOCK_RISE);
    /* seven up at 0.14 a step */
    CHECK_NEAR(steps_in(LOCK_RISE), 50, 1);
    CHECK_FLOAT(key->pos.y, 20.0F + HOLD_HEIGHT);
    CHECK_INT(key->ang.y, 0);
    CHECK_INT(steps_in(LOCK_WAIT), WAIT_STEPS);
    CHECK_INT(key->ang.y, WAIT_STEPS * TURN_SPEED);
    /* ten across at 0.12 */
    CHECK_NEAR(steps_in(LOCK_CROSS), 84, 1);
    CHECK_FLOAT(key->pos.x, 10.0F);
    CHECK_FLOAT(key->pos.z, 30.0F);
    CHECK_INT(steps_in(LOCK_WAIT_AGAIN), WAIT_STEPS);
    CHECK_INT(lock_flag(KEY_WINDY_STONE), FALSE);
    CHECK_LOG("%s", "");
    CHECK_NEAR(steps_in(LOCK_SINK), 100, 1);
    CHECK_FLOAT(key->pos.y, 20.0F);
    CHECK_INT(WORK->submode, LOCK_HOLDS);
    CHECK_INT(lock_flag(KEY_WINDY_STONE), TRUE);
    CHECK_LOG("sound %d;", SE_LOCKED);
    CHECK_INT((Uint16)key->ang.y, 0xc000); /* not yet round */
    step(1);
    CHECK_INT((Uint16)key->ang.y, 0x3000);
}

TEST(a_key_from_above_comes_down_to_the_same_height)
{
    struct task_work *key;

    begin(CHARACTER_SONIC, 1.0F);
    key = put_key(KEY_WINDY_STONE, 0.0F, 24.0F, 0.0F);
    step(1);
    CHECK_NEAR(steps_in(LOCK_RISE), 100, 1);
    CHECK_FLOAT(key->pos.y, 20.0F + HOLD_HEIGHT);
    steps_in(LOCK_WAIT);
    CHECK_INT(steps_in(LOCK_CROSS), 1);
}

/* it goes in however it is turned: it has seventy steps to come round, less
 * than a turn takes at 0x200 a step, so one that starts short of the lock's
 * angle is in before it faces it, and the hold snaps it there */
TEST(a_key_is_square_to_the_lock_once_held)
{
    struct task_work *key;
    int ang;

    begin(CHARACTER_SONIC, 1.0F);
    for (ang = 0; ang < 0x10000; ang += 0x777) {
        key = put_key(KEY_WINDY_STONE, 0.0F, 10.0F, 0.0F);
        key->ang.y = ang;
        WORK->submode = LOCK_SINK;
        steps_in(LOCK_SINK);
        step(1);
        CHECK_INT((Uint16)key->ang.y, 0x3000);
    }
}

TEST(a_key_not_put_in_is_let_be)
{
    begin(CHARACTER_SONIC, 1.0F);
    put_key(KEY_WINDY_STONE, 0.0F, 0.0F, 0.0F);
    key_slots[KEY_WINDY_STONE].in_lock = FALSE;
    step(5);
    CHECK_INT(WORK->submode, LOCK_EMPTY);
    put_key(KEY_ICE_STONE, 0.0F, 0.0F, 0.0F); /* another's */
    step(5);
    CHECK_INT(WORK->submode, LOCK_EMPTY);
}

TEST(an_event_holds_it_still)
{
    begin(CHARACTER_SONIC, 1.0F);
    put_key(KEY_WINDY_STONE, 0.0F, 0.0F, 0.0F);
    in_control = TRUE;
    step(5);
    CHECK_INT(WORK->submode, LOCK_EMPTY);
    CHECK_INT(draws, 0);
}

TEST(its_end_frees_its_place)
{
    begin(CHARACTER_SONIC, 1.0F);
    world_log[0] = 0;
    lock_destroy(SELF);
    CHECK_LOG("remove 0;free 0;");
    CHECK_PTR(lock_slots[KEY_WINDY_STONE].lock, NULL);
    CHECK_INT(lock_count, 0);
}

TEST(one_left_behind_does_nothing)
{
    world_begin();
    leaves = TRUE;
    step(1);
    CHECK_INT(WORK->mode, LOCK_INIT);
}

TEST(the_editor_frees_its_place_and_reads_its_kind_again)
{
    begin(CHARACTER_SONIC, 0.0F);
    world_log[0] = 0;
    editing = TRUE;
    WORK->scl.x = 2.0F;
    step(1);
    CHECK_LOG("remove 0;free 0;-> ROTATE Y;-> KIND(0-%%d);");
    CHECK_INT(KIND(WORK), KEY_GOLD_STATUE);
    CHECK_PTR(lock_slots[KEY_GOLD_STATUE].lock, NULL);
    CHECK_INT(draws, 1);
    CHECK_PTR(drawn[0].what, &gold_statue_lock_object);
    lock_slots[KEY_GOLD_STATUE].lock = &players[1].task;
    step(1);
    CHECK_LOG("-> ROTATE Y;-> KIND(0-%%d);DUPLICATED BY ANOTHER!;");
    CHECK_INT(draws, 1);
}
