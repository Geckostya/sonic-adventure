/* modules/shooting/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): shooting_camera_look_back */
#include "check.h"

#include "shooting/camera.c"

#include "src/smoke/smoke.h"

TEST(shooting_camera_watch_runs)
{
    fault_zeros = 1;
    smoke_boot();
    shooting_camera_watch((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(shooting_camera_follow_runs)
{
    fault_zeros = 1;
    smoke_boot();
    shooting_camera_follow((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(shooting_camera_start_runs)
{
    smoke_boot();
    shooting_camera_start();
    smoke_frames(60);
}

TEST(shooting_camera_set_spacing_runs)
{
    smoke_boot();
    shooting_camera_set_spacing(0);
    smoke_frames(60);
}

TEST(shooting_camera_swing_runs)
{
    fault_zeros = 1;
    smoke_boot();
    shooting_camera_swing((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(shooting_camera_swing_start_runs)
{
    smoke_boot();
    shooting_camera_swing_start(smoke_placed(smoke_idle)->work, 1.0F, 1.0F, 1);
    smoke_frames(60);
}
