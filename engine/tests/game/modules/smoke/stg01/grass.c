/* modules/stg01/grass.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/grass.c"

#include "src/smoke/smoke.h"

TEST(beach_grass_a_step_runs)
{
    smoke_run(beach_grass_a_step, 60);
}

TEST(beach_grass_b_step_runs)
{
    smoke_run(beach_grass_b_step, 60);
}

TEST(beach_grass_c_step_runs)
{
    smoke_run(beach_grass_c_step, 60);
}

TEST(beach_grass_d_step_runs)
{
    smoke_run(beach_grass_d_step, 60);
}
