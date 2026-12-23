/* src/stage/stage.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stage/stage.c"

#include "src/smoke/smoke.h"

TEST(pause_enable_runs)
{
    smoke_boot();
    pause_enable();
    smoke_frames(60);
}

TEST(pause_disable_runs)
{
    smoke_boot();
    pause_disable();
    smoke_frames(60);
}

TEST(boot_new_game_runs)
{
    smoke_boot();
    boot_new_game();
    smoke_frames(60);
}

TEST(stage_step_action_runs)
{
    fault_zeros = 1;
    smoke_boot();
    stage_step_action();
    smoke_frames(60);
}

TEST(stage_step_field_runs)
{
    fault_zeros = 1;
    smoke_boot();
    stage_step_field();
    smoke_frames(60);
}

TEST(stage_end_runs)
{
    smoke_boot();
    stage_end(0);
    smoke_frames(60);
}

TEST(sound_play_later_runs)
{
    smoke_boot();
    sound_play_later(0);
    smoke_frames(60);
}

TEST(music_play_later_runs)
{
    smoke_boot();
    music_play_later(0);
    smoke_frames(60);
}

TEST(stage_clear_runs)
{
    smoke_boot();
    stage_clear();
    smoke_frames(60);
}

TEST(set_character_runs)
{
    smoke_boot();
    set_character(0);
    smoke_frames(60);
}

TEST(set_character_number_runs)
{
    smoke_boot();
    set_character_number(0);
    smoke_frames(60);
}

TEST(get_character_runs)
{
    smoke_boot();
    get_character();
    smoke_frames(60);
}

TEST(stage_get_retries_runs)
{
    smoke_boot();
    stage_get_retries();
    smoke_frames(60);
}

TEST(stage_set_stage_act_runs)
{
    smoke_boot();
    stage_set_stage_act(0, 0);
    smoke_frames(60);
}

TEST(stage_set_next_stage_act_runs)
{
    smoke_boot();
    stage_set_next_stage_act(0, 0);
    smoke_frames(60);
}

TEST(stage_fade_to_runs)
{
    smoke_boot();
    stage_fade_to(0, 0);
    smoke_frames(60);
}

TEST(stage_restart_runs)
{
    smoke_boot();
    stage_restart();
    smoke_frames(60);
}

TEST(stage_go_to_next_runs)
{
    smoke_boot();
    stage_go_to_next();
    smoke_frames(60);
}

TEST(stage_get_stage_act_runs)
{
    smoke_boot();
    stage_get_stage_act();
    smoke_frames(60);
}

TEST(stage_get_previous_stage_act_runs)
{
    smoke_boot();
    stage_get_previous_stage_act();
    smoke_frames(60);
}

TEST(stage_get_next_stage_act_runs)
{
    smoke_boot();
    stage_get_next_stage_act();
    smoke_frames(60);
}

TEST(stage_change_act_runs)
{
    smoke_boot();
    stage_change_act(0);
    smoke_frames(60);
}

TEST(stage_set_entrance_runs)
{
    smoke_boot();
    stage_set_entrance(0);
    smoke_frames(60);
}

TEST(stage_get_entrance_runs)
{
    smoke_boot();
    stage_get_entrance();
    smoke_frames(60);
}

TEST(stage_place_player_runs)
{
    smoke_boot();
    stage_place_player(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(stage_set_next_exit_runs)
{
    smoke_boot();
    stage_set_next_exit();
    smoke_frames(60);
}

TEST(stage_paused_runs)
{
    smoke_boot();
    stage_paused();
    smoke_frames(60);
}

#ifndef SA_US
TEST(stage_playing_runs)
{
    smoke_boot();
    stage_playing();
    smoke_frames(60);
}
#endif

TEST(stage_in_play_runs)
{
    smoke_boot();
    stage_in_play();
    smoke_frames(60);
}

#ifdef SA_US
TEST(stage_us_running_runs)
{
    smoke_boot();
    stage_us_running();
    smoke_frames(60);
}
#endif
