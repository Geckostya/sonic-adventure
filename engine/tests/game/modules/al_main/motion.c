/* modules/al_main/motion.c: which motion a Chao plays, and how far in */
#include "check.h"

#include "dice.h"

#define rand() dice()
#include "al_main/motion.c"
#undef rand

static struct alife_chao pet;
static struct chao_motion *const motion = &pet.motion;
static struct chao_motion_entry table[3];

static void begin(int end, Float first, Float last, Float speed)
{
    memset(&pet, 0, sizeof pet);
    motion->table = table;
    table[0].end = end;
    table[0].next = 2;
    table[0].first = first;
    table[0].last = last;
    table[0].speed = speed;
    table[1].first = 40.0F;
    table[2].first = 70.0F;
    motion->frame = first;
    motion->rate = 1.0F;
}

static void steps(int count)
{
    while (count--) {
        alife_motion_step(NULL, &pet);
    }
}

TEST(init_starts_the_first_motion_anywhere)
{
    dat_0ca52380[0].first = 10.0F;
    dat_0ca52380[0].last = 30.0F;
    dat_0ca52380[0].end = END_BLEND;
    motion->current = motion->next = motion->id = 5;
    motion->flags = 0xffff;
    DICE(0.25);
    alife_motion_init(NULL, &pet);
    CHECK_FLOAT(motion->frame, 15.0F);
    CHECK_INT(motion->end, END_BLEND);
    CHECK_INT(motion->flags, 0xffc0);
    CHECK_INT(motion->current | motion->next | motion->id, 0);
    CHECK_FLOAT(motion->rate, 1.0F);
    CHECK_PTR(motion->table, dat_0ca52380);
}

TEST(a_loop_goes_round)
{
    begin(END_LOOP, 1.0F, 5.0F, 1.5F);
    steps(2);
    CHECK_FLOAT(motion->frame, 4.0F);
    CHECK_INT(motion->flags, 0);
    motion->rate = 2.0F;
    steps(1); /* 7 */
    CHECK_FLOAT(motion->frame, 3.0F);
    CHECK_INT(motion->flags, MOTION_DONE);
    CHECK_FLOAT(motion->rate, 1.0F);
    steps(1);
    CHECK_INT(motion->flags, 0);
    CHECK_INT(motion->timer, 4);
}

TEST(a_motion_blends_into_its_next)
{
    begin(END_BLEND, 0.0F, 2.0F, 1.0F);
    steps(2);
    CHECK_INT(motion->flags, MOTION_BLEND | MOTION_DONE);
    CHECK_INT(motion->next, 2);
    CHECK_FLOAT(motion->frame, 2.0F - 0.01F);
    CHECK_FLOAT(motion->next_frame, 70.0F);
    steps(3); /* the draw plays the blend */
    CHECK_FLOAT(motion->frame, 2.0F - 0.01F);
    CHECK_INT(motion->flags, MOTION_BLEND);
}

/* the frame isn't set to the next one's first */
TEST(a_change_keeps_the_frame)
{
    begin(END_CHANGE, 0.0F, 2.0F, 1.0F);
    motion->timer = 9;
    steps(2);
    CHECK_INT(motion->current, 2);
    CHECK_INT(motion->flags, MOTION_CHANGED | MOTION_DONE);
    CHECK_FLOAT(motion->frame, 2.0F);
    CHECK_INT(motion->timer, 11);
    steps(1);
    CHECK_INT(motion->timer, 1);
}

TEST(a_stop_stays_at_the_end)
{
    begin(END_STOP, 0.0F, 2.0F, 1.0F);
    steps(2);
    CHECK_INT(motion->flags, MOTION_ENDED | MOTION_DONE);
    CHECK_FLOAT(motion->frame, 2.0F - 0.01F);
    steps(4);
    CHECK_INT(motion->flags, MOTION_ENDED);
    CHECK_FLOAT(motion->frame, 2.0F - 0.01F);
}

TEST(an_end_unknown_runs_on)
{
    begin(9, 0.0F, 2.0F, 1.0F);
    steps(5);
    CHECK_FLOAT(motion->frame, 5.0F);
    CHECK_INT(motion->flags, 0);
    begin(9, 5.0F, 2.0F, -1.0F);
    steps(5);
    CHECK_FLOAT(motion->frame, 0.0F);
    CHECK_INT(motion->flags, 0);
    begin(END_LOOP, 5.0F, 2.0F, 0.0F);
    steps(5);
    CHECK_FLOAT(motion->frame, 5.0F);
}

TEST(backward_each_end_comes_at_the_last_frame)
{
    static const int flags[] = {
        MOTION_DONE, MOTION_BLEND | MOTION_CHANGED | MOTION_DONE,
        MOTION_CHANGED | MOTION_DONE, MOTION_ENDED | MOTION_DONE};
    static const Float frames[] = {4.5F, 2.0F, 1.5F, 2.0F};
    int end;

    for (end = END_LOOP; end <= END_STOP; end++) {
        begin(end, 5.0F, 2.0F, -1.0F);
        motion->frame = 3.5F;
        steps(1);
        CHECK_INT(motion->flags, 0);
        motion->rate = 1.0F;
        steps(1);
        CHECK_INT(motion->flags, flags[end]);
        CHECK_FLOAT(motion->frame, frames[end]);
        CHECK_INT(motion->current, end == END_CHANGE ? 2 : 0);
        CHECK_INT(motion->next, end == END_BLEND ? 2 : 0);
        CHECK_FLOAT(motion->next_frame, end == END_BLEND ? 70.0F : 0.0F);
        CHECK_FLOAT(motion->rate, 1.0F);
    }
    begin(END_STOP, 5.0F, 2.0F, -1.0F);
    steps(3); /* there exactly */
    CHECK_INT(motion->flags, MOTION_ENDED | MOTION_DONE);
}

TEST(a_new_motion_blends_in_at_once)
{
    begin(END_STOP, 0.0F, 2.0F, 1.0F);
    motion->flags = MOTION_NEW | MOTION_ENDED | MOTION_DONE;
    motion->id = 1;
    steps(1);
    CHECK_INT(motion->flags, MOTION_BLEND);
    CHECK_INT(motion->next, 1);
    CHECK_INT(motion->current, 0);
    CHECK_FLOAT(motion->next_frame, 40.0F);
    CHECK_FLOAT(motion->frame, 0.0F);
}
