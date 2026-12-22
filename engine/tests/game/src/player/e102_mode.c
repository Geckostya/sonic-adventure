/* src/player/e102_mode.c: the modes set on E-102 from outside his step */
#include "check.h"

#include "player/e102_mode.c"

static struct task task;
static struct task_work work;
static struct task_motion motion;
static struct player record;
static struct e102 own;
static int sound, sounds;
static NJS_POINT3 sound_pos;

int sound_play_at(int se, int id, int priority, int volume, Float x, Float y,
                  Float z)
{
    CHECK_INT(id, 0);
    CHECK_INT(priority, 0);
    CHECK_INT(volume, 0);
    sound = se;
    sounds++;
    sound_pos.x = x;
    sound_pos.y = y;
    sound_pos.z = z;
    return 0;
}

static void setup(void)
{
    task.work = &work;
    task.motion = &motion;
    motion.record = &record;
    record.own.e102.record[0] = &own;
    record.speed.x = 4.0F;
    record.speed.y = -3.0F;
    record.speed.z = 2.0F;
    record.accel.x = record.accel.y = record.accel.z = 7.0F;
    record.consts.jump_speed = 1.5F;
    record.jump_steps = 9;
    own.steps = 12;
    work.flags = 0xffff;
    work.mode = 0;
    work.pos.x = 1.0F;
    work.pos.y = 2.0F;
    work.pos.z = 3.0F;
    e102_in_play = TRUE;
}

TEST(a_leap_doubles_his_jump_and_takes_off_some_of_his_run)
{
    setup();
    e102_leap(&task);
    CHECK_INT(work.mode, E102_LEAP_START);
    CHECK_FLOAT(record.speed.x, 4.0F - 1.5625F);
    CHECK_FLOAT(record.speed.y, 3.0F);
    CHECK_FLOAT(record.speed.z, 2.0F);
    CHECK_INT(own.steps, 0);
    CHECK_INT(record.jump_steps, 0);
    CHECK_INT((Uint16)work.flags, (Uint16)(0xffff & ~PLAYER_ON_TASK));
}

TEST(a_leap_from_rest_goes_backward)
{
    setup();
    record.speed.x = 0.0F;
    e102_leap(&task);
    CHECK_FLOAT(record.speed.x, -1.5625F);
}

TEST(a_leap_sounds_where_he_is_and_only_in_play)
{
    setup();
    e102_leap(&task);
    CHECK_INT(sounds, 1);
    CHECK_INT(sound, SE_JUMP);
    CHECK_FLOAT(sound_pos.x, 1.0F);
    CHECK_FLOAT(sound_pos.y, 2.0F);
    CHECK_FLOAT(sound_pos.z, 3.0F);
    e102_in_play = FALSE;
    e102_leap(&task);
    CHECK_INT(sounds, 1);
    CHECK_INT(work.mode, E102_LEAP_START);
}

TEST(a_fall_keeps_his_speed)
{
    setup();
    e102_fall(&task);
    CHECK_INT(work.mode, E102_FALL);
    CHECK_FLOAT(record.speed.x, 4.0F);
    CHECK_FLOAT(record.speed.y, -3.0F);
    CHECK_FLOAT(record.speed.z, 2.0F);
}

TEST(a_skate_starts_at_a_crawl)
{
    setup();
    e102_skate_start(&task);
    CHECK_INT(work.mode, E102_SKATE_START);
    CHECK_FLOAT(record.speed.x, 0.1F);
    CHECK_FLOAT(record.speed.y, 0.0F);
    CHECK_FLOAT(record.speed.z, 0.0F);
    CHECK_FLOAT(record.accel.x, 7.0F);
}

TEST(a_brake_slows_him_and_leaves_his_speed_for_the_step)
{
    setup();
    e102_skate_brake(&task);
    CHECK_INT(work.mode, E102_SKATE_BRAKE);
    CHECK_FLOAT(record.accel.x, -2.0F);
    CHECK_FLOAT(record.accel.y, 0.0F);
    CHECK_FLOAT(record.accel.z, 0.0F);
    CHECK_FLOAT(record.speed.x, 4.0F);
}
