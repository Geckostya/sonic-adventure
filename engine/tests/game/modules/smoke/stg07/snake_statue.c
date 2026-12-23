/* modules/stg07/snake_statue.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/snake_statue.c"

#include "src/smoke/smoke.h"

TEST(snake_statue_step_runs)
{
    smoke_run(snake_statue_step, 60);
}

TEST(snake_statue_l_step_runs)
{
    smoke_run(snake_statue_l_step, 60);
}

TEST(snake_statue_r_step_runs)
{
    smoke_run(snake_statue_r_step, 60);
}
