/* modules/b_robo/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/camera.c"

#include "src/smoke/smoke.h"

TEST(erobo_camera_start_runs)
{
    smoke_boot();
    erobo_camera_start();
    smoke_frames(60);
}

TEST(erobo_camera_set_center_runs)
{
    smoke_boot();
    erobo_camera_set_center((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(erobo_camera_set_lift_runs)
{
    smoke_boot();
    erobo_camera_set_lift(1.0F);
    smoke_frames(60);
}

TEST(erobo_camera_set_reach_runs)
{
    smoke_boot();
    erobo_camera_set_reach(1.0F);
    smoke_frames(60);
}

TEST(erobo_camera_set_mode_runs)
{
    smoke_boot();
    erobo_camera_set_mode(0);
    smoke_frames(60);
}

TEST(erobo_camera_center_gap_runs)
{
    smoke_boot();
    erobo_camera_center_gap();
    smoke_frames(60);
}

TEST(erobo_camera_get_heading_runs)
{
    smoke_boot();
    erobo_camera_get_heading();
    smoke_frames(60);
}
