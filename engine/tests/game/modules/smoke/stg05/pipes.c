/* modules/stg05/pipes.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/pipes.c"

#include "src/smoke/smoke.h"

TEST(pipe_i_step_runs)
{
    smoke_run(pipe_i_step, 60);
}

TEST(pipe_box_step_runs)
{
    smoke_run(pipe_box_step, 60);
}

TEST(pipe_l_step_runs)
{
    smoke_run(pipe_l_step, 60);
}
