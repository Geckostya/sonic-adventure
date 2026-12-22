/* modules/stg07/grass.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/grass.c"

#include "src/smoke/smoke.h"

TEST(grass_a_step_runs)
{
    smoke_run(grass_a_step, 60);
}

TEST(grass_b_step_runs)
{
    smoke_run(grass_b_step, 60);
}

TEST(grass_c_step_runs)
{
    smoke_run(grass_c_step, 60);
}

TEST(undergrowth_step_runs)
{
    smoke_run(undergrowth_step, 60);
}

TEST(cliff_grass_step_runs)
{
    smoke_run(cliff_grass_step, 60);
}
