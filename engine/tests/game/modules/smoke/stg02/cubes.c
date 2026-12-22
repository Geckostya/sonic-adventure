/* modules/stg02/cubes.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/cubes.c"

#include "src/smoke/smoke.h"

TEST(windy_small_cube_step_runs)
{
    smoke_run(windy_small_cube_step, 60);
}

TEST(windy_medium_cube_step_runs)
{
    smoke_run(windy_medium_cube_step, 60);
}

TEST(windy_large_cube_step_runs)
{
    smoke_run(windy_large_cube_step, 60);
}

TEST(windy_floating_island_step_runs)
{
    smoke_run(windy_floating_island_step, 60);
}

TEST(windy_bigfla_step_runs)
{
    smoke_run(windy_bigfla_step, 60);
}

TEST(windy_tate_large_step_runs)
{
    smoke_run(windy_tate_large_step, 60);
}

TEST(windy_tate_small_step_runs)
{
    smoke_run(windy_tate_small_step, 60);
}
