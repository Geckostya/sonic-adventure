/* modules/b_e101_r/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101_r/camera.c"

#include "src/smoke/smoke.h"

TEST(e101_r_camera_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    e101_r_camera_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(e101_r_camera_reset_runs)
{
    smoke_boot();
    e101_r_camera_reset();
    smoke_frames(60);
}

TEST(e101_r_camera_start_runs)
{
    smoke_boot();
    e101_r_camera_start((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(e101_r_camera_set_target_rise_runs)
{
    smoke_boot();
    e101_r_camera_set_target_rise(1.0F);
    smoke_frames(60);
}

TEST(e101_r_camera_set_aim_runs)
{
    smoke_boot();
    e101_r_camera_set_aim(0, 1.0F);
    smoke_frames(60);
}

TEST(e101_r_camera_set_blast_size_runs)
{
    smoke_boot();
    e101_r_camera_set_blast_size(1.0F);
    smoke_frames(60);
}

TEST(e101_r_camera_set_wide_runs)
{
    smoke_boot();
    e101_r_camera_set_wide(0);
    smoke_frames(60);
}

TEST(e101_r_camera_set_mode_runs)
{
    smoke_boot();
    e101_r_camera_set_mode(0);
    smoke_frames(60);
}

TEST(e101_r_camera_get_turn_runs)
{
    smoke_boot();
    e101_r_camera_get_turn();
    smoke_frames(60);
}

TEST(e101_r_camera_get_heading_runs)
{
    smoke_boot();
    e101_r_camera_get_heading();
    smoke_frames(60);
}
