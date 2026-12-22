/* modules/b_chaos7/ball.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos7/ball.c"

#include "src/smoke/smoke.h"

TEST(chaos7_ball_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos7_ball_create();
    smoke_frames(60);
}
