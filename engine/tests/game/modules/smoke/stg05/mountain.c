/* modules/stg05/mountain.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/mountain.c"

#include "src/smoke/smoke.h"

TEST(mountain_step_runs)
{
    smoke_run(mountain_step, 60);
}

TEST(knuckles_tutorial_create_runs)
{
    smoke_run(knuckles_tutorial_create, 60);
}

TEST(fun_0c91335e_runs)
{
    fault_zeros = 1;
    smoke_run(fun_0c91335e, 60);
}

TEST(mountain_sky_step_runs)
{
    fault_zeros = 1;
    smoke_run(mountain_sky_step, 60);
}

TEST(fun_0c9137a0_runs)
{
    smoke_run(fun_0c9137a0, 60);
}

TEST(fun_0c913a20_runs)
{
    smoke_boot();
    fun_0c913a20(0);
    smoke_frames(60);
}

TEST(fun_0c913bc6_runs)
{
    smoke_run(fun_0c913bc6, 60);
}

TEST(fun_0c913c6e_runs)
{
    smoke_run(fun_0c913c6e, 60);
}
