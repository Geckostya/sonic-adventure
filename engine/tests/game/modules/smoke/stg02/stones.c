/* modules/stg02/stones.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/stones.c"

#include "src/smoke/smoke.h"

TEST(windy_stone_a_step_runs)
{
    smoke_run(windy_stone_a_step, 60);
}

TEST(windy_stone_b_step_runs)
{
    smoke_run(windy_stone_b_step, 60);
}
