/* modules/stg04/poster.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/poster.c"

#include "src/smoke/smoke.h"

TEST(highway_poster_0_step_runs)
{
    smoke_run(highway_poster_0_step, 60);
}

TEST(highway_poster_1_step_runs)
{
    smoke_run(highway_poster_1_step, 60);
}

TEST(highway_poster_2_step_runs)
{
    smoke_run(highway_poster_2_step, 60);
}
