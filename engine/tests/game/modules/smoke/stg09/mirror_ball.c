/* modules/stg09/mirror_ball.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/mirror_ball.c"

#include "src/smoke/smoke.h"

TEST(mirror_ball_step_runs)
{
    smoke_run(mirror_ball_step, 60);
}
