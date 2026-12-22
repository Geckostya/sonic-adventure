/* modules/stg02/ball.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/ball.c"

#include "src/smoke/smoke.h"

TEST(windy_ball_step_runs)
{
    smoke_run(windy_ball_step, 60);
}
