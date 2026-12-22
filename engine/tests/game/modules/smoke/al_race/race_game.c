/* modules/al_race/race_game.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/race_game.c"

#include "src/smoke/smoke.h"

TEST(race_game_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    race_game_create();
    smoke_frames(60);
}

TEST(race_game_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    race_game_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_game_free_runs)
{
    fault_zeros = 1;
    smoke_boot();
    race_game_free(heap_calloc(1, 0x4000));
    smoke_frames(60);
}

TEST(race_get_racer_pos_runs)
{
    smoke_boot();
    race_get_racer_pos((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(race_lane_of_task_runs)
{
    smoke_boot();
    race_lane_of_task(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(race_print_state_runs)
{
    smoke_boot();
    race_print_state((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(fun_0cb8c942_runs)
{
    smoke_boot();
    fun_0cb8c942((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0cb8c956_runs)
{
    smoke_boot();
    fun_0cb8c956((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0cb8c9e0_runs)
{
    smoke_boot();
    fun_0cb8c9e0((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_set_camera_mode_runs)
{
    smoke_boot();
    race_set_camera_mode((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
