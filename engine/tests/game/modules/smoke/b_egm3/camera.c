/* modules/b_egm3/camera.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm3/camera.c"

#include "src/smoke/smoke.h"

TEST(eggmobile3_camera_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    eggmobile3_camera_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(egg_viper_camera_reset_runs)
{
    smoke_boot();
    egg_viper_camera_reset();
    smoke_frames(60);
}

TEST(camera_move_at_runs)
{
    smoke_boot();
    camera_move_at((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(egg_viper_camera_shake_runs)
{
    smoke_boot();
    egg_viper_camera_shake();
    smoke_frames(60);
}
