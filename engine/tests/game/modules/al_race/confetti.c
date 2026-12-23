/* modules/al_race/confetti.c: the crackers' confetti */
#include "check.h"

#include "al_race/confetti.c"

#include "src/smoke/smoke.h"

#define PAPER ((struct confetti *)confetti_task->extra)

static const NJS_POINT3 high = {1.0F, 100.0F, 2.0F};
static const NJS_VECTOR up = {0.1F, 1.0F, -0.1F};

static void begin(void)
{
    smoke_boot();
    confetti_task_create();
    CHECK(confetti_task != NULL);
}

static void add(int count)
{
    while (count-- > 0) {
        confetti_add((NJS_POINT3 *)&high, (NJS_VECTOR *)&up);
    }
}

/* each slot is free or in flight, and never both or twice */
static void check_slots(void)
{
    static Uint8 seen[CONFETTI_COUNT];
    int i;

    memset(seen, 0, sizeof seen);
    for (i = 0; i < PAPER->count; i++) {
        seen[PAPER->flying[i]]++;
    }
    for (; i < CONFETTI_COUNT; i++) {
        seen[PAPER->free[i]]++;
    }
    for (i = 0; i < CONFETTI_COUNT; i++) {
        CHECK_INT(seen[i], 1);
    }
}

TEST(with_no_task_nothing_flies)
{
    add(1);
    confetti_remove(0);
    CHECK_PTR(confetti_task, NULL);
}

TEST(one_task_serves_all)
{
    struct task *task;

    begin();
    task = confetti_task;
    confetti_task_create();
    CHECK_PTR(confetti_task, task);
    CHECK_INT(stub_calls("streamers_init"), 1);
    CHECK_INT(PAPER->count, 0);
    check_slots();
    task_destroy(task);
    CHECK_PTR(confetti_task, NULL);
}

TEST(pieces_past_the_room_are_dropped)
{
    begin();
    add(CONFETTI_COUNT + 10);
    CHECK_INT(PAPER->count, CONFETTI_COUNT);
    check_slots();
}

TEST(a_removed_slot_is_used_next)
{
    int slot;

    begin();
    add(5);
    slot = PAPER->flying[1];
    confetti_remove(1);
    CHECK_INT(PAPER->count, 4);
    CHECK_INT(PAPER->flying[1], 4);
    check_slots();
    add(1);
    CHECK_INT(PAPER->flying[4], slot);
    check_slots();
    while (PAPER->count > 0) {
        confetti_remove(PAPER->count - 1);
    }
    confetti_remove(0);
    CHECK_INT(PAPER->count, 0);
    check_slots();
}

TEST(a_piece_rises_then_drifts_down)
{
    struct piece *piece;
    Float top;
    int i;

    begin();
    add(1);
    piece = &PAPER->pieces[PAPER->flying[0]];
    confetti_step(confetti_task); /* a step's wait */
    CHECK_FLOAT(piece->pos.y, 100.0F);
    CHECK_INT(piece->mode, PIECE_RISE);
    for (i = 0; piece->mode == PIECE_RISE; i++) {
        CHECK(i < 1000);
        confetti_step(confetti_task);
    }
    top = piece->pos.y;
    CHECK(top > 110.0F);
    for (i = 0; PAPER->count != 0; i++) {
        Float before = piece->pos.y;

        CHECK(i < 2000);
        confetti_step(confetti_task);
        /* the fall adds its pull to the speed after the last step's limit */
        CHECK(before - piece->pos.y <= 0.2051F);
    }
    CHECK(piece->pos.y <= PIECE_GROUND);
    CHECK(i > (top - 4.0F) / 0.2051F - 1.0F);
    check_slots();
}

/* a slot's piece that lands is replaced by the last, which still moves in
 * the same step */
TEST(landing_skips_nobody)
{
    int i;

    begin();
    add(4);
    for (i = 0; i < 4; i++) {
        struct piece *piece = &PAPER->pieces[i];

        piece->mode = PIECE_FALL;
        piece->pos.y = i < 2 ? 4.0F : 50.0F;
        piece->speed.y = -0.1F;
    }
    confetti_step(confetti_task);
    CHECK_INT(PAPER->count, 2);
    CHECK(PAPER->pieces[2].pos.y < 50.0F);
    CHECK(PAPER->pieces[3].pos.y < 50.0F);
    CHECK_NEAR(PAPER->pieces[2].pos.y, PAPER->pieces[3].pos.y, 1e-6F);
    check_slots();
}

TEST(a_shot_makes_about_its_count)
{
    int counts[] = {1, 10, 100};
    int i;

    begin();
    for (i = 0; i < 3; i++) {
        while (PAPER->count > 0) {
            confetti_remove(0);
        }
        confetti_create((NJS_POINT3 *)&high, (NJS_VECTOR *)&up, counts[i]);
        CHECK(PAPER->count >= counts[i] && PAPER->count <= counts[i] + 1);
    }
}
