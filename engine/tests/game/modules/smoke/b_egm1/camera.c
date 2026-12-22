/* modules/b_egm1/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/camera.c"

#include "src/smoke/smoke.h"

TEST(egg_hornet_camera_turn_runs)
{
    smoke_boot();
    egg_hornet_camera_turn();
    smoke_frames(60);
}

TEST(egg_hornet_camera_wide_runs)
{
    smoke_boot();
    egg_hornet_camera_wide();
    smoke_frames(60);
}

TEST(egg_hornet_camera_near_runs)
{
    smoke_boot();
    egg_hornet_camera_near();
    smoke_frames(60);
}

TEST(egg_hornet_camera_snap_runs)
{
    smoke_boot();
    egg_hornet_camera_snap();
    smoke_frames(60);
}

TEST(egg_hornet_camera_follow_runs)
{
    smoke_run(egg_hornet_camera_follow, 60);
}
