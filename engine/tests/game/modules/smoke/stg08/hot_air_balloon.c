/* modules/stg08/hot_air_balloon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/hot_air_balloon.c"

#include "src/smoke/smoke.h"

TEST(hot_air_balloon_1_step_runs)
{
    smoke_run(hot_air_balloon_1_step, 60);
}

TEST(hot_air_balloon_2_step_runs)
{
    smoke_run(hot_air_balloon_2_step, 60);
}

TEST(hot_air_balloon_3_step_runs)
{
    smoke_run(hot_air_balloon_3_step, 60);
}

TEST(hot_air_balloon_4_step_runs)
{
    smoke_run(hot_air_balloon_4_step, 60);
}
