/* modules/stg10/gacha_robot.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/gacha_robot.c"

#include "src/smoke/smoke.h"

TEST(gacha_robot_step_runs)
{
    fault_zeros = 1;
    smoke_records = 0;
    smoke_run(gacha_robot_step, 60);
}

TEST(gacha_robot_list_step_runs)
{
    smoke_run(gacha_robot_list_step, 60);
}

TEST(gacha_wall_step_runs)
{
    smoke_run(gacha_wall_step, 60);
}

TEST(gacha_robot_launch_runs)
{
    smoke_boot();
    gacha_robot_launch(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}
