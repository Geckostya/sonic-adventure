/* modules/advertise/trial.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/trial.c"

#include "src/smoke/smoke.h"

TEST(trial_reset_runs)
{
    smoke_boot();
    trial_reset();
    smoke_frames(60);
}

TEST(trial_stage_count_runs)
{
    smoke_boot();
    trial_stage_count(0);
    smoke_frames(60);
}

TEST(trial_mini_game_count_runs)
{
    smoke_boot();
    trial_mini_game_count(0);
    smoke_frames(60);
}

TEST(trial_stage_total_runs)
{
    smoke_boot();
    trial_stage_total();
    smoke_frames(60);
}

TEST(trial_mini_game_total_runs)
{
    smoke_boot();
    trial_mini_game_total();
    smoke_frames(60);
}

TEST(trial_stage_list_runs)
{
    smoke_boot();
    trial_stage_list((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(trial_mini_game_list_runs)
{
    smoke_boot();
    trial_mini_game_list((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(character_playable_runs)
{
    smoke_boot();
    character_playable(0);
    smoke_frames(60);
}

TEST(internet_open_runs)
{
    smoke_boot();
    internet_open();
    smoke_frames(60);
}

TEST(story_cleared_runs)
{
    smoke_boot();
    story_cleared(0);
    smoke_frames(60);
}

TEST(advertise_apply_runs)
{
    smoke_boot();
    advertise_apply();
    smoke_frames(60);
}

TEST(advertise_save_reset_runs)
{
    smoke_boot();
    advertise_save_reset();
    smoke_frames(60);
}

TEST(advertise_save_reset_write_runs)
{
    smoke_boot();
    advertise_save_reset_write();
    smoke_frames(60);
}

TEST(advertise_save_write_runs)
{
    smoke_boot();
    advertise_save_write();
    smoke_frames(60);
}

TEST(advertise_save_read_runs)
{
    smoke_boot();
    advertise_save_read();
    smoke_frames(60);
}

TEST(advertise_save_file_exists_runs)
{
    smoke_boot();
    advertise_save_file_exists();
    smoke_frames(60);
}

TEST(advertise_save_load_runs)
{
    smoke_boot();
    advertise_save_load();
    smoke_frames(60);
}
