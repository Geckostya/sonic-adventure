/* modules/stg07/pillars.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/pillars.c"

#include "src/smoke/smoke.h"

TEST(ruin_pillar_1_step_runs)
{
    smoke_run(ruin_pillar_1_step, 60);
}

TEST(ruin_pillar_2_step_runs)
{
    smoke_run(ruin_pillar_2_step, 60);
}

TEST(ruin_stone_pillar_step_runs)
{
    smoke_run(ruin_stone_pillar_step, 60);
}

TEST(ruin_terrace_step_runs)
{
    smoke_run(ruin_terrace_step, 60);
}
