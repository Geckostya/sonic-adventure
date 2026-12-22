/* modules/al_race/race_camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/race_camera.c"

#include "src/smoke/smoke.h"

TEST(fun_0cb889fa_runs)
{
    smoke_boot();
    fun_0cb889fa((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_camera_reset_runs)
{
    smoke_boot();
    race_camera_reset((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_camera_step_runs)
{
    smoke_boot();
    race_camera_step((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_camera_get_mode_runs)
{
    smoke_boot();
    race_camera_get_mode((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_camera_release_runs)
{
    smoke_boot();
    race_camera_release((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0cb88d14_runs)
{
    smoke_boot();
    fun_0cb88d14((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0cb88d2a_runs)
{
    smoke_boot();
    fun_0cb88d2a((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0cb89620_runs)
{
    smoke_boot();
    fun_0cb89620((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_camera_set_heading_runs)
{
    smoke_boot();
    race_camera_set_heading((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(race_camera_to_world_runs)
{
    smoke_boot();
    race_camera_to_world((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
