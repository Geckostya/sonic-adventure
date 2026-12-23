/* modules/shooting/scene_zako.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/scene_zako.c"

#include "src/smoke/smoke.h"

TEST(scene_zako_step_runs)
{
    fault_zeros = 1;
    smoke_run(scene_zako_step, 60);
}

TEST(scene_gun_aim_runs)
{
    smoke_boot();
    scene_gun_aim(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(scene_shot_step_runs)
{
    fault_zeros = 1;
    smoke_run(scene_shot_step, 60);
}
