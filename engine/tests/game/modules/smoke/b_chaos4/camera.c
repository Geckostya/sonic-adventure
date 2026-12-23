/* modules/b_chaos4/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos4/camera.c"

#include "src/smoke/smoke.h"

TEST(chaos4_camera_start_runs)
{
    smoke_boot();
    chaos4_camera_start((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos4_camera_look_at_runs)
{
    smoke_boot();
    chaos4_camera_look_at((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos4_dome_draw_runs)
{
    smoke_boot();
    chaos4_dome_draw();
    smoke_frames(60);
}

TEST(chaos4_camera_rise_start_runs)
{
    smoke_boot();
    chaos4_camera_rise_start();
    smoke_frames(60);
}

TEST(chaos4_camera_orbit_start_runs)
{
    smoke_boot();
    chaos4_camera_orbit_start();
    smoke_frames(60);
}
