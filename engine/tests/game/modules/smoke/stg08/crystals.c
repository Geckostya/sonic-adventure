/* modules/stg08/crystals.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/crystals.c"

#include "src/smoke/smoke.h"

TEST(crystal_topple_step_runs)
{
    smoke_run(crystal_topple_step, 60);
}

TEST(crystal_b_step_runs)
{
    smoke_run(crystal_b_step, 60);
}

TEST(crystal_bm_step_runs)
{
    smoke_run(crystal_bm_step, 60);
}

TEST(crystal_r_step_runs)
{
    smoke_run(crystal_r_step, 60);
}
