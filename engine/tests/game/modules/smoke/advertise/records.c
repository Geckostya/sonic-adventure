/* modules/advertise/records.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/records.c"

#include "src/smoke/smoke.h"

TEST(record_save_runs)
{
    smoke_boot();
    record_save();
    smoke_frames(60);
}

TEST(record_voice_only_runs)
{
    smoke_boot();
    record_voice_only();
    smoke_frames(60);
}

TEST(record_set_voice_only_runs)
{
    smoke_boot();
    record_set_voice_only(0);
    smoke_frames(60);
}

TEST(record_story_runs)
{
    smoke_boot();
    record_story();
    smoke_frames(60);
}

TEST(record_story_stage_runs)
{
    smoke_boot();
    record_story_stage(0);
    smoke_frames(60);
}

TEST(record_stage_runs)
{
    smoke_boot();
    record_stage();
    smoke_frames(60);
}

TEST(record_play_minutes_runs)
{
    smoke_boot();
    record_play_minutes();
    smoke_frames(60);
}

TEST(record_stage_index_runs)
{
    smoke_boot();
    record_stage_index(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(record_cart_time_runs)
{
    smoke_boot();
    record_cart_time((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(record_trial_time_runs)
{
    smoke_boot();
    record_trial_time((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(record_score_runs)
{
    smoke_boot();
    record_score(0, 0, 0);
    smoke_frames(60);
}
