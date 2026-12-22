/* modules/stg10/vertical_pipe.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/vertical_pipe.c"

#include "src/smoke/smoke.h"

TEST(vertical_pipe_step_runs)
{
    smoke_run(vertical_pipe_step, 60);
}
