/* src/object/ring_group.c: rings on a line or round a circle */
#include "check.h"

#include "object/ring_group.c"

#include "src/object/objects.h"

static Sint8 state;

Sint8 placement_get_state(struct task *task)
{
    return state;
}

void placement_set_state(struct task *task, Sint8 to)
{
    state = to;
}

static void begin(int last, Float spacing, int pattern)
{
    world_begin();
    WORK->scl.x = (Float)last;
    WORK->scl.y = spacing;
    WORK->scl.z = (Float)pattern;
}

#define AT(i) (MADE(i)->body.work.pos)

TEST(a_line_spreads_both_ways)
{
    begin(4, 10.0F, RING_GROUP_LINE);
    ring_group_step(SELF);
    CHECK_INT(WORK->mode, RING_GROUP_RUN);
    CHECK_INT(made, 6);
    CHECK_VEC(AT(0), 10.0F, 20.0F, 30.0F, 1.0e-4F);
    CHECK_VEC(AT(1), 10.0F, 20.0F, 40.0F, 1.0e-4F);
    CHECK_VEC(AT(2), 10.0F, 20.0F, 20.0F, 1.0e-4F);
    CHECK_VEC(AT(3), 10.0F, 20.0F, 50.0F, 1.0e-4F);
    CHECK_VEC(AT(4), 10.0F, 20.0F, 10.0F, 1.0e-4F);
    CHECK_PTR(MADE(0)->task.step, ring_step);
    CHECK_INT(RING(&MADE(3)->body.work)->bit, 8);
    CHECK_INT(draws, 0);
    CHECK_POPPED();
}

TEST(a_turned_line_turns)
{
    begin(1, 10.0F, RING_GROUP_LINE);
    WORK->ang.y = 0x4000;
    ring_group_step(SELF);
    CHECK_VEC(AT(1), 20.0F, 20.0F, 30.0F, 1.0e-3F);
    CHECK_INT(MADE(1)->body.work.ang.x, 0); /* the rings themselves don't */
    CHECK_INT(MADE(1)->body.work.ang.y, 0);
    CHECK_INT(MADE(1)->body.work.ang.z, 0);
}

TEST(a_circle_goes_evenly_round)
{
    begin(4, 10.0F, RING_GROUP_CIRCLE);
    ring_group_step(SELF);
    CHECK_INT(made, 5);
    CHECK_VEC(AT(0), 20.0F, 20.0F, 30.0F, 1.0e-2F);
    CHECK_VEC(AT(1), 10.0F, 20.0F, 20.0F, 1.0e-2F);
    CHECK_VEC(AT(2), 0.0F, 20.0F, 30.0F, 1.0e-2F);
    CHECK_VEC(AT(3), 10.0F, 20.0F, 40.0F, 1.0e-2F);
    CHECK_INT(RING(&MADE(0)->body.work)->bit, 2);
}

TEST(taken_rings_dont_come_back)
{
    begin(4, 10.0F, RING_GROUP_LINE);
    state = 0x15;
    ring_group_step(SELF);
    CHECK_INT(made, 3);
    CHECK_INT(RING(&MADE(0)->body.work)->bit, 2);
    CHECK_INT(RING(&MADE(1)->body.work)->bit, 8);
}

/* ring 7's bit is the state's sign, so with it set every later ring counts
 * as taken. ring 8 has no bit to keep */
TEST(a_group_has_bits_for_8_rings)
{
    begin(8, 10.0F, RING_GROUP_LINE);
    ring_group_step(SELF);
    CHECK_INT(made, 10);
    CHECK_INT((Uint8)RING(&MADE(7)->body.work)->bit, 0x80);
    CHECK_INT(RING(&MADE(8)->body.work)->bit, 0);
    made = 1;
    WORK->mode = RING_GROUP_PLACE;
    state = (Sint8)0x80;
    ring_group_step(SELF);
    CHECK_INT(made, 8);
}

TEST(a_taken_ring_sets_its_bit)
{
    begin(3, 10.0F, RING_GROUP_LINE);
    ring_group_step(SELF);
    MADE(1)->body.work.mode = RING_DONE;
    MADE(3)->body.work.mode = RING_SPARKLE;
    ring_group_step(SELF);
    CHECK_LOG("step children;");
    CHECK_INT(state, 2);
    MADE(3)->body.work.mode = RING_DONE;
    ring_group_step(SELF);
    CHECK_INT(state, 10);
    CHECK_INT(WORK->mode, RING_GROUP_RUN);
}

TEST(a_group_goes_once_a_ring_leaves)
{
    begin(2, 10.0F, RING_GROUP_LINE);
    ring_group_step(SELF);
    RING(&MADE(1)->body.work)->gone = 1; /* not yet destroyed */
    ring_group_step(SELF);
    CHECK_INT(WORK->mode, RING_GROUP_RUN);
    MADE(0)->task.step = task_destroy; /* taken, not gone */
    ring_group_step(SELF);
    CHECK_INT(WORK->mode, RING_GROUP_RUN);
    MADE(1)->task.step = task_destroy;
    ring_group_step(SELF);
    CHECK_INT(WORK->mode, RING_GROUP_GONE);
    world_log[0] = 0;
    ring_group_step(SELF);
    CHECK_INT(WORK->mode, RING_GROUP_KILL);
    ring_group_step(SELF);
    CHECK_LOG("kill;");
    SELF->destructor(SELF);
    CHECK_LOG("destroy children;");
}

TEST(a_full_pool_makes_an_empty_group)
{
    begin(2, 10.0F, RING_GROUP_LINE);
    no_tasks = TRUE;
    ring_group_step(SELF);
    CHECK_INT(WORK->mode, RING_GROUP_RUN);
    ring_group_step(SELF);
    CHECK_INT(WORK->mode, RING_GROUP_RUN);
}

TEST(does_nothing_once_it_leaves)
{
    begin(2, 10.0F, RING_GROUP_LINE);
    leaves = TRUE;
    ring_group_step(SELF);
    CHECK_INT(WORK->mode, RING_GROUP_PLACE);
    CHECK_INT(made, 1);
}

TEST(the_editor_marks_the_places)
{
    begin(4, 10.0F, RING_GROUP_CIRCLE);
    editing = TRUE;
    ring_group_step(SELF);
    CHECK_LOG("print %d <- NUM MAX 7;print %d <- DISTANCE;"
              "print %d <-PATTERN 0:RETU 1:CIRCLE;",
              EDITOR_ROW_SCL_X, EDITOR_ROW_SCL_Y, EDITOR_ROW_SCL_Z);
    CHECK_INT(WORK->mode, RING_GROUP_PLACE);
    CHECK_INT(made, 1);
    CHECK_INT(draws, 4);
    CHECK_PTR(drawn[0].what, &marker_box_object);
    CHECK_VEC(drawn[0].at, 20.0F, 20.0F, 30.0F, 1.0e-2F);
    WORK->mode = RING_GROUP_RUN;
    ring_group_step(SELF);
    CHECK_INT(draws, 8);
    CHECK_VEC(drawn[4].at, 20.0F, 20.0F, 30.0F, 1.0e-2F);
    CHECK_VEC(drawn[4].x, 1.0F, 0.0F, 0.0F, 1.0e-5F);
    CHECK_VEC(drawn[4].y, 0.0F, 1.0F, 0.0F, 1.0e-5F);
    CHECK_VEC(drawn[4].z, 0.0F, 0.0F, 1.0F, 1.0e-5F);
    WORK->scl.z = (Float)RING_GROUP_LINE;
    ring_group_step(SELF);
    CHECK_INT(draws, 13);
    CHECK_VEC(drawn[9].at, 10.0F, 20.0F, 40.0F, 1.0e-3F);
    CHECK_LOG("%s", "");
    CHECK_POPPED();
}
