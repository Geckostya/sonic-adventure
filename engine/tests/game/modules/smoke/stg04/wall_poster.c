/* modules/stg04/wall_poster.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/wall_poster.c"

#include "src/smoke/smoke.h"

TEST(wall_poster_1_step_runs)
{
    smoke_run(wall_poster_1_step, 60);
}

TEST(wall_poster_4_step_runs)
{
    smoke_run(wall_poster_4_step, 60);
}
