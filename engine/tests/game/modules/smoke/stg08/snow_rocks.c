/* modules/stg08/snow_rocks.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/snow_rocks.c"

#include "src/smoke/smoke.h"

TEST(snow_new_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_new_a_step, 60);
}

TEST(snow_mount_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_mount_a_step, 60);
}

TEST(snow_mount_b_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_mount_b_step, 60);
}

TEST(snow_mount_c_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_mount_c_step, 60);
}

TEST(snow_mount_d_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_mount_d_step, 60);
}

TEST(snow_rock_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_rock_a_step, 60);
}

TEST(snow_rock_b_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_rock_b_step, 60);
}

TEST(snow_rock_c_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_rock_c_step, 60);
}

TEST(snow_rock_d_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_rock_d_step, 60);
}

TEST(snow_stone_a_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_stone_a_step, 60);
}

TEST(snow_stone_b_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_stone_b_step, 60);
}

TEST(snow_stone_c_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_stone_c_step, 60);
}

TEST(snow_stone_d_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_stone_d_step, 60);
}

TEST(snow_stone_e_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_stone_e_step, 60);
}

TEST(snow_stone_f_step_runs)
{
    fault_zeros = 1;
    smoke_run(snow_stone_f_step, 60);
}
