/* modules/stg03/bowling.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg03/bowling.c"

#include "src/smoke/smoke.h"

TEST(bowling_step_runs)
{
    fault_zeros = 1;
    smoke_run(bowling_step, 60);
}

TEST(bowling_ball_step_runs)
{
    smoke_run(bowling_ball_step, 60);
}
